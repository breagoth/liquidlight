#!/usr/bin/env node
// verify_driver.mjs: verification of driver/liquidlight-driver.mjs and driver/adapters/ against the real core
// (wasm/liquidlight_core.wasm, 0 imports). The browser is replaced by a recording host: every write to display
// memory and every change of the drawing-buffer size is logged with the display opportunity it happened in and
// with whether a frame callback was running. Nothing here mocks the core.
//
//   node tests/verify_driver.mjs [--out receipts/LIQUIDLIGHT-DRIVER-RECEIPT.json]

import { readFileSync, writeFileSync, existsSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import path from 'node:path';
import { LiquidLightCore, LiquidLightDriver, LiquidLightDisplayClock, LIQUIDLIGHT_SURFACE_CSS } from '../driver/liquidlight-driver.mjs';
import { ADAPTERS } from '../driver/adapters/index.mjs';
import { createStage, installStage, CellFeed, LayoutFeed, PlateLedger, saveSurface, loadSurface } from '../driver/adapters/shared.mjs';
import { createGlassWorld } from '../driver/adapters/glass.mjs';
import { installWaterStage, createWaterFeed, WATER_PARCEL_COUNT } from '../driver/adapters/water.mjs';
import { installBeachStage, createBeachFeed, SHORE_COLUMNS, SHORE_ROWS } from '../driver/adapters/beach.mjs';
import { installBrotStage, createBrotWorld, packRadiance } from '../driver/adapters/brot.mjs';
import { installFluidStage, createFluidFeed } from '../driver/adapters/fluid.mjs';
import { ZM, addmod, increments, parseParticles, advance, createPhaseFeed, createTrailFeed } from '../driver/adapters/denserender.mjs';
import { nativeSize, createSheetLoop, createSheetWorld } from '../driver/adapters/jolt.mjs';
import { mountAquariuslab } from '../driver/adapters/aquariuslab-org.mjs';
import { mountColonyTechnology } from '../driver/adapters/colony-technology.mjs';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const WASM = readFileSync(path.join(ROOT, 'wasm/liquidlight_core.wasm'));
const outIndex = process.argv.indexOf('--out');
const OUT = outIndex > 0 ? process.argv[outIndex + 1] : null;

// ── transcript ──────────────────────────────────────────────────────────────────────────────────
const results = [];
const measured = {};
let section = '';
function check(name, ok, detail = '') {
  results.push({ section, name, ok: !!ok, detail: String(detail) });
  console.log(`${ok ? 'ok  ' : 'FAIL'} ${section}: ${name}${detail !== '' ? `  [${detail}]` : ''}`);
}
const eqBytes = (a, b) => { if (a.length !== b.length) return false; for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) return false; return true; };
const countDiff = (a, b) => { let n = 0; for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) n++; return n; };

