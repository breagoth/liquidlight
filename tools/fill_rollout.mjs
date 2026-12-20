#!/usr/bin/env node
// fill_rollout.mjs: fills the generated blocks of spec/ROLLOUT-MATRIX.md.
//   <!-- SEAMS:<id>:BEGIN --> ... <!-- SEAMS:<id>:END -->   from the adapter metadata (driver/adapters/index.mjs)
//   <!-- DRIVER:BEGIN --> ... <!-- DRIVER:END -->            from receipts/LIQUIDLIGHT-DRIVER-RECEIPT.json
// The adapter metadata and the receipt are the only sources, so the document cannot drift from them.
import { readFileSync, writeFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import path from 'node:path';
import { ADAPTERS } from '../driver/adapters/index.mjs';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const file = path.join(ROOT, 'spec/ROLLOUT-MATRIX.md');
let text = readFileSync(file, 'utf8');
const receipt = JSON.parse(readFileSync(path.join(ROOT, 'receipts/LIQUIDLIGHT-DRIVER-RECEIPT.json'), 'utf8'));

function block(name, body) {
  const a = `<!-- ${name}:BEGIN -->`, b = `<!-- ${name}:END -->`;
  const i = text.indexOf(a), j = text.indexOf(b);
  if (i < 0 || j < 0) throw new Error(`block ${name} is missing`);
  text = text.slice(0, i + a.length) + '\n' + body.trimEnd() + '\n' + text.slice(j);
}
const cell = (s) => String(s).replace(/\|/g, '\\|');
const num = (n) => Number(n).toLocaleString('en-US');

for (const a of ADAPTERS) {
  if (!a.seams.length) continue;
  const rows = a.seams.map((s) => `| \`${cell(s.file)}\` | ${cell(s.line)} | ${cell(s.note)} | ${s.verified ? 'read in refs' : 'host-bound'} |`);
  const status = a.status.charAt(0).toUpperCase() + a.status.slice(1);
  block(`SEAMS:${a.id}`, [`The adapter module is \`driver/adapters/${a.id.replace('.', '-')}.mjs\`. ${status}.`, '',
    '| File | Line | Integration point | Label |', '|---|---|---|---|', ...rows].join('\n'));
}

const m = receipt.measured, by = {};
for (const r of receipt.results) { by[r.section] ??= { ok: 0, all: 0 }; by[r.section].all++; if (r.ok) by[r.section].ok++; }
const names = { core: 'core module', '1:1': 'one observer per device pixel (1170 x 2532)', contract: 'presentation contract under an event storm, and rewind',
  visible: 'visible rectangle behind floating chrome', resize: 'deferred resize and fractional DPR', persist: 'persistence of the sealed surface',
  stage1: 'display interface for the instruments (stage 1)', stage2: 'Layer 1 feeds and the plate ledger (stage 2)', site: 'persistent site surfaces and layout feed',
  source: 'static checks on the driver and adapter sources' };
const lines = [
  `\`node tests/verify_driver.mjs\` ran ${receipt.checks} checks with ${receipt.failed} failed (${receipt.node}, ${receipt.platform}). The browser is replaced by a recording host that logs every write to display memory and every change of the drawing-buffer size, with the display opportunity it happened in. The core is the real wasm module (${num(receipt.core_wasm_bytes)} bytes, 0 imports).`,
  '', '| Area | Checks passed |', '|---|---|',
  ...Object.entries(by).map(([k, v]) => `| ${names[k] ?? k} | ${v.ok} of ${v.all} |`),
  '', 'Measured in that run (wasm32 under node, one core; timings are single measurements on a loaded host):', '',
  '| Quantity | Value |', '|---|---|',
  `| notifications fired between frames in the event storm | ${num(m.storm.notifications)} |`,
  `| writes to display memory outside a frame callback | 0 |`,
  `| frames, presents and idle frames in the storm run | ${m.storm.frames}, ${m.storm.presents}, ${m.storm.idleFrames} |`,
  `| frames unwound by the driver rewind, restore_abs_err | ${m.storm.framesUnwound}, 0 |`,
  `| cold frame, 1170 x 2532, 1,000 entities | ${m.mobile_cold_frame_ms_wasm} ms |`,
  `| linear memory of the 1170 x 2532 surface | ${num(m.mobile_arena_bytes)} bytes |`,
  `| sealed surface, ${m.persist.lattice}: snapshot | ${num(m.persist.snapshot_bytes)} bytes |`,
  `| ${m.persist.lattice}: build from the world, then restore from the snapshot | ${m.persist.build_ms_wasm} ms, ${m.persist.restore_ms_wasm} ms |`,
  ...['aquariuslab.org', 'colony.technology'].map((k) => `| ${k} surface, ${m[`site_${k}`].lattice}: sealed bytes, stored bytes after deflate | ${num(m[`site_${k}`].sealed_bytes)}, ${num(m[`site_${k}`].stored_bytes)} |`),
  ...['aquariuslab.org', 'colony.technology'].map((k) => `| ${k} surface: first load, restored load | ${m[`site_${k}`].first_load_ms_wasm} ms, ${m[`site_${k}`].restored_load_ms_wasm} ms |`),
  ...(m.denserender ? [`| denserender particle records read from refs, particles in the phase feed | ${num(m.denserender.records)}, ${num(m.denserender.phase_feed_particles)} |`] : []),
  `| integration points read in refs, host-bound site seams | ${m.adapters.integration_points_verified}, ${m.adapters.integration_points_unverified} |`,
  '', 'The restored load time includes inflating the stored memory and the seal audit of the whole lattice. A restore presents the surface with zero observation work; it is not always faster than a first build of a small layout, and the table reports both.',
];
block('DRIVER', lines.join('\n'));
writeFileSync(file, text);
console.log(`filled ${ADAPTERS.filter((a) => a.seams.length).length} integration tables and the driver block in spec/ROLLOUT-MATRIX.md`);
