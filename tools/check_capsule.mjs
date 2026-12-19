#!/usr/bin/env node
// check_capsule.mjs: checks a capsule triple against the contract rules of the plato growth pipeline.
//
// The rules are those of `contractErrors` in refs/computer/dwelling/crystalline-growth.mjs:185-233, restated here
// for the checks that need no other part of that repository, followed by the two run checks of the same file
// (:33-45): the kernel compiles alone, and kernel plus harness print one last line that ends in PASS and holds
// a digit. The growth pipeline itself (`--grow`) is not run: it needs engine/dist and the crystal state, which
// are absent from the checkout in refs/.
//
//   node tools/check_capsule.mjs plato/capsules/<id> [--cc cc] [--work build/capsule]
import { readFileSync, mkdirSync, writeFileSync } from 'node:fs';
import { execFileSync, spawnSync } from 'node:child_process';
import path from 'node:path';

const stemPath = process.argv[2];
if (!stemPath) { console.error('usage: check_capsule.mjs <path/to/capsule-id>'); process.exit(2); }
const opt = (name, dflt) => { const i = process.argv.indexOf(name); return i > 0 ? process.argv[i + 1] : dflt; };
const cc = opt('--cc', 'cc'), work = opt('--work', 'build/capsule');
const stem = path.basename(stemPath);
const c = JSON.parse(readFileSync(`${stemPath}.contract.json`, 'utf8'));
const k = readFileSync(`${stemPath}.kernel.c`, 'utf8'), h = readFileSync(`${stemPath}.harness.c`, 'utf8');
const errs = [];
const need = (cond, msg) => { if (!cond) errs.push(msg); };
const firstSentence = (s) => String(s).trim().split(/(?<=[.])\s/)[0];

need(typeof c.id === 'string' && /^[a-z0-9][a-z0-9-]{4,60}$/.test(c.id), 'id is lower-case kebab, 5 to 61 characters');
need(stem === c.id, `file stem ${stem} equals the id`);
need(typeof c.prefix === 'string' && /^[a-z][a-z0-9]{1,6}$/.test(c.prefix), 'prefix is 2 to 7 lower-case characters');
need(Number.isInteger(c.cycle) && c.cycle >= 81, 'cycle is an integer in the growth range');
need(Number.isInteger(c.stratum) && c.stratum >= 5, 'stratum is an integer >= 5');
need(typeof c.domain === 'string' && /^[a-z0-9-]{3,64}$/.test(c.domain), 'domain is kebab-case');
need(typeof c.title === 'string' && c.title.length >= 12 && c.title.length <= 120, 'title has 12 to 120 characters');
need(typeof c.lawLine === 'string' && c.lawLine.length >= 8 && c.lawLine.length <= 42 && /[.]$/.test(c.lawLine), 'lawLine is one sentence of at most 42 characters ending in a period');
need(typeof c.opticalLaw === 'string' && /[.]$/.test(c.opticalLaw.trim()), 'opticalLaw ends in a period');
need(firstSentence(c.opticalLaw).length >= 24 && firstSentence(c.opticalLaw).length <= 170, 'the first sentence of opticalLaw has 24 to 170 characters');
need(typeof c.ioSignature === 'string' && c.ioSignature.length >= 12, 'ioSignature states the entry points');
need(Array.isArray(c.invariants) && c.invariants.length >= 2 && c.invariants.length <= 6 && c.invariants.every((s) => typeof s === 'string' && s.length >= 8), 'two to six invariants');
need(c.selfcheck === `${c.prefix}_selfcheck` && c.port === `${c.prefix}_port`, 'selfcheck and port carry the prefix');
need(typeof c.portMeaning === 'string' && c.portMeaning.length >= 12, 'portMeaning says what the port derives and returns');
need(c.organ === null || typeof c.organ === 'object', 'organ is null or an object');
need(Array.isArray(c.dependsOn ?? []), 'dependsOn is a list');
need(Array.isArray(c.bridges ?? []) && (c.bridges ?? []).every((b) => typeof b.facet === 'string' && typeof b.sharedInvariant === 'string' && b.sharedInvariant.length >= 16 && typeof b.transferLaw === 'string'), 'bridges name a facet, a shared invariant and a transfer law');