// ── recording host ──────────────────────────────────────────────────────────────────────────────
class Target {
  #l = new Map();
  addEventListener(type, fn) { if (!this.#l.has(type)) this.#l.set(type, []); this.#l.get(type).push(fn); }
  removeEventListener(type, fn) { const a = this.#l.get(type); if (!a) return; const i = a.indexOf(fn); if (i >= 0) a.splice(i, 1); }
  dispatch(type, ev = {}) { for (const fn of [...(this.#l.get(type) ?? [])]) fn({ type, ...ev }); }
}

class Canvas extends Target {
  constructor(host) { super(); this.host = host; this._w = 300; this._h = 150; this.writes = []; this.sizeWrites = []; this.style = {}; this.pixels = new Uint8Array(300 * 150 * 4); }
  get width() { return this._w; }
  set width(v) { this._w = v; this.#resized(); }
  get height() { return this._h; }
  set height(v) { this._h = v; this.#resized(); }
  #resized() {
    this.sizeWrites.push({ inCallback: this.host.inCallback, opportunity: this.host.opportunity });
    this.pixels = new Uint8Array(this._w * this._h * 4);   // a size change clears the drawing buffer
  }
  getBoundingClientRect() {
    const h = this.host;
    return { left: h.left, top: h.top, width: h.cssWidth, height: h.cssHeight, right: h.left + h.cssWidth, bottom: h.top + h.cssHeight };
  }
  getContext(kind, options) {
    this.contextKind = kind; this.contextOptions = options;
    return {
      putImageData: (img, dx, dy, sx, sy, sw, sh) => {
        this.writes.push({ inCallback: this.host.inCallback, opportunity: this.host.opportunity, x: sx, y: sy, width: sw, height: sh });
        if (img.width !== this._w || img.height !== this._h) throw new Error('recording host: image and drawing buffer differ in size');
        for (let y = sy; y < sy + sh; y++) {
          const o = (y * this._w + sx) * 4;
          this.pixels.set(img.data.subarray(o, o + sw * 4), o);
        }
      },
    };
  }
}

class Host {
  time = 1000; opportunity = 0; inCallback = false; raf = []; nextRaf = 1; rafCalls = 0; maxQueued = 0;
  left = 0; top = 0; observers = [];
  constructor({ cssWidth, cssHeight, dpr = 1, innerHeight = cssHeight, visualHeight = innerHeight }) {
    Object.assign(this, { cssWidth, cssHeight, dpr });
    this.window = Object.assign(new Target(), { innerWidth: cssWidth, innerHeight });
    this.visualViewport = Object.assign(new Target(), { width: cssWidth, height: visualHeight });
    this.document = Object.assign(new Target(), { visibilityState: 'visible' });
    this.canvas = new Canvas(this);
    const host = this;
    this.env = {
      requestAnimationFrame: (fn) => { const id = host.nextRaf++; host.raf.push({ id, fn }); host.rafCalls++; host.maxQueued = Math.max(host.maxQueued, host.raf.length); return id; },
      cancelAnimationFrame: (id) => { host.raf = host.raf.filter((q) => q.id !== id); },
      now: () => host.time,
      devicePixelRatio: () => host.dpr,
      ResizeObserver: class { constructor(cb) { this.cb = cb; host.observers.push(this); } observe(el, options) { this.el = el; this.options = options; } disconnect() { this.dead = true; } },
      visualViewport: this.visualViewport, window: this.window, document: this.document,
      ImageData: class { constructor(data, width, height) { this.data = data; this.width = width; this.height = height; } },
    };
  }
  /** One display opportunity: every queued callback runs once. Returns the number of callbacks run. */
  step(dt = 1000 / 60) {
    this.time += dt; this.opportunity++;
    const q = this.raf; this.raf = [];
    this.inCallback = true;
    try { for (const { fn } of q) fn(this.time); } finally { this.inCallback = false; }
    return q.length;
  }
  /** Runs display opportunities while a callback is queued. Returns the number of opportunities used. */
  run(max = 100000, dt = 1000 / 60) { let n = 0; while (this.raf.length && n < max) { this.step(dt); n++; } return n; }
  fireResizeObserver(box = null) {
    for (const o of this.observers) if (!o.dead) o.cb([{ devicePixelContentBoxSize: box ? [{ inlineSize: box[0], blockSize: box[1] }] : undefined }]);
  }
  writesIn(opportunity) { return this.canvas.writes.filter((w) => w.opportunity === opportunity).length; }
}

const frameOf = (core) => new Uint8Array(core.memory.buffer, core.exports.ll_framebuffer(), core.width * core.height * 4);
const settle = async () => { await new Promise((r) => setImmediate(r)); };

// ═══ 1. core module ═════════════════════════════════════════════════════════════════════════════
section = 'core';
const module = await WebAssembly.compile(WASM);
check('core module has 0 imports', WebAssembly.Module.imports(module).length === 0, `${WASM.length} bytes, ${WebAssembly.Module.exports(module).length} exports`);
{
  const withImport = new Uint8Array([0x00, 0x61, 0x73, 0x6d, 0x01, 0x00, 0x00, 0x00, 0x01, 0x04, 0x01, 0x60, 0x00, 0x00, 0x02, 0x07, 0x01, 0x01, 0x61, 0x01, 0x62, 0x00, 0x00]);
  let refused = false;
  try { await LiquidLightCore.instantiate(withImport); } catch (err) { refused = /0 imports/.test(err.message); }
  check('a module with an import is refused (negative_control)', refused);
  const table = await LiquidLightCore.displayTable(module);
  let mono = true; for (let i = 1; i < 1024; i++) if (table[i] < table[i - 1]) mono = false;
  check('display table: 1,024 codes, monotonic, 0 to 255', table.length === 1024 && mono && table[0] === 0 && table[1023] === 255);
}

// ═══ 2. one observer per device pixel; first write inside the first callback ════════════════════
section = '1:1';
{
  const host = new Host({ cssWidth: 390, cssHeight: 844, dpr: 3 });
  const world = createGlassWorld({ entities: 1000 });
  const driver = new LiquidLightDriver({ canvas: host.canvas, wasm: module, world, env: host.env });
  await driver.start();
  check('start() writes no pixel and leaves the drawing buffer alone', host.canvas.writes.length === 0 && host.canvas.sizeWrites.length === 0 && host.canvas.width === 300);
  check('start() requests exactly one display opportunity', host.raf.length === 1 && host.rafCalls === 1);
  check('ResizeObserver asks for the device-pixel content box', host.observers[0]?.options?.box === 'device-pixel-content-box');
  const t0 = performance.now();
  host.step();
  const coldMs = performance.now() - t0;
  const core = driver.core, h = core.header();
  check('drawing buffer is 1170 x 2532 device pixels', host.canvas.width === 1170 && host.canvas.height === 2532);
  check('lattice is 1170 x 2532 observers', core.width === 1170 && core.height === 2532 && h.width === 1170 && h.height === 2532);
  check('every size write happened inside the callback', host.canvas.sizeWrites.length > 0 && host.canvas.sizeWrites.every((w) => w.inCallback));
  check('first opportunity: exactly one write, covering the whole surface', host.writesIn(1) === 1 && host.canvas.writes[0].width === 1170 && host.canvas.writes[0].height === 2532);
  check('cold frame woke every observer once', h.woken === 1170 * 2532, `${h.woken} observers, max steps ${h.maxSteps}`);
  check('step budget held', h.maxSteps <= 12, `max ${h.maxSteps}`);
  const used = host.run(64);
  check('still surface comes to rest: no callback is queued', host.raf.length === 0 && !driver.pending, `${used} further opportunities`);
  check('at rest every observer sleeps (N3a = 0)', core.header().n3a[0] === 1170 * 2532);
  check('audit: full recompute equals the persistent lattice', core.audit() === 0 && core.heldObservers() === 0);
  check('seal audit and parity scan', core.sealAudit() && core.parityScan() === 0);
  check('display memory equals the present buffer', eqBytes(host.canvas.pixels, frameOf(core)));
  check('reference world set its rewind anchor at rest', world.anchored);
  const before = host.rafCalls;
  for (let i = 0; i < 600; i++) host.step();   // ten seconds of display opportunities with no event
  check('demand-driven: 600 idle opportunities request 0 frames and write 0 pixels', host.rafCalls === before && host.canvas.writes.length === 1);
  measured.mobile_cold_frame_ms_wasm = +coldMs.toFixed(1);
  measured.mobile_arena_bytes = core.memory.buffer.byteLength;
  driver.destroy();
}

// ═══ 3. presentation contract under an event storm ═══════════════════════════════════════════════
section = 'contract';
let stormPixels = null;
{
  const host = new Host({ cssWidth: 390, cssHeight: 844, dpr: 2 });
  const world = createGlassWorld({ entities: 2000 });
  const driver = new LiquidLightDriver({ canvas: host.canvas, wasm: module, world, env: host.env });
  await driver.start();
  host.run(16);
  const core = driver.core;
  const intact = host.canvas.pixels.slice(), chainIntact = core.header().chain;
  let offCallback = 0, eventsChecked = 0, maxWrites = 0, frames = 0, fractured = false, settledAt = -1;
  const storm = (k) => {
    const before = host.canvas.writes.length, sizes = host.canvas.sizeWrites.length;
    host.canvas.dispatch('pointermove', { clientX: 100 + (k % 50), clientY: 300, pointerId: 1, buttons: 0 });
    host.canvas.dispatch('pointermove', { clientX: 120, clientY: 310 + (k % 20), pointerId: 1, buttons: 0 });
    host.visualViewport.dispatch('resize'); host.visualViewport.dispatch('scroll'); host.window.dispatch('scroll');
    host.fireResizeObserver([780, 1688]);                       // a notification with an unchanged size
    for (let i = 0; i < 5; i++) driver.request();               // timers
    driver.input({ type: 'worker-reply', value: k });           // a worker reply
    if (k === 6 && !fractured) { host.canvas.dispatch('pointerdown', { clientX: 195, clientY: 500, pointerId: 1, buttons: 1 }); fractured = true; }
    eventsChecked += 12;
    if (host.canvas.writes.length !== before || host.canvas.sizeWrites.length !== sizes) offCallback++;
  };
  for (let k = 0; k < 2400 && settledAt < 0; k++) {
    storm(k);
    const ran = host.step(1000 / 30);                            // two world ticks per opportunity
    frames += ran;
    maxWrites = Math.max(maxWrites, host.writesIn(host.opportunity));
    if (fractured && k > 8 && !world.active(core)) settledAt = k;
  }
  check('event storm: 0 writes outside a frame callback', offCallback === 0 && driver.stats.offCallbackWrites === 0 && host.canvas.writes.every((w) => w.inCallback), `${eventsChecked} notifications between frames`);
  check('at most one present per display opportunity', maxWrites === 1 && driver.stats.presents <= driver.stats.frames, `${driver.stats.presents} presents in ${driver.stats.frames} frames`);
  check('requests coalesce: at most one callback queued at any time', host.maxQueued === 1, `${host.rafCalls} requests`);
  check('fracture released and the world came back to rest', world.broken && settledAt > 0, `settled after ${settledAt} opportunities, world tick ${core.header().worldTick}`);
  host.run(8);
  check('at rest after the storm: no callback queued', host.raf.length === 0);
  check('audit after the fracture: 0 state_mismatch', core.audit() === 0 && core.parityScan() === 0 && core.sealAudit());
  check('display memory equals the present buffer after incremental writes', eqBytes(host.canvas.pixels, frameOf(core)));
  check('the fracture changed the image', countDiff(host.canvas.pixels, intact) > 0, `${countDiff(host.canvas.pixels, intact)} bytes differ from the intact surface`);
  const p0 = driver.stats.presents, f0 = driver.stats.frames;
  host.canvas.dispatch('pointermove', { clientX: 10, clientY: 10, pointerId: 1, buttons: 0 });
  host.run(4);
  check('an input with no optical effect costs a frame and 0 writes', driver.stats.frames > f0 && driver.stats.presents === p0 && driver.stats.idleFrames > 0);
  stormPixels = host.canvas.pixels.slice();

  // N2 rewind through the driver
  const w0 = host.canvas.writes.length;
  const unwound = driver.rewind();
  check('rewind() writes nothing outside the callback', host.canvas.writes.length === w0 && host.raf.length === 1, `${unwound} frames unwound`);
  host.run(8);
  check('rewind: one present restores the intact surface byte for byte', unwound > 0 && host.canvas.writes.length === w0 + 1 && eqBytes(host.canvas.pixels, intact), `restore_abs_err ${countDiff(host.canvas.pixels, intact)}`);
  check('rewind: header chain equals the anchor chain', core.header().chain === chainIntact, core.header().chain.toString(16));
  check('rewind: audit, seal and parity hold', core.audit() === 0 && core.sealAudit() && core.parityScan() === 0);
  measured.storm = { notifications: eventsChecked, frames: driver.stats.frames, presents: driver.stats.presents, idleFrames: driver.stats.idleFrames, requests: host.rafCalls, framesUnwound: unwound };
  driver.destroy();
}

// ═══ 4. visible rectangle behind floating chrome; full camera plane ═════════════════════════════
section = 'visible';
{
  const make = async (innerHeight) => {
    const host = new Host({ cssWidth: 390, cssHeight: 844, dpr: 2, innerHeight });
    const world = createGlassWorld({ entities: 2000 });
    const driver = new LiquidLightDriver({ canvas: host.canvas, wasm: module, world, env: host.env });
    await driver.start();
    return { host, world, driver };
  };
  const a = await make(664), b = await make(844);                 // a: the layout viewport is 180 CSS px shorter than the surface
  a.host.run(16); b.host.run(16);
  const core = a.driver.core, W = 780, visRows = 664 * 2, cellRows = Math.ceil(visRows / 16) * 16;
  check('camera plane stays the full surface', core.width === 780 && core.height === 1688 && core.header().height === 1688);
  check('writes stay inside the visible rows (to the cell boundary)', a.host.canvas.writes.every((w) => w.y + w.height <= cellRows), `visible rows ${visRows}, cell boundary ${cellRows}`);
  const auditA = core.audit(), held = core.heldObservers();
  check('rows outside the visible rectangle are held, not observed', auditA === 0 && held === (1688 - cellRows) * W, `${held} held observers`);
  check('visible addresses show the same image as the unobstructed surface', eqBytes(a.host.canvas.pixels.subarray(0, visRows * W * 4), b.host.canvas.pixels.subarray(0, visRows * W * 4)));
  // fracture on both, at the same opportunity, while a's lower rows are hidden
  for (const s of [a, b]) s.host.canvas.dispatch('pointerdown', { clientX: 195, clientY: 500, pointerId: 1, buttons: 1 });
  let guard = 0;
  while ((a.host.raf.length || b.host.raf.length) && guard++ < 3000) { a.host.step(1000 / 30); b.host.step(1000 / 30); }
  check('both worlds settled on the same tick', a.driver.core.header().worldTick === b.driver.core.header().worldTick && guard < 3000, `tick ${a.driver.core.header().worldTick}`);
  check('hidden rows were never written while hidden', a.host.canvas.writes.every((w) => w.y + w.height <= cellRows));
  const hiddenDiff = countDiff(a.host.canvas.pixels.subarray(cellRows * W * 4), b.host.canvas.pixels.subarray(cellRows * W * 4));
  check('the hidden rows hold pending changes', hiddenDiff > 0, `${hiddenDiff} bytes differ from the unobstructed surface`);
  // the chrome retracts
  const before = a.host.canvas.writes.length;
  a.host.window.innerHeight = 844; a.host.visualViewport.height = 844;
  a.host.visualViewport.dispatch('resize');
  check('retracting chrome writes nothing outside the callback', a.host.canvas.writes.length === before && a.host.raf.length === 1);
  a.host.run(8);
  check('revealed addresses are observed and the whole surface equals the unobstructed one', eqBytes(a.host.canvas.pixels, b.host.canvas.pixels));
  check('after the reveal: 0 held observers, audit exact', a.driver.core.audit() === 0 && a.driver.core.heldObservers() === 0);
  check('no resize happened: the lattice was never rebuilt', a.driver.stats.resizes === 1);
  a.driver.destroy(); b.driver.destroy();
}

// ═══ 5. deferred resize ═════════════════════════════════════════════════════════════════════════
section = 'resize';
{
  const host = new Host({ cssWidth: 390, cssHeight: 844, dpr: 2 });
  const driver = new LiquidLightDriver({ canvas: host.canvas, wasm: module, world: createGlassWorld({ entities: 500 }), env: host.env });
  await driver.start(); host.run(16);
  const sizes = host.canvas.sizeWrites.length, writes = host.canvas.writes.length;
  host.cssWidth = 844; host.cssHeight = 390; host.window.innerWidth = 844; host.window.innerHeight = 390;
  host.visualViewport.width = 844; host.visualViewport.height = 390;
  host.fireResizeObserver([1688, 780]); host.window.dispatch('resize');
  check('rotation: the notification changes no size and writes no pixel', host.canvas.sizeWrites.length === sizes && host.canvas.writes.length === writes && driver.core.width === 780);
  host.step();
  check('rotation: the next callback resizes buffer and lattice together', host.canvas.width === 1688 && host.canvas.height === 780 && driver.core.width === 1688 && driver.core.height === 780 && driver.stats.resizes === 2);
  check('rotation: one write for the new surface, inside the callback', host.writesIn(host.opportunity) === 1 && host.canvas.sizeWrites.every((w) => w.inCallback));
  host.run(16);
  check('rotation: audit exact on the new lattice', driver.core.audit() === 0 && eqBytes(host.canvas.pixels, frameOf(driver.core)));
  driver.destroy();
  // fractional DPR: CSS size x DPR rounds to 946, the device-pixel content box says 945
  const frac = new Host({ cssWidth: 360.3, cssHeight: 640, dpr: 2.625 });
  const d2 = new LiquidLightDriver({ canvas: frac.canvas, wasm: module, world: {}, env: frac.env });
  await d2.start();
  frac.fireResizeObserver([945, 1680]);
  frac.step();
  check('fractional DPR: the device-pixel content box decides the size', Math.round(360.3 * 2.625) === 946 && frac.canvas.width === 945 && d2.core.width === 945 && frac.canvas.height === 1680);
  d2.destroy();
}

// ═══ 6. persistence of the sealed surface ════════════════════════════════════════════════════════
section = 'persist';
{
  const host = new Host({ cssWidth: 390, cssHeight: 844, dpr: 2 });
  const driver = new LiquidLightDriver({ canvas: host.canvas, wasm: module, world: createGlassWorld({ entities: 2000 }), env: host.env });
  await driver.start();
  const t0 = performance.now(); host.run(16); const buildMs = performance.now() - t0;
  const core = driver.core, snap = core.snapshot(), pixels = host.canvas.pixels.slice();
  const x = core.exports, lat = core.lattice();
  const regions = { observers: [x.ll_observer_words(), 780 * 1688 * 16], cells: [x.ll_cell_words(), lat.cells * 32], plate: [x.ll_plate_words(), lat.texels * 16] };
  let seed = 0x9E3779B9;
  const rnd = (n) => { seed ^= seed << 13; seed >>>= 0; seed ^= seed >>> 17; seed ^= seed << 5; seed >>>= 0; return seed % n; };
  for (const [name, [ptr, bytes]] of Object.entries(regions)) {
    let refused = 0;
    for (let k = 0; k < 32; k++) {
      const m = snap.memory.slice();
      m[ptr + rnd(bytes)] ^= 1 << rnd(8);
      try { await LiquidLightCore.restore(module, { width: 780, height: 1688, memory: m }); } catch { refused++; }
    }
    check(`altered snapshot refused: 32 of 32 single-bit changes in ${name}`, refused === 32, `${refused}/32`);
  }
  // a new page load restores and presents once
  const h2 = new Host({ cssWidth: 390, cssHeight: 844, dpr: 2 });
  const d2 = new LiquidLightDriver({ canvas: h2.canvas, wasm: module, world: createGlassWorld({ entities: 2000 }), env: h2.env });
  const t1 = performance.now();
  await d2.start({ restore: async () => snap });
  h2.run(8);
  const restoreMs = performance.now() - t1;
  check('restored surface: one frame, one write, no lattice build', d2.stats.frames === 1 && h2.canvas.writes.length === 1 && d2.stats.resizes === 0 && d2.stats.restores === 1);
  check('restored surface: display memory equals the stored surface', eqBytes(h2.canvas.pixels, pixels));
  check('restored surface: at rest, audit exact, seal holds', h2.raf.length === 0 && d2.core.audit() === 0 && d2.core.sealAudit());
  // display bytes of a snapshot are not trusted: change 64 stored display pixels
  const tampered = snap.memory.slice(), fb = x.ll_framebuffer();
  for (let k = 0; k < 64; k++) tampered[fb + 4 * (1000 + 977 * k)] ^= 0x40;
  const h3 = new Host({ cssWidth: 390, cssHeight: 844, dpr: 2 });
  const d3 = new LiquidLightDriver({ canvas: h3.canvas, wasm: module, world: createGlassWorld({ entities: 2000 }), env: h3.env });
  await d3.start({ restore: async () => ({ width: 780, height: 1688, memory: tampered }) });
  h3.run(8);
  check('altered display bytes in a snapshot are replaced from the observers', d3.stats.derivedPixels === 64 && eqBytes(h3.canvas.pixels, pixels), `${d3.stats.derivedPixels} pixels derived`);
  // an altered lattice at load time: refused, then built from the world
  const bad = snap.memory.slice(); bad[regions.observers[0] + 4321] ^= 4;
  const h4 = new Host({ cssWidth: 390, cssHeight: 844, dpr: 2 });
  const d4 = new LiquidLightDriver({ canvas: h4.canvas, wasm: module, world: createGlassWorld({ entities: 2000 }), env: h4.env });
  await d4.start({ restore: async () => ({ width: 780, height: 1688, memory: bad }) });
  h4.run(16);
  check('altered lattice at load: refused, surface rebuilt from the world', d4.stats.restoreRefusals === 1 && d4.stats.restores === 0 && d4.stats.resizes === 1 && eqBytes(h4.canvas.pixels, pixels));
  measured.persist = { lattice: '780x1688', snapshot_bytes: snap.memory.length, build_ms_wasm: +buildMs.toFixed(1), restore_ms_wasm: +restoreMs.toFixed(1) };
  for (const d of [driver, d2, d3, d4]) d.destroy();
}

// ═══ 7. display interface for the instruments (stage 1) ══════════════════════════════════════════
section = 'stage1';
{
  const host = new Host({ cssWidth: 390, cssHeight: 844, dpr: 3, innerHeight: 764 });
  const clock = new LiquidLightDisplayClock({ env: host.env });
  const canvas = host.canvas;
  const view0 = clock.read(canvas);
  check('read() is synchronous and reports device pixels and the visible rectangle', view0.width === 1170 && view0.height === 2532 && view0.x === 0 && view0.y === 0 && view0.visibleWidth === 1170 && view0.visibleHeight === 764 * 3 && view0.dpr === 3);
  // water/beach shape: rafId !== 0 means a frame is pending
  let rafId = 0, calls = 0; const serials = [];
  const frameLoop = (time, view) => { rafId = 0; calls++; serials.push(view.serial); if (calls < 50) requestFrame(); };
  function requestFrame() { if (rafId !== 0) return; rafId = clock.request(canvas, frameLoop); }
  requestFrame(); requestFrame(); requestFrame();
  check('handles are nonzero', rafId !== 0);
  // brot shape: return before re-requesting when a serial repeats
  let brotCalls = 0, lastSerial = -1, brotStuck = false;
  const brotLoop = (time, view) => { if (view.serial === lastSerial) { brotStuck = true; return; } lastSerial = view.serial; brotCalls++; if (brotCalls < 50) clock.request(canvas, brotLoop); };
  clock.request(canvas, brotLoop);
  // fluid shape: the callback time is the display timestamp
  const times = []; let grant = false, raf = 0;
  const tick = (time) => { raf = 0; times.push(time - host.time); grant = true; };
  const wake = () => { if (!raf && !grant) raf = clock.request(canvas, tick); };
  wake();
  let maxPerOpportunity = 0;
  for (let i = 0; i < 60; i++) { const before = host.rafCalls; host.step(); maxPerOpportunity = Math.max(maxPerOpportunity, host.rafCalls - before); wake(); }
  check('one callback per subscriber per opportunity', calls === 50 && brotCalls === 50 && !brotStuck);
  check('serials are unique per opportunity', new Set(serials).size === serials.length);
  check('all subscribers share one host request per opportunity', maxPerOpportunity <= 1 && host.maxQueued === 1);
  check('callback time is the display timestamp', times.length === 1 && times[0] === 0);
  const idle = host.rafCalls; for (let i = 0; i < 100; i++) host.step();
  check('no subscriber, no request', host.rafCalls === idle);
  const h = clock.request(canvas, () => { calls = -1; }); clock.cancel(h); host.step();
  check('cancel() removes the callback', calls === 50);
  check('the clock writes no pixel', canvas.writes.length === 0 && canvas.sizeWrites.length === 0);

  // the stage object the instruments read
  const win = {};
  const stage = installWaterStage(win, clock, { program: { bytes: new Uint8Array(WASM) } });
  let booted = 0; stage.register('water', () => { booted++; return 'mounted'; });
  check('stage: installed, registers and mounts an instrument', win.__aquariusStage === stage && stage.display === clock && stage.mount('water') === 'mounted' && booted === 1);
  const program = await stage.acquire();
  check('stage.acquire(): module, bytes and instance of the supplied program', program.mod instanceof WebAssembly.Module && program.bytes.byteLength === WASM.length && typeof program.instance.exports.memory === 'object' && stage.memory === program.instance.exports.memory && (await stage.acquire()) === program);
  const record = { bytes: { observe: 1, section: 2 } };
  const fstage = installFluidStage({}, clock, { acquire: async () => record });
  check('stage.acquire(): a site loader is used verbatim', (await fstage.acquire()) === record);
  check('beach and brot install the same stage interface', typeof installBeachStage({}, clock).display.request === 'function' && typeof installBrotStage({}, clock).register === 'function');
  let missing = false; try { await createStage(clock).acquire(); } catch { missing = true; }
  check('stage.acquire() without a program is refused (negative_control)', missing);
}
{
  // the driver's own display facade: an instrument callback and the surface write share one opportunity
  const host = new Host({ cssWidth: 390, cssHeight: 844, dpr: 1 });
  const driver = new LiquidLightDriver({ canvas: host.canvas, wasm: module, world: createGlassWorld({ entities: 300 }), env: host.env });
  await driver.start();
  const log = []; let n = 0;
  const sub = (time, view) => { log.push({ opportunity: host.opportunity, inCallback: host.inCallback, serial: view.serial, width: view.width, writesBefore: host.canvas.writes.length }); if (++n < 5) driver.display.request(host.canvas, sub); };
  const handle = driver.display.request(host.canvas, sub);
  host.run(64);
  check('driver facade: callbacks run inside the frame, once per opportunity, before the write', handle !== 0 && log.length === 5 && log.every((e) => e.inCallback) && new Set(log.map((e) => e.opportunity)).size === 5 && log[0].writesBefore === 0 && new Set(log.map((e) => e.serial)).size === 5);
  check('driver facade: the view reports the lattice size', log.every((e) => e.width === 390) && driver.display.read(host.canvas).height === 844);
  driver.destroy();
}

// ═══ 8. Layer 1 feeds (stage 2) against the real core ════════════════════════════════════════════
section = 'stage2';
async function bareSurface(width, height, world = {}) {
  const host = new Host({ cssWidth: width, cssHeight: height, dpr: 1 });
  const driver = new LiquidLightDriver({ canvas: host.canvas, wasm: module, world, env: host.env });
  await driver.start(); host.run(16);
  return { host, driver, core: driver.core };
}
const accBytes = (core) => new Uint8Array(core.memory.buffer, core.exports.ll_debug_ptr(0), Number(core.exports.ll_debug_bytes(0))).slice();
{
  // water: 8,192 parcels
  const { host, driver, core } = await bareSurface(780, 844);
  const empty = host.canvas.pixels.slice(), acc0 = accBytes(core);
  const px = new Float32Array(WATER_PARCEL_COUNT), py = new Float32Array(WATER_PARCEL_COUNT), pz = new Float32Array(WATER_PARCEL_COUNT), n3a = new Uint8Array(WATER_PARCEL_COUNT);
  for (let i = 0; i < WATER_PARCEL_COUNT; i++) { px[i] = 200 + (i % 128) * 3; py[i] = 300 + Math.floor(i / 128) * 4; pz[i] = (i % 7) / 8; n3a[i] = 1; }
  const feed = createWaterFeed(core, { project: (x, y, z) => ({ x, y, depth: z }) });
  const first = feed.update({ px, py, pz, n3a });
  driver.request(); host.run(16);
  check('water: 8,192 parcels deposit and the lattice audits exact', first === WATER_PARCEL_COUNT && core.audit() === 0 && core.exports.ll_verify_layer2() === 0, `${feed.feed.deltas} deposits`);
  check('water: the deposits changed the image', countDiff(host.canvas.pixels, empty) > 0);
  n3a.fill(0);
  const d0 = feed.feed.deltas, p0 = driver.stats.presents;
  const still = feed.update({ px, py, pz, n3a });
  driver.request(); host.run(16);
  check('water: parcels at rest emit 0 deposits and wake 0 observers', still === 0 && feed.feed.deltas === d0 && driver.stats.presents === p0);
  for (let i = 0; i < 64; i++) { n3a[i * 100] = 2; px[i * 100] += 40; }
  const moved = feed.update({ px, py, pz, n3a });
  driver.request(); host.run(16);
  check('water: 64 moving parcels emit 128 deposits', moved === 64 && feed.feed.deltas === d0 + 128 && core.audit() === 0);
  feed.clear(); driver.request(); host.run(16);
  check('water: removing every deposit returns the accumulators and the image exactly', eqBytes(accBytes(core), acc0) && eqBytes(host.canvas.pixels, empty) && core.audit() === 0);
  driver.destroy();
}
{
  // a world that owns its history: 30,000 exchanges (the event log holds 4,096), then a rewind through the driver
  const world = { cells: null, beforeRewind() { this.cells.rewind(); } };
  const { host, driver, core } = await bareSurface(640, 480, world);
  const feed = new CellFeed(core, 4000, 1, { journal: true });
  world.cells = feed;
  const { columnsU, columnsV } = core.lattice();
  let seed = 12345;
  const rnd = (n) => { seed = (Math.imul(seed, 1103515245) + 12345) >>> 0; return (seed >>> 8) % n; };
  for (let i = 0; i < 2000; i++) feed.update(i, rnd(columnsU), rnd(columnsV), rnd(8), 2048 + rnd(30000));
  driver.request(); host.run(16);
  const anchored = core.anchor() === 0;
  feed.mark();
  const acc1 = accBytes(core), img1 = host.canvas.pixels.slice(), chain1 = core.header().chain;
  let refused = 0;
  for (let f = 0; f < 30; f++) {
    for (let k = 0; k < 500; k++) if (feed.update(rnd(4000), rnd(columnsU), rnd(columnsV), rnd(8), k % 7 === 0 ? 0 : 2048 + rnd(30000)) < 0) refused++;
    driver.request(); host.run(16);
  }
  const exact = core.audit() === 0 && core.exports.ll_verify_layer2() === 0;
  const journaled = feed.journaled, exchanges = feed.deltas;
  check('exchange feed: 30 frames of 500 item changes stay exact with no refusal', anchored && refused === 0 && exact && exchanges > 4096 + 2000, `${exchanges} exchanges, ${journaled} journal entries`);
  const moved = !eqBytes(accBytes(core), acc1);
  const frames = driver.rewind();
  host.run(8);
  check('exchange feed: the feed returns its exchanges and the driver rewind restores accumulators, image and chain', moved && frames > 0
        && eqBytes(accBytes(core), acc1) && eqBytes(host.canvas.pixels, img1) && core.header().chain === chain1 && core.audit() === 0
        && core.exports.ll_verify_layer2() === 0 && feed.journaled === 0, `${frames} frames unwound`);
  // the logged entry refuses the event that does not fit and changes nothing
  let ok = 0, rc = 0;
  const accBefore = accBytes(core);
  for (let i = 0; i < 4200 && rc === 0; i++) { rc = core.depositCell(2, 2, 1, 1, 4096, 0, 0, i % 2 ? -1 : 1); if (rc === 0) ok++; }
  check('logged deposits: the 4,097th between anchors is refused with the state unchanged', ok === 4096 && rc === -3 && eqBytes(accBytes(core), accBefore));
  driver.destroy();
}
{
  // beach: 512 x 256 shore record
  const { host, driver, core } = await bareSurface(1024, 512);
  const record = new Float32Array(SHORE_COLUMNS * SHORE_ROWS * 4);
  for (let j = 0; j < SHORE_ROWS; j++) for (let i = 0; i < SHORE_COLUMNS; i++) record[(j * SHORE_COLUMNS + i) * 4 + 1] = i < 300 ? (300 - i) / 150 : 0;
  const feed = createBeachFeed(core, { project: (x, z, depth) => ({ x: x * 20, y: z * 20, depth: Math.min(0.99, depth / 2) }) });
  const first = feed.update(record);
  driver.request(); host.run(16);
  check('beach: the wet columns of the record deposit', first === 150 * 128 && core.audit() === 0, `${first} columns`);
  check('beach: an unchanged record emits 0 deposits', feed.update(record) === 0);
  for (let i = 0; i < 100; i += 2) record[(40 * SHORE_COLUMNS + i) * 4 + 1] = 0;
  const changed = feed.update(record);
  driver.request(); host.run(16);
  check('beach: 50 dried columns change 50 deposits', changed === 50 && core.audit() === 0 && core.exports.ll_verify_layer2() === 0);
  driver.destroy();
}
{
  // fluid: frame.count, frame.xyz and a projection to [0, 1]
  const { host, driver, core } = await bareSurface(640, 480);
  const acc0 = accBytes(core);
  const count = 5000, xyz = new Float32Array(count * 3);
  for (let i = 0; i < count; i++) { xyz[3 * i] = (i % 100) / 100; xyz[3 * i + 1] = Math.floor(i / 100) / 50; xyz[3 * i + 2] = 0.5; }
  const feed = createFluidFeed(core, { project: (x, y) => ({ u: 0.1 + 0.8 * x, v: 0.1 + 0.8 * y }), depthOf: (x, y, z) => z });
  const n1 = feed.update({ count, xyz });
  driver.request(); host.run(16);
  check('fluid: 5,000 parcels deposit through project()', n1 === 5000 && core.audit() === 0);
  const n2 = feed.update({ count: 4000, xyz });
  check('fluid: parcels that leave the frame are removed', n2 === 1000);
  feed.clear();
  check('fluid: exact removal returns the accumulators', eqBytes(accBytes(core), acc0));
  driver.destroy();
}
{
  // brot: the orbit plate as the query backend
  const host = new Host({ cssWidth: 320, cssHeight: 240, dpr: 2 });
  const world = createBrotWorld();
  const driver = new LiquidLightDriver({ canvas: host.canvas, wasm: module, world, env: host.env });
  await driver.start(); host.run(16);
  const core = driver.core, W = 640, H = 480, table = await LiquidLightCore.displayTable(module);
  const plate = new Uint32Array(W * H);
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) plate[y * W + x] = packRadiance((x * 1023 / (W - 1)) | 0, (y * 1023 / (H - 1)) | 0, ((x ^ y) * 4) & 1023);
  const writes0 = host.canvas.writes.length;
  world.submit(plate, W, H);
  check('brot: submit() writes nothing and requests one opportunity', host.canvas.writes.length === writes0 && host.raf.length === 1);
  host.run(16);
  let exact = true;
  for (let i = 0; i < W * H && exact; i++) {
    const v = plate[i], o = 4 * i;
    if (host.canvas.pixels[o] !== table[v & 1023] || host.canvas.pixels[o + 1] !== table[(v >>> 10) & 1023] || host.canvas.pixels[o + 2] !== table[(v >>> 20) & 1023]) exact = false;
  }
  check('brot: every device pixel shows its own plate value', exact && world.ledger.samples === W * H);
  check('brot: at rest every observer sleeps and the seal holds', host.raf.length === 0 && core.header().n3a[0] === W * H && core.sealAudit() && core.parityScan() === 0);
  const p0 = driver.stats.presents;
  world.submit(plate, W, H); host.run(16);
  check('brot: an identical plate presents 0 pixels', driver.stats.presents === p0);
  for (let y = 100; y < 132; y++) for (let x = 200; x < 264; x++) plate[y * W + x] = packRadiance(1023, 0, 0);
  world.submit(plate, W, H); host.run(16);
  const last = host.canvas.writes[host.canvas.writes.length - 1];
  check('brot: a changed 64 x 32 tile presents exactly its rectangle', driver.stats.presents === p0 + 1 && last.x === 200 && last.y === 100 && last.width === 64 && last.height === 32, `${last.x},${last.y} ${last.width}x${last.height}`);
  // a publication that names its changed rectangle holds only the columns under it
  for (let y = 300; y < 316; y++) for (let x = 400; x < 432; x++) plate[y * W + x] = packRadiance(0, 1023, 0);
  const samples0 = world.ledger.samples, p1 = driver.stats.presents;
  world.submit(plate, W, H, [[400, 300, 432, 316]]);
  host.run(16);
  const last2 = host.canvas.writes[host.canvas.writes.length - 1];
  check('brot: a publication with its changed rectangle re-observes only the columns under it', world.ledger.samples - samples0 === 32 * 32
        && driver.stats.presents === p1 + 1 && last2.x === 400 && last2.y === 300 && last2.width === 32 && last2.height === 16
        && core.header().n3a[0] === W * H, `${world.ledger.samples - samples0} observers re-observed for a 32 x 16 change`);
  driver.destroy();
}
{
  // denserender: the integer phase lattice of the real particle pack
  const pack = path.join(ROOT, 'refs/denserender/scenes/aquarius-loop/particles.bin');
  const inc = increments();
  const ref = (t) => ((t * 25) % 22500) * 65536;
  check('denserender: increments equal the engine formula', ZM.modulus === 22500 * 65536 && [16, 15, 14, 13, 12].every((t, s) => inc.forward[s] === ref(t)) && inc.forward[5] === ref(6) && [...inc.forward].every((f, s) => addmod(f, inc.backward[s]) === 0));
  if (existsSync(pack)) {
    const parts = parseParticles(readFileSync(pack));
    let inRange = true; for (let i = 0; i < parts.count; i++) if (parts.p0[i] >= ZM.modulus || parts.l0[i] >= ZM.modulus) inRange = false;
    check('denserender: 133,941 real records parse and every phase lies on Z_M', parts.count === 133941 && inRange);
    const p = parts.p0.slice(), l = parts.l0.slice();
    const t0 = performance.now();
    for (let f = 0; f < ZM.periodFrames; f++) advance(p, l, parts.meta, inc.forward);
    check('denserender: 900 forward frames return every phase to its start', eqBytes(p, parts.p0) && eqBytes(l, parts.l0), `${(performance.now() - t0).toFixed(0)} ms for ${parts.count * 900} particle steps`);
    advance(p, l, parts.meta, inc.forward);
    check('denserender: one frame moves the state (negative_control for the closure check)', !eqBytes(p, parts.p0));
    const { host, driver, core } = await bareSurface(780, 844);
    const acc0 = accBytes(core), empty = host.canvas.pixels.slice();
    const feed = createPhaseFeed(core, parts, { stride: 8 });
    feed.deposit(); driver.request(); host.run(16);
    const accStart = accBytes(core), image = host.canvas.pixels.slice();
    check('denserender: phase feed deposits and audits exact', core.audit() === 0 && core.exports.ll_verify_layer2() === 0 && countDiff(image, empty) > 0, `${feed.count} particles, ${feed.feed.deltas} deposits`);
    for (let f = 0; f < 5; f++) { feed.step(inc.forward); driver.request(); host.run(16); }
    const moved = !eqBytes(accBytes(core), accStart);
    for (let f = 0; f < 5; f++) { feed.step(inc.backward); driver.request(); host.run(16); }
    check('denserender: 5 frames forward and 5 back return phases, accumulators and image exactly', moved && feed.closed() && eqBytes(accBytes(core), accStart) && eqBytes(host.canvas.pixels, image) && core.audit() === 0);
    feed.feed.clear();
    check('denserender: clearing the feed returns the vacuum accumulators', eqBytes(accBytes(core), acc0));
    driver.destroy();
    measured.denserender = { records: parts.count, phase_feed_particles: feed.count };
  } else if (existsSync(path.join(ROOT, 'refs'))) {
    check('denserender: particle pack present in refs/', false, 'refs/denserender/scenes/aquarius-loop/particles.bin is missing');
  }
  // trail feed with synthetic materialized points (10 floats per point)
  const { host, driver, core } = await bareSurface(640, 480);
  const acc0 = accBytes(core), n = 2000, pts = new Float32Array(n * 10);
  for (let i = 0; i < n; i++) { pts[10 * i] = (i % 50) / 50; pts[10 * i + 1] = Math.floor(i / 50) / 40; pts[10 * i + 2] = 0.3; pts[10 * i + 3] = i % 10 === 0 ? 0 : 0.8; }
  const trail = createTrailFeed(core, { project: (x, y, z) => ({ x: 40 + x * 560, y: 40 + y * 400, depth: z }) });
  const live = trail.update(pts);
  driver.request(); host.run(16);
  check('denserender: trail points deposit; points with opacity 0 hold nothing', live === 1800 && core.audit() === 0);
  trail.clear();
  check('denserender: trail feed removal is exact', eqBytes(accBytes(core), acc0));
  driver.destroy();
}
{
  // jolt: the drafting sheet on the display clock, exact device-pixel size
  const host = new Host({ cssWidth: 390, cssHeight: 844, dpr: 3 });
  const clock = new LiquidLightDisplayClock({ env: host.env });
  const size = nativeSize(host.canvas, host.dpr);
  check('jolt: exact device-pixel size at DPR 3 (the sheet caps DPR at 2)', size.width === 1170 && size.height === 2532);
  let draws = 0, moving = 3;
  const loop = createSheetLoop(clock, host.canvas, () => { draws++; moving--; }, { moving: () => moving > 0 });
  loop.start(); host.run(64);
  const afterStart = draws, requests = host.rafCalls;
  for (let i = 0; i < 100; i++) host.step();
  check('jolt: the sheet draws while it moves and requests nothing at rest', afterStart === 3 && draws === 3 && host.rafCalls === requests);
  loop.wake(); loop.wake(); host.run(8);
  check('jolt: wake() gives one draw per opportunity', draws === 4);
  loop.stop(); loop.wake(); host.run(8);
  check('jolt: a stopped sheet draws nothing', draws === 4);
}

// ═══ 9. single-load persistent site surfaces ═════════════════════════════════════════════════════
section = 'site';
function page(host, boxes) {
  const elements = boxes.map((b, i) => ({ id: `card-${i}`, dataset: { liquidlightMaterial: '0', liquidlightSlab: String(2 + i) }, box: b,
    getBoundingClientRect() { return { left: this.box[0], top: this.box[1] - host.scrollY, right: this.box[0] + this.box[2], bottom: this.box[1] - host.scrollY + this.box[3] }; } }));
  host.scrollY = 0;
  return Object.assign(host.document, { querySelectorAll: () => elements, fonts: new Target() });
}
const mapStore = () => { const m = new Map(); return { m, get: async (k) => m.get(k) ?? null, set: async (k, v) => { m.set(k, v); } }; };
for (const [name, mount] of [['aquariuslab.org', mountAquariuslab], ['colony.technology', mountColonyTechnology]]) {
  const boxes = [[40, 120, 300, 180], [40, 340, 300, 220], [60, 600, 260, 140]];
  const store = mapStore();
  const h1 = new Host({ cssWidth: 390, cssHeight: 844, dpr: 2 });
  const t0 = performance.now();
  const s1 = await mount({ canvas: h1.canvas, wasm: module, document: page(h1, boxes), window: h1.window, env: h1.env, store });
  h1.run(32);
  const buildMs = performance.now() - t0;
  const saved = await s1.world.stored;
  check(`${name}: first load builds, comes to rest and stores the sealed surface`, h1.raf.length === 0 && s1.driver.core.audit() === 0 && s1.world.layout.size === 3 && store.m.size === 1 && saved.stored > 0, `${saved.bytes} bytes sealed, ${saved.stored} bytes stored`);
  check(`${name}: the surface style is the full camera plane`, h1.canvas.style.cssText === LIQUIDLIGHT_SURFACE_CSS && /100lvh/.test(LIQUIDLIGHT_SURFACE_CSS));
  const pixels = h1.canvas.pixels.slice();
  if (name === 'aquariuslab.org') check(`${name}: the stage shares the surface's display clock`, typeof h1.window.__aquariusStage?.display?.request === 'function');
  else check(`${name}: no stage is installed on a static site`, h1.window.__aquariusStage === undefined);

  const h2 = new Host({ cssWidth: 390, cssHeight: 844, dpr: 2 });
  const t1 = performance.now();
  const s2 = await mount({ canvas: h2.canvas, wasm: module, document: page(h2, boxes), window: h2.window, env: h2.env, store });
  h2.run(32);
  const loadMs = performance.now() - t1;
  check(`${name}: second load restores: 1 frame, 1 write, 0 observers woken`, s2.driver.stats.restores === 1 && s2.driver.stats.frames === 1 && h2.canvas.writes.length === 1 && s2.driver.stats.resizes === 0 && h2.raf.length === 0);
  check(`${name}: restored display memory equals the first load`, eqBytes(h2.canvas.pixels, pixels) && s2.driver.core.audit() === 0);
  // scroll: the cards move 64 CSS px; the layout arrives as sparse deposit differences
  const deposits0 = s2.world.layout.deposits, writes0 = h2.canvas.writes.length;
  h2.scrollY = 64; h2.window.dispatch('scroll');
  check(`${name}: scroll notification writes nothing`, h2.canvas.writes.length === writes0 && h2.raf.length === 1);
  h2.run(32);
  const w = h2.canvas.writes[h2.canvas.writes.length - 1];
  check(`${name}: scroll re-deposits only the moved slabs and presents a bounded rectangle`, s2.world.layout.deposits > deposits0 && h2.canvas.writes.length === writes0 + 1 && w.width < 780 && s2.driver.core.audit() === 0 && s2.driver.core.exports.ll_verify_layer2() === 0, `${s2.world.layout.deposits - deposits0} deposits, wrote ${w.width}x${w.height}`);
  // the same scroll on a freshly built page gives the same image
  const h3 = new Host({ cssWidth: 390, cssHeight: 844, dpr: 2 });
  const doc3 = page(h3, boxes); h3.scrollY = 64;
  const s3 = await mount({ canvas: h3.canvas, wasm: module, document: doc3, window: h3.window, env: h3.env, store: null });
  h3.run(32);
  check(`${name}: restored-then-scrolled equals built-at-that-scroll`, eqBytes(h2.canvas.pixels, h3.canvas.pixels));
  // an altered stored surface is refused and the page builds from its layout
  const key = [...store.m.keys()][0], rec = await loadSurface(store, key, 780, 1688);
  const bad = rec.memory.slice(); bad[s1.driver.core.exports.ll_observer_words() + 99] ^= 2;
  const badStore = { get: async () => ({ width: 780, height: 1688, bytes: bad.length, packed: false, memory: bad, layout: rec.layout }), set: async () => {} };
  const h4 = new Host({ cssWidth: 390, cssHeight: 844, dpr: 2 });
  const s4 = await mount({ canvas: h4.canvas, wasm: module, document: page(h4, boxes), window: h4.window, env: h4.env, store: badStore });
  h4.run(32);
  check(`${name}: an altered stored surface is refused; the page builds from its layout`, s4.driver.stats.restoreRefusals === 1 && s4.driver.stats.restores === 0 && eqBytes(h4.canvas.pixels, pixels));
  measured[`site_${name}`] = { lattice: '780x1688', sealed_bytes: saved.bytes, stored_bytes: saved.stored, first_load_ms_wasm: +buildMs.toFixed(1), restored_load_ms_wasm: +loadMs.toFixed(1) };
  for (const s of [s1, s2, s3, s4]) s.destroy();
}
{
  // jolt sheet world: panels as slabs
  const host = new Host({ cssWidth: 390, cssHeight: 844, dpr: 1 });
  const doc = page(host, [[20, 40, 200, 100]]);
  const world = createSheetWorld({ document: doc });
  const driver = new LiquidLightDriver({ canvas: host.canvas, wasm: module, world, env: host.env });
  await driver.start(); host.run(32);
  check('jolt: sheet panels deposit as slabs and the surface rests', world.layout.size === 1 && host.raf.length === 0 && driver.core.audit() === 0);
  driver.destroy();
}
{
  // layout feed algebra: set, move, clear
  const { driver, core } = await bareSurface(320, 240);
  const acc0 = accBytes(core), feed = new LayoutFeed(core);
  feed.set([{ id: 'a', x: 10, y: 10, width: 100, height: 50 }, { id: 'b', x: 150, y: 100, width: 64, height: 64 }]);
  const d1 = feed.deposits;
  feed.set([{ id: 'a', x: 10, y: 10, width: 100, height: 50 }, { id: 'b', x: 166, y: 100, width: 64, height: 64 }]);
  const moveOnly = feed.deposits - d1;
  feed.clear();
  check('layout feed: an unmoved slab emits 0 deposits; clear() is exact', moveOnly > 0 && moveOnly <= 2 * 6 * 5 && eqBytes(accBytes(core), acc0), `${d1} deposits to build, ${moveOnly} to move one slab`);
  // sparse cell feed: capacity and exact removal
  const cf = new CellFeed(core, 4, 1);
  cf.update(0, 3, 3, 2, 4096); cf.update(0, 3, 3, 2, 4096); cf.update(0, 4, 3, 2, 4096); cf.clear();
  check('cell feed: repeated identical updates emit nothing; removal is exact', cf.deltas === 4 && eqBytes(accBytes(core), acc0));
  void saveSurface; void PlateLedger;
  driver.destroy();
}

// ═══ 10. static checks on the sources ════════════════════════════════════════════════════════════
section = 'source';
{
  const src = readFileSync(path.join(ROOT, 'driver/liquidlight-driver.mjs'), 'utf8');
  check('driver: zero imports (one self-contained ESM module)', !/^\s*import\s/m.test(src) && !/\brequire\(/.test(src));
  check('driver: no timer and no off-callback draw path', !/setTimeout|setInterval|requestIdleCallback/.test(src) && (src.match(/putImageData\(/g) ?? []).length === 1 && (src.match(/presenter\.present\(/g) ?? []).length === 1);
  let relative = true, verified = 0, unverified = 0;
  for (const f of ['shared', 'glass', 'water', 'beach', 'brot', 'fluid', 'denserender', 'jolt', 'site', 'aquariuslab-org', 'colony-technology', 'index']) {
    const text = readFileSync(path.join(ROOT, `driver/adapters/${f}.mjs`), 'utf8');
    for (const m of text.matchAll(/^\s*import[^'"]*['"]([^'"]+)['"]/gm)) if (!m[1].startsWith('./') && !m[1].startsWith('../')) relative = false;
    if (/\.putImageData\s*\(|\.getContext\s*\(/.test(text)) relative = false;
  }
  for (const a of ADAPTERS) for (const s of a.seams) { if (s.verified) verified++; else unverified++; }
  check('adapters: only relative imports, and no adapter writes pixels', relative);
  check('adapters: nine targets registered with their integration points', ADAPTERS.length === 9 && verified > 0, `${verified} integration points read in refs/, ${unverified} labelled unverified`);
  // every integration point marked verified names a file that exists in refs/ (when local refs/ is mounted)
  if (existsSync(path.join(ROOT, 'refs'))) {
    let present = 0, absent = [];
    for (const a of ADAPTERS) for (const s of a.seams) {
      if (!s.verified) continue;
      const base = s.file.startsWith('refs/') ? path.join(ROOT, s.file) : path.join(ROOT, 'refs', a.id, s.file);
      if (existsSync(base)) present++; else absent.push(`${a.id}:${s.file}`);
    }
    check('adapters: every verified integration point names a file present in refs/', absent.length === 0, absent.length ? absent.join(', ') : `${present} files`);
  }
  measured.adapters = { targets: ADAPTERS.map((a) => a.id), integration_points_verified: verified, integration_points_unverified: unverified };
  // the reference page: one surface, one control, local modules only (it is not opened in a browser here)
  const page = readFileSync(path.join(ROOT, 'driver/demo/index.html'), 'utf8');
  const imports = [...page.matchAll(/from '([^']+)'/g)].map((m) => m[1]).concat([...page.matchAll(/new URL\('([^']+)'/g)].map((m) => m[1]));
  const local = imports.length === 3 && imports.every((p) => p.startsWith('../') && existsSync(path.join(ROOT, 'driver/demo', p)));
  check('reference page: viewport-fit=cover, one canvas, one control, three local modules, no external resource',
        /viewport-fit=cover/.test(page) && (page.match(/<canvas/g) ?? []).length === 1 && (page.match(/<button/g) ?? []).length === 1
        && local && !/https?:\/\//.test(page) && /100lvh/.test(page), imports.join(', '));
}

await settle();
const failed = results.filter((r) => !r.ok).length;
console.log(`VERIFY_DRIVER checks=${results.length} failed=${failed}`);
if (OUT) {
  const doc = { schema: 'liquidlight.driver-verification.v0', provenance_tag: 'measured', node: process.version, platform: `${process.platform}-${process.arch}`,
                core_wasm_bytes: WASM.length, checks: results.length, failed, measured, results };
  writeFileSync(path.isAbsolute(OUT) ? OUT : path.join(ROOT, OUT), JSON.stringify(doc, null, 1) + '\n');
}
process.exit(failed ? 1 : 0);
