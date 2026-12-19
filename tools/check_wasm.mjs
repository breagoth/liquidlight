// check_wasm.mjs: every module named on the command line must validate and declare zero imports.
import { readFileSync } from 'node:fs';

let failed = 0;
for (const path of process.argv.slice(2)) {
  const bytes = readFileSync(path);
  const valid = WebAssembly.validate(bytes);
  const module = valid ? new WebAssembly.Module(bytes) : null;
  const imports = module ? WebAssembly.Module.imports(module).length : -1;
  const exports = module ? WebAssembly.Module.exports(module).length : -1;
  const ok = valid && imports === 0;
  if (!ok) failed += 1;
  console.log(`${path}: bytes=${bytes.length} valid=${valid} imports=${imports} exports=${exports} ${ok ? 'PASS' : 'FAIL'}`);
}
process.exit(failed ? 1 : 0);