need(k.length >= 400, 'kernel is present');
need(Buffer.byteLength(k) <= 12500, `kernel is at most 12.5 kB (it is ${Buffer.byteLength(k)} B)`);
need(!/\bint\s+main\s*\(/.test(k), 'kernel has no main');
need(!/\bM_PI\b|#\s*pragma|__attribute__|\b__asm__\b|\basm\s*\(/.test(k), 'kernel uses no M_PI, pragma, attribute or assembly');
need(!/\b(printf|fprintf|puts|fopen|fwrite|fread|malloc|calloc|realloc|free)\s*\(/.test(k), 'kernel does no I/O and no heap allocation');
need(new RegExp(`\\bint\\s+${c.prefix}_selfcheck\\s*\\(\\s*void\\s*\\)\\s*\\{`).test(k), `kernel defines int ${c.prefix}_selfcheck(void)`);
need(new RegExp(`\\bint\\s+${c.prefix}_port\\s*\\(\\s*const\\s+double\\s*\\*\\s*\\w+\\s*,\\s*int\\s+\\w+\\s*,\\s*double\\s*\\*\\s*\\w+\\s*,\\s*int\\s+\\w+\\s*\\)\\s*\\{`).test(k), `kernel defines int ${c.prefix}_port(const double *, int, double *, int)`);
// file-scope names: every function, typedef and macro this kernel defines carries the prefix
const names = [...k.matchAll(/^(?:static\s+)?(?:[A-Za-z_][\w\s\*]*?)\b([A-Za-z_]\w*)\s*\([^;{]*\)\s*\{/gm)].map((m) => m[1])
  .concat([...k.matchAll(/^#define\s+([A-Za-z_]\w*)/gm)].map((m) => m[1]))
  .concat([...k.matchAll(/^typedef\s+struct\s*\{[^}]*\}\s*([A-Za-z_]\w*)\s*;/gm)].map((m) => m[1]));
const stray = names.filter((name) => !name.toLowerCase().startsWith(`${c.prefix}_`));
need(stray.length === 0, `every file-scope name carries the prefix (stray: ${stray.slice(0, 6).join(', ')})`);
need(![...k.matchAll(/^#include\s*<([^>]+)>/gm)].some((m) => !/^(stdint|stddef|stdbool|math|string|limits|float)\.h$/.test(m[1])), 'kernel includes standard C11 headers only');

need(/\bint\s+main\s*\(\s*void\s*\)/.test(h), 'harness defines int main(void)');
need(/negative_control/.test(h), 'harness marks a negative_control');
need(h.includes(`${c.prefix}_selfcheck()`) && h.includes(`${c.prefix}_port(`), 'harness calls selfcheck and port');

// run checks
mkdirSync(work, { recursive: true });
const flags = ['-O2', '-std=c11', '-Wall', '-Wextra', '-Werror', '-ffp-contract=off'];
let line = '', seconds = 0;
try {
  execFileSync(cc, [...flags, '-c', `${stemPath}.kernel.c`, '-o', path.join(work, 'kernel.o')], { stdio: 'pipe' });
  execFileSync(cc, [...flags, `${stemPath}.kernel.c`, `${stemPath}.harness.c`, '-lm', '-o', path.join(work, 'capsule')], { stdio: 'pipe' });
  const t0 = process.hrtime.bigint();
  const run = spawnSync(path.join(work, 'capsule'), [], { encoding: 'utf8' });
  seconds = Number(process.hrtime.bigint() - t0) / 1e9;
  line = run.stdout.trim().split('\n').pop() ?? '';
  need(run.status === 0, `harness exits 0 (it exited ${run.status}: ${run.stderr.trim()})`);
  need(/PASS$/.test(line) && /\d/.test(line), 'the last stdout line ends in PASS and holds a digit');
  need(seconds < 1.0, `the harness runs in under 1 s (it took ${seconds.toFixed(3)} s)`);
} catch (err) {
  errs.push(`compile or run failed: ${String(err.stderr ?? err.message).trim().split('\n')[0]}`);
}
const report = { schema: 'liquidlight.capsule-check.v0', capsule: c.id, prefix: c.prefix, kernel_bytes: Buffer.byteLength(k), harness_bytes: Buffer.byteLength(h),
                 contract_errors: errs, measured_line: line, harness_seconds: Number(seconds.toFixed(3)), pass: errs.length === 0,
                 not_run: 'crystalline-growth.mjs --grow (needs engine/dist and the crystal state, absent from refs/)' };
writeFileSync(path.join(work, 'capsule-check.json'), JSON.stringify(report, null, 1) + '\n');
console.log(errs.length ? `CAPSULE ${c.id}: ${errs.length} contract errors\n  ${errs.join('\n  ')}` : `CAPSULE ${c.id}: 0 contract errors | ${line}`);
process.exit(errs.length ? 1 : 0);
