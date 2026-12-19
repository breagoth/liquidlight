// bench_glass_shatter_wasm.mjs: wasm32 host of the Glass-Shatter Proof Benchmark.
//
// Drives wasm/liquidlight_bench.wasm (the freestanding 0-import core plus the experiment step machine) with the
// identical schedule as tests/bench_glass_shatter.c. This host supplies the clock (process.hrtime), the observer
// backend (the wasm core itself), and the reference copy for the restore comparison, and writes the same JSON
// schema as the native host.
//
// Usage: node tests/bench_glass_shatter_wasm.mjs [--lattice mobile|4k|WxH]... [--n a,b,c] [--out file] [--quiet]

import { readFileSync, writeFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { dirname, join } from 'node:path';
import os from 'node:os';

const here = dirname(fileURLToPath(import.meta.url));
const wasmPath = join(here, '..', 'wasm', 'liquidlight_bench.wasm');

const XOP = { DONE: 0, UNIT: 1, OBSERVE: 2, AUDIT: 3, SNAPSHOT: 4, COMPARE: 5 };
const XL = { COLD_BEGIN: 2, COLD_END: 3, STILL_BEGIN: 4, STILL_END: 5, SHATTER_BEGIN: 10, UNFOLD: 23, SEAL_COMMIT: 26,
             CARRIER_TAG: 28, NAIVE: 21, OBS_COLD: 30, OBS_SHATTER: 34, OBS_REPLAY: 35, COUNT: 40 };
const REPLICAS = 4, SHATTER_FRAMES = 16, STEP_BUDGET = 12, MANT = 0x7FFFFF;

function parseArgs(argv) {
  const a = { lattices: [], ns: [], out: null, quiet: false, seed: 0x51A7C0FFEEn, ringMb: 64, label: 'wasm32-simd128', fullSweep: false };
  for (let i = 2; i < argv.length; i++) {
    const k = argv[i];
    if (k === '--lattice') {
      const v = argv[++i];
      if (v === 'mobile') a.lattices.push([1170, 2532]);
      else if (v === '4k') a.lattices.push([3840, 2160]);
      else { const m = /^(\d+)x(\d+)$/.exec(v); if (m) a.lattices.push([Number(m[1]), Number(m[2])]); }
    } else if (k === '--n') a.ns = argv[++i].split(',').map(Number);
    else if (k === '--out') a.out = argv[++i];
    else if (k === '--quiet') a.quiet = true;
    else if (k === '--seed') a.seed = BigInt(argv[++i]);
    else if (k === '--ring-mb') a.ringMb = Number(argv[++i]);
    else if (k === '--backend-name') a.label = argv[++i];
    else if (k === '--full-seal-sweep') a.fullSweep = true;
  }
  if (!a.lattices.length) a.lattices = [[1170, 2532], [3840, 2160]];
  if (!a.ns.length) a.ns = [100, 1000, 10000, 100000, 1000000];
  return a;
}

const nowNs = () => Number(process.hrtime.bigint());

class Series {
  constructor() { this.v = []; this.totalNs = 0; this.items = 0; }
  push(value, ns, items) { this.v.push(value); this.totalNs += ns; this.items += items; }
  pct(q) {
    if (!this.v.length) return 0;
    const c = Float64Array.from(this.v).sort();
    return c[Math.min(c.length - 1, Math.floor(q * (c.length - 1) + 0.5))];
  }
}

function cstr(mem, ptr) {
  const u8 = new Uint8Array(mem.buffer);
  let end = ptr;
  while (u8[end] !== 0) end++;
  return new TextDecoder().decode(u8.subarray(ptr, end));
}

async function runOne(bytes, w, h, n, seed, flags, ringMb, quiet) {
  const { instance } = await WebAssembly.instantiate(bytes, {});
  const x = instance.exports;
  const mem = x.memory;
  const base = (x.__heap_base.value + 15) & ~15;
  const cfgPtr = base;
  const need = () => { if (mem.buffer.byteLength < cfgPtr + 64) mem.grow(1); };
  need();
  let dv = new DataView(mem.buffer);
  dv.setUint32(cfgPtr, w, true); dv.setUint32(cfgPtr + 4, h, true); dv.setUint32(cfgPtr + 8, 4, true);
  dv.setUint32(cfgPtr + 12, 10, true); dv.setUint32(cfgPtr + 16, n + 16, true); dv.setUint32(cfgPtr + 20, ringMb << 20, true);
  dv.setUint32(cfgPtr + 24, 0, true); dv.setUint32(cfgPtr + 28, 0, true);
  dv.setBigUint64(cfgPtr + 32, 0n, true); dv.setBigUint64(cfgPtr + 40, 0n, true);
  const arenaBytes = Number(x.ll_arena_bytes(cfgPtr));
  const arenaPtr = cfgPtr + 64;
  const total = arenaPtr + arenaBytes;
  if (mem.buffer.byteLength < total) mem.grow(Math.ceil((total - mem.buffer.byteLength) / 65536));
  if (x.ll_init(arenaPtr, BigInt(arenaBytes), cfgPtr) !== 0) throw new Error('ll_init failed');

  const px = w * h, ncell = x.ll_lattice_info(4), ntex = x.ll_lattice_info(5);
  const perItem = Array.from({ length: XL.COUNT }, () => new Series());
  const perUnit = Array.from({ length: XL.COUNT }, () => new Series());
  const rep = Array.from({ length: 1 + REPLICAS }, () => new Series());
  let refObs = null, refCell = null, refPlate = null;
  x.ll_exp_begin(n, seed, flags);
  const tStart = nowNs();
  for (;;) {
    const t0 = nowNs();
    const op = x.ll_exp_next();
    if (op === XOP.DONE) break;
    if (op === XOP.OBSERVE) {
      const label = x.ll_exp_value(0), first = x.ll_exp_value(1), count = x.ll_exp_value(2);
      const t1 = nowNs();
      x.ll_observe_batch(first, count);
      const dt = nowNs() - t1;
      if (count >= 256) perItem[label].push(dt / count, dt, count);
      else { perItem[label].totalNs += dt; perItem[label].items += count; }
      if (count >= 256 && (label === XL.OBS_SHATTER || label === XL.OBS_REPLAY)) {
        const r = label === XL.OBS_SHATTER ? 0 : x.ll_exp_value(3);
        if (r <= REPLICAS) rep[r].push(dt / count, dt, count);
      }
    } else if (op === XOP.UNIT) {
      const dt = nowNs() - t0;
      const label = x.ll_exp_value(0), count = x.ll_exp_value(1);
      perUnit[label].push(dt, dt, 1);
      if (count) perItem[label].push(dt / count, dt, count);
    } else if (op === XOP.AUDIT) {
      x.ll_exp_report(BigInt(x.ll_audit_rows(0, h)), 0n);
    } else if (op === XOP.SNAPSHOT) {
      refObs = new Uint32Array(mem.buffer, x.ll_observer_words(), px * 4).slice();
      refCell = new Uint32Array(mem.buffer, x.ll_cell_words(), ncell * 8).slice();
      refPlate = new Uint32Array(mem.buffer, x.ll_plate_words(), ntex * 4).slice();
    } else if (op === XOP.COMPARE) {
      const o = new Uint32Array(mem.buffer, x.ll_observer_words(), px * 4);
      const c = new Uint32Array(mem.buffer, x.ll_cell_words(), ncell * 8);
      const p = new Uint32Array(mem.buffer, x.ll_plate_words(), ntex * 4);
      let differing = 0, worst = 0;
      const bytesDiff = (a, b) => { let d = a ^ b, k = 0; for (let s = 0; s < 4; s++) { if (d & 0xFF) k++; d >>>= 8; } return k; };
      for (let i = 0; i < o.length; i++) if (o[i] !== refObs[i]) differing += bytesDiff(o[i], refObs[i]);
      for (let i = 0; i < c.length; i++) if (c[i] !== refCell[i]) differing += bytesDiff(c[i], refCell[i]);
      for (let i = 0; i < p.length; i++) if (p[i] !== refPlate[i]) differing += bytesDiff(p[i], refPlate[i]);
      for (let i = 0; i < px; i++) {
        const a0 = refObs[i * 4] & MANT, a1 = refObs[i * 4 + 1] & MANT, b0 = o[i * 4] & MANT, b1 = o[i * 4 + 1] & MANT;
        if (a0 === b0 && a1 === b1) continue;
        const ra = [a0 & 1023, (a0 >>> 10) & 1023, ((a0 >>> 20) | (a1 << 3)) & 1023];
        const rb = [b0 & 1023, (b0 >>> 10) & 1023, ((b0 >>> 20) | (b1 << 3)) & 1023];
        for (let ch = 0; ch < 3; ch++) worst = Math.max(worst, Math.abs(ra[ch] - rb[ch]));
      }
      x.ll_exp_report(BigInt(differing), BigInt(worst));
    }
  }
  const wallS = (nowNs() - tStart) * 1e-9;
  const best = new Series();
  const m = Math.min(...rep.map((s) => s.v.length));
  for (let i = 0; i < m; i++) best.push(Math.min(...rep.map((s) => s.v[i])), 0, 0);
  const results = {};
  const count = x.ll_exp_result_count();
  for (let i = 0; i < count; i++) results[cstr(mem, x.ll_exp_result_name(i))] = BigInt.asUintN(64, x.ll_exp_result(i));
  const labels = [];
  for (let lb = 0; lb < XL.COUNT; lb++) labels.push(cstr(mem, x.ll_exp_label_name(lb)));
  const run = { n, results, perItem, perUnit, rep, best, wallS, labels, peakRss: process.memoryUsage().rss, memoryBytes: mem.buffer.byteLength };
  if (!quiet) {
    console.error(`  ${w}x${h} N=${String(n).padEnd(8)} steps<=${results.max_steps} audit_mismatch=${results.shatter_audit_mismatch} ` +
      `shatter p50/p95/p99 = ${best.pct(0.5).toFixed(1)} / ${best.pct(0.95).toFixed(1)} / ${best.pct(0.99).toFixed(1)} ns per active observer ` +
      `(${best.v.length} batches, best of 5 passes), restore_abs_err=${results.restore_abs_err}, ${wallS.toFixed(1)} s`);
  }
  return run;
}

function slope(xs, ys) {
  let sx = 0, sy = 0, sxx = 0, sxy = 0, m = 0;
  for (let i = 0; i < xs.length; i++) {
    if (!(xs[i] > 0 && ys[i] > 0)) continue;
    const lx = Math.log(xs[i]), ly = Math.log(ys[i]);
    sx += lx; sy += ly; sxx += lx * lx; sxy += lx * ly; m++;
  }
  const den = m * sxx - sx * sx;
  return m >= 2 && den !== 0 ? (m * sxy - sx * sy) / den : 0;
}

const num = (v) => Number(v);
const hex16 = (v) => v.toString(16).padStart(16, '0');

function runJson(r) {
  const R = r.results, obs = num(R.observers), qc = num(R.shatter_query_count);
  const results = {};
  for (const [k, v] of Object.entries(R)) results[k] = k.startsWith('chain_') ? hex16(v) : num(v);
  const timing = {};
  for (let lb = 1; lb < XL.COUNT; lb++) {
    const it = r.perItem[lb], un = r.perUnit[lb];
    if (!it.v.length && !un.v.length && !it.items) continue;
    timing[r.labels[lb]] = {
      samples: it.v.length, items: it.items, total_ms: it.totalNs * 1e-6, ns_per_item_min: it.pct(0), ns_per_item_p50: it.pct(0.5),
      ns_per_item_p95: it.pct(0.95), ns_per_item_p99: it.pct(0.99), ns_per_item_mean: it.items ? it.totalNs / it.items : 0,
      unit_ms_p50: un.pct(0.5) * 1e-6, unit_ms_max: un.pct(1) * 1e-6,
    };
  }
  const npx = num(R.naive_px);
  return {
    entities: r.n, wall_seconds: r.wallS, peak_rss_bytes: r.peakRss, wasm_linear_memory_bytes: r.memoryBytes, results, timing,
    stage2_latency_ns_per_active_observer: {
      timed_region: 'query + observer commit + N2 tuple + two seal tags', batches: r.best.v.length,
      first_pass: { p50: r.rep[0].pct(0.5), p95: r.rep[0].pct(0.95), p99: r.rep[0].pct(0.99) },
      best_of_passes: { passes: 1 + REPLICAS, p50: r.best.pct(0.5), p95: r.best.pct(0.95), p99: r.best.pct(0.99) },
    },
    derived: {
      stage1_still_sleep_ratio: num(R.still_sleeping_min) / obs,
      stage1_ripple_sleep_ratio_min: num(R.ripple_sleeping_min) / obs,
      stage1_cold_frame_ms: (r.perUnit[XL.COLD_BEGIN].totalNs + r.perItem[XL.OBS_COLD].totalNs + r.perUnit[XL.COLD_END].totalNs) * 1e-6,
      stage1_cold_ns_per_observer_p50: r.perItem[XL.OBS_COLD].pct(0.5),
      stage1_still_frame_us_p50: (r.perUnit[XL.STILL_BEGIN].pct(0.5) + r.perUnit[XL.STILL_END].pct(0.5)) * 1e-3,
      stage2_mean_steps_per_query: qc ? num(R.shatter_query_steps) / qc : 0,
      stage2_changed_fraction_of_queries: qc ? num(R.shatter_changed_queries) / qc : 0,
      stage2_active_fraction_peak: num(R.shatter_active_peak) / obs,
      stage2_world_field_wake_ms_p50: r.perUnit[XL.SHATTER_BEGIN].pct(0.5) * 1e-6,
      stage3_unfold_ms: r.perUnit[XL.UNFOLD].pct(0.5) * 1e-6,
      seal_envelope_commit_ns: r.perItem[XL.SEAL_COMMIT].pct(0.5),
      seal_carrier_tag_ns: r.perItem[XL.CARRIER_TAG].pct(0.5),
      reference_mean_abs_transmittance_err: npx ? num(R.naive_abs_err_sum) / (255 * 3 * npx) : 0,
      reference_mean_signed_transmittance_err: npx ? (num(R.naive_pos_err_sum) - num(R.naive_neg_err_sum)) / (255 * 3 * npx) : 0,
    },
  };
}

function criteria(runs) {
  const xs = runs.map((r) => r.n);
  const p50 = runs.map((r) => r.best.pct(0.5)), p95 = runs.map((r) => r.best.pct(0.95)), p99 = runs.map((r) => r.best.pct(0.99));
  const naive = runs.map((r) => r.perItem[XL.NAIVE].pct(0.5));
  const ratio = (a) => (Math.min(...a) > 0 ? Math.max(...a) / Math.min(...a) : 0);
  let c1 = true, c2 = true, c6 = true, c7 = true, c8 = true;
  for (const r of runs) {
    const R = r.results, g = (k) => num(R[k]);
    if (g('max_steps') > STEP_BUDGET) c1 = false;
    if (g('cold_audit_mismatch') || g('ripple_audit_mismatch') || g('shatter_audit_mismatch') || g('audit_mismatch_after') || g('ripple_track_violations')) c2 = false;
    if (!(g('still_sleeping_min') / g('observers') > 0.95)) c6 = false;
    if (g('restore_abs_err') || g('restore_bytes_differing') || g('leaked_slots') || g('parity_errors') || g('layer2_mismatch_after') || g('shatter_layer2_mismatch')) c7 = false;
    if (g('mutation_parity_detected') !== 128 || g('mutation_read_refused') !== 128 || g('mutation_seal_detected') !== g('mutation_seal_tested')
      || g('envelope_detected') !== g('envelope_tested') || g('seal_audit_ok') !== 1 || g('header_envelope_equal') !== 1
      || g('freelist_fragments') !== 1 || g('unfold_frames') !== g('unfold_expected') || g('replay_chain_match') !== g('replay_frames')
      || g('undo_step_status') === 0 || g('replay_unfold_frames') !== (REPLICAS - 1) * SHATTER_FRAMES) c7 = false;
    if (!g('nc_wake_mismatch') || !g('nc_fold_mismatch') || !g('nc_leak_slots') || !g('nc_parity_errors') || !g('nc_restore_differing')) c8 = false;
  }
  const s50 = slope(xs, p50), sn = slope(xs, naive);
  const r50 = ratio(p50), r95 = ratio(p95), r99 = ratio(p99);
  const many = runs.length >= 2;
  const c3 = !many || (r50 <= 1.6 && Math.abs(s50) <= 0.05), c4 = !many || (r95 <= 2.0 && r99 <= 3.0), c5 = !many || sn >= 0.8;
  return {
    C1_max_steps_within_budget: c1, C2_isolation_audit_exact: c2,
    C3_p50_flat: c3, p50_max_over_min: r50, p50_loglog_slope: s50, p50_limit_ratio: 1.6, p50_limit_abs_slope: 0.05,
    C4_tails_bounded: c4, p95_max_over_min: r95, p99_max_over_min: r99, p95_limit_ratio: 2.0, p99_limit_ratio: 3.0,
    C5_reference_cost_grows_with_entities: c5, reference_loglog_slope: sn, reference_limit_min_slope: 0.8,
    C6_still_sleep_ratio_above_0p95: c6, C7_rewind_and_integrity: c7, C8_negative_controls_leave_zero: c8,
  };
}

const args = parseArgs(process.argv);
const bytes = readFileSync(wasmPath);
const module = new WebAssembly.Module(bytes);
const doc = {
  schema: 'liquidlight.glass-shatter.backend.v0',
  backend: args.label,
  provenance_tag: 'measured',
  host: {
    model: os.cpus()[0]?.model ?? 'unknown', cpu: os.cpus()[0]?.model ?? 'unknown', logical_cpus: os.cpus().length,
    memory_bytes: os.totalmem(), os_version: os.release(), load_average_1m: os.loadavg()[0], load_average_5m: os.loadavg()[1],
    measured_utc: new Date().toISOString().replace(/\.\d+Z$/, 'Z'), compiler: `node ${process.version} (V8 ${process.versions.v8})`,
  },
  wasm: { module: 'wasm/liquidlight_bench.wasm', bytes: bytes.length, imports: WebAssembly.Module.imports(module).length,
          exports: WebAssembly.Module.exports(module).length },
  experiment: { seed: '0x' + args.seed.toString(16), batch_observers: 4096, still_frames: 3, ripple_frames: 8, shatter_frames: SHATTER_FRAMES,
                shatter_ticks_per_frame: 2, replay_frames: REPLICAS * SHATTER_FRAMES, ring_mebibytes: args.ringMb, cell_shift: 4,
                plate_bits: 10, step_budget: STEP_BUDGET },
  lattices: [],
};
let allOk = true;
for (const [w, h] of args.lattices) {
  if (!args.quiet) console.error(`[${args.label}] lattice ${w}x${h}`);
  const runs = [];
  for (let k = 0; k < args.ns.length; k++) {
    const flags = k === 0 || args.fullSweep ? 1 : 0;
    runs.push(await runOne(bytes, w, h, args.ns[k], args.seed, flags, args.ringMb, args.quiet));
  }
  const crit = criteria(runs);
  for (const [k, v] of Object.entries(crit)) if (k.startsWith('C') && v === false) allOk = false;
  if (!args.quiet) {
    console.error(`  criteria: C1=${+crit.C1_max_steps_within_budget} C2=${+crit.C2_isolation_audit_exact} C3=${+crit.C3_p50_flat} ` +
      `(p50 ratio ${crit.p50_max_over_min.toFixed(3)}, slope ${crit.p50_loglog_slope.toFixed(4)}) C4=${+crit.C4_tails_bounded} ` +
      `(p95 ${crit.p95_max_over_min.toFixed(3)}, p99 ${crit.p99_max_over_min.toFixed(3)}) C5=${+crit.C5_reference_cost_grows_with_entities} ` +
      `(slope ${crit.reference_loglog_slope.toFixed(3)}) C6=${+crit.C6_still_sleep_ratio_above_0p95} C7=${+crit.C7_rewind_and_integrity} ` +
      `C8=${+crit.C8_negative_controls_leave_zero}`);
  }
  doc.lattices.push({ width: w, height: h, observers: w * h, runs: runs.map(runJson), criteria: crit });
}
doc.load_average_1m_at_end = os.loadavg()[0];
doc.all_criteria_pass = allOk;
const text = JSON.stringify(doc, null, 1) + '\n';
if (args.out) writeFileSync(args.out, text); else process.stdout.write(text);
process.exit(allOk ? 0 : 1);
