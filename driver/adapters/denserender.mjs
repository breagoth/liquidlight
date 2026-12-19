// denserender.mjs: liquidlight adapter for colonytech/denserender.
//
// denserender is an offline renderer over the integer phase lattice Z_M, M = 22500 * 2^16 = 1,474,560,000,
// the same lattice liquidlight uses for orientation phases. It has no display loop, so there is no stage 1.
// Stage 2 has two feeds:
//   createPhaseFeed  the integer state itself (meridional phase, swirl phase, shell) addresses a cell of the
//                    observation field; advance and retreat are exact, and the loop closes after 900 frames;
//   createTrailFeed  the materialized trail points of the engine (40-byte records) pass through the engine's
//                    camera and deposit as emitters.

import { seam, CellFeed, cellOf, areaQ8 } from './shared.mjs';

export const ADAPTER = Object.freeze({
  id: 'denserender',
  target: 'colonytech/denserender',
  seams: [
    seam('engines/metal/denserender_metal.mm', '32-36', 'UNITS 22500, MSHIFT 16, MMOD = UNITS << MSHIFT, UNITS_PER_FRAME 25, UNITS_PER_TRAIL_STEP 30', true),
    seam('engines/metal/denserender_metal.mm', '69', 'Particle { u32 p0, l0, meta; f32 rad, a, b, c, d } (32 bytes); TrailPoint { pos[3], opac, side[3], col[3] } (40 bytes)', true),
    seam('engines/metal/denserender_metal.mm', '115', 'addmod(a, b): one conditional subtraction of MMOD', true),
    seam('engines/metal/denserender_metal.mm', '896-907', 'kernel advance: kind 2 keeps its phase; kind 1 uses increment 1; others use increment sidx; swirl uses increment 5', true),
    seam('engines/metal/denserender_metal.mm', '1490-1491', 'forward increments ((turns * 25) mod 22500) << 16 and their additive inverses', true),
    seam('scenes/aquarius-loop/consts.json', 'shell_n_turns, swirl_turns', 'shell turns [16, 15, 14, 13, 12], swirl turns 6', true),
    seam('scenes/aquarius-loop/particles.bin', '-', '4,286,112 bytes = 133,941 records', true),
  ],
  keepGreen: ['denserender frame hashes (PNG plus SHA-256) stay byte-identical: the adapter reads the pack and writes nothing to it'],
  status: 'phase feed executed here on the real particle records of refs/denserender; trail feed executed with synthetic points; the Metal engine was not run',
});

export const ZM = Object.freeze({ units: 22500, shift: 16, modulus: 1474560000, unitsPerFrame: 25, periodFrames: 900 });

export const addmod = (a, b) => { const s = a + b; return s >= ZM.modulus ? s - ZM.modulus : s; };

/** Forward and backward increments per frame: 5 shells, then the swirl (index 5). */
export function increments(shellTurns = [16, 15, 14, 13, 12], swirlTurns = 6) {
  const forward = new Uint32Array(6), backward = new Uint32Array(6);
  const one = (turns) => ((turns * ZM.unitsPerFrame) % ZM.units) * (1 << ZM.shift);
  for (let s = 0; s < 5; s++) forward[s] = one(shellTurns[s]);
  forward[5] = one(swirlTurns);
  for (let s = 0; s < 6; s++) backward[s] = (ZM.modulus - forward[s]) % ZM.modulus;
  return { forward, backward };
}

/** Reads the 32-byte particle records into columns. */
export function parseParticles(buffer) {
  const bytes = buffer instanceof ArrayBuffer ? new Uint8Array(buffer) : buffer;
  if (bytes.byteLength % 32 !== 0) throw new Error('denserender: particle pack is not a whole number of 32-byte records');
  const count = bytes.byteLength / 32, dv = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const p0 = new Uint32Array(count), l0 = new Uint32Array(count), meta = new Uint32Array(count);
  for (let i = 0; i < count; i++) { p0[i] = dv.getUint32(32 * i, true); l0[i] = dv.getUint32(32 * i + 4, true); meta[i] = dv.getUint32(32 * i + 8, true); }
  return { count, p0, l0, meta };
}

/** One frame of the integer state step, the same selection rule as the engine's `advance` kernel. */
export function advance(p, l, meta, inc) {
  for (let i = 0; i < p.length; i++) {
    const kind = meta[i] & 3;
    if (kind === 2) continue;
    p[i] = addmod(p[i], kind === 1 ? inc[1] : inc[(meta[i] >>> 6) & 7]);
    l[i] = addmod(l[i], inc[5]);
  }
}

/**
 * Phase feed: particle i deposits into column (floor(P * U / M), floor(L * V / M)) and slab = shell index.
 * Integer arithmetic only (P * U < 2^53). `stride` takes every stride-th record.
 */
export function createPhaseFeed(core, particles, { material = 2, footprint = 4, stride = 1, journal = false } = {}) {
  const { columnsU, columnsV } = core.lattice();
  const n = Math.ceil(particles.count / stride);
  const feed = new CellFeed(core, n, material, { journal });
  const area = areaQ8(core, footprint);
  const p = new Uint32Array(n), l = new Uint32Array(n), meta = new Uint32Array(n);
  for (let k = 0, i = 0; k < n; k++, i += stride) { p[k] = particles.p0[i]; l[k] = particles.l0[i]; meta[k] = particles.meta[i]; }
  const start = { p: p.slice(), l: l.slice() };
  const deposit = () => {
    let changed = 0;
    for (let k = 0; k < n; k++) {
      const cu = Math.floor((p[k] * columnsU) / ZM.modulus), cv = Math.floor((l[k] * columnsV) / ZM.modulus);
      if (feed.update(k, cu, cv, (meta[k] >>> 6) & 7, area) > 0) changed++;
    }
    return changed;
  };
  return {
    feed, count: n,
    deposit,
    step(inc) { advance(p, l, meta, inc); return deposit(); },
    /** True when every phase equals its value at construction. */
    closed() { for (let k = 0; k < n; k++) if (p[k] !== start.p[k] || l[k] !== start.l[k]) return false; return true; },
  };
}

/**
 * Trail feed: `points` is the engine's materialized buffer (10 floats per point: pos[3], opac, side[3], col[3]).
 * `project(x, y, z)` is the engine's camera: it returns { x, y, depth } on the observer lattice or null.
 * A point with opacity 0 holds no deposit.
 */
export function createTrailFeed(core, { project, material = 2, footprint = 3, capacity = 1 << 20, journal = false } = {}) {
  const feed = new CellFeed(core, capacity, material, { journal });
  const full = areaQ8(core, footprint);
  return {
    feed,
    update(points, count = Math.floor(points.length / 10)) {
      const n = Math.min(count, capacity);
      let changed = 0;
      for (let i = 0; i < n; i++) {
        const o = 10 * i, opac = points[o + 3];
        const q = opac > 0 ? project(points[o], points[o + 1], points[o + 2]) : null;
        if (!q || q.x < 0 || q.y < 0 || q.x >= core.width || q.y >= core.height) { if (feed.update(i, 0, 0, 0, 0) > 0) changed++; continue; }
        const c = cellOf(core, q.x | 0, q.y | 0, q.depth);
        if (feed.update(i, c.cu, c.cv, c.slab, Math.max(1, Math.round(full * Math.min(1, opac)))) > 0) changed++;
      }
      return changed;
    },
    clear() { feed.clear(); },
  };
}
