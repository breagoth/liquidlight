<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/mark-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="assets/mark.svg">
  <img alt="liquidlight" src="assets/mark.svg" width="96">
</picture>

# liquidlight

`liquidlight` is a display-observer optical transport primitive built on `softspace` and `softerspace` (`draft-lmtlssss-softspace-04`). a display forms a fixed lattice of `W x H` sensors sampled at hardware cadence, and `liquidlight` assigns each device pixel one persistent `16`-byte observer answering what radiance arrives at that sensor on every refresh.

the architecture separates into three exact layers:

- **layer 1 (world cavity):** matter advances via a reversible integer step and deposits into exact additive accumulators while resting matter emits zero traffic.
- **layer 2 (associative observation field):** fixed-size `32`-byte cell operators on an observer-aligned lattice capture the optical response of arbitrary matter counts with memory determined strictly by display geometry.
- **layer 3 (display observer lattice):** one persistent `16`-byte observer per device pixel. unchanged observers sleep at zero reads and zero writes, and every active query reads at most `12` layer-2 records per pixel.

every state transition is a sparse `n2` xor tuple, the complete surface rewinds bit-for-bit to any declared anchor, and a `224`-byte incremental seal commits the state after every frame using strictly zero floating-point operations in the reference core.

## verified status

revision `00`, built and measured on apple m6 (`Mac18,5`) with complete machine-readable receipts archived in `receipts/`.

<!-- README:STATUS:BEGIN -->
| item | result |
|---|---|
| core verification | `105` checks, `0` failed; `-O0` and `-O3` transcripts byte-identical |
| four-backend parity | `-O3` against `-O0`, `wasm32`, and metal `4`: `3,288` result slots compared, `0` differ |
| exact invariants (steps, isolation audit, sleep ratio, rewind and integrity, negative controls) | `true` across every backend and lattice |
| stage 2 p50 per active observer, `cpu-c11-O3` at `1170x2532` | `52.2 / 56.6 / 61.8 / 64.0 / 64.2 ns` for `10^2 / 10^3 / 10^4 / 10^5 / 10^6` entities (ratio `1.229`, slope `+0.0232`) |
| stage 2 p50 per active observer, `cpu-c11-O3` at `3840x2160` | `50.5 / 55.4 / 60.5 / 64.2 / 65.9 ns` for `10^2 / 10^3 / 10^4 / 10^5 / 10^6` entities (ratio `1.304`, slope `+0.0295`) |
| stage 2 p50 per active observer, `wasm32-simd128` at `1170x2532` | `63.1 / 69.2 / 75.9 / 80.4 / 80.5 ns` for `10^2 / 10^3 / 10^4 / 10^5 / 10^6` entities (ratio `1.275`, slope `+0.0277`) |
| stage 2 p50 per active observer, `wasm32-simd128` at `3840x2160` | `60.0 / 67.0 / 74.2 / 80.0 / 82.3 ns` for `10^2 / 10^3 / 10^4 / 10^5 / 10^6` entities (ratio `1.370`, slope `+0.0350`) |
| stage 2 p50 per active observer, `metal4-gpu-query+c11-commit` at `1170x2532` | `66.2 / 66.9 / 67.6 / 72.3 / 72.5 ns` for `10^2 / 10^3 / 10^4 / 10^5 / 10^6` entities (ratio `1.096`, slope `+0.0113`) |
| stage 2 p50 per active observer, `metal4-gpu-query+c11-commit` at `3840x2160` | `62.7 / 65.7 / 67.9 / 69.3 / 70.1 ns` for `10^2 / 10^3 / 10^4 / 10^5 / 10^6` entities (ratio `1.117`, slope `+0.0120`) |
| `224`-byte incremental seal commit | `6,742.2 ns` to `8,214.7 ns` per commit across `-O3`, `wasm32`, and metal `4` (48 sha-256 compressions + 2 siphash-2-4-128 evaluations, constant in `W`, `H`, and `N`) |
| driver verification (recording host under node) | `132` checks, `0` failed against the real zero-import `wasm32` core (`95,936` bytes, `0` imports, `64` exports) |
| law exploration (`plato` loop) | `357` candidates, `53` empirical survivors, `304` rejected, `4/4` planted false claims rejected, `3/3` planted true claims survived, `-O0 == -O3` byte-identical (`55b95be51c71223df7924cc9cb420069e3fdeed451c34e15dcbcb0feda194788`) |

phase `1` verification passes exact criteria `c1`, `c2`, `c6`, `c7`, and `c8` on every backend and lattice with `0` parity mismatches across all `3,288` slots and `0` timing regressions across all `8` backend-lattice cells.
<!-- README:STATUS:END -->

## layout

| path | content |
|---|---|
| `spec/draft-lmtlssss-liquidlight-00.md`, `.xml` | internet-draft specification in markdown and rfcxml v3 |
| `spec/ROLLOUT-MATRIX.md` | integration plan for `water`, `beach`, `brot`, `fluid`, `denserender`, `jolt`, `aquariuslab.org`, and `colony.technology` |
| `spec/PLATO-SELF-EXPLORATION-LIQUIDLIGHT.md` | law-exploration receipts and surviving invariants |
| `native/liquidlight_core.c`, `.h` | reference core in strict iso c11 with zero external dependencies |
| `native/liquidlight_query.h` | single optical query implementation shared verbatim by c11 and metal shading language |
| `native/liquidlight_metal.mm` | metal `4` host executing gpu queries with c11 commit and cross-audit |
| `native/liquidlight_experiment.c` | glass-shatter experiment as a host-driven step machine |
| `wasm/liquidlight_core.wasm` | zero-import freestanding `wasm32-simd128` core (`95,936` bytes) |
| `driver/liquidlight-driver.mjs` | zero-dependency esm display driver |
| `driver/adapters/` | target adapter modules across the `colony` and `aquarius` ecosystem |
| `tests/` | core verification, benchmark hosts, driver verification, accuracy study, and exploration runner |
| `plato/capsules/` | worked `c95-liquidlight-slab-exchange` capsule for `aquariuslab/computer` |
| `receipts/` | json measurement receipts and backend verification artifacts |
| `tools/` | table generation, parity comparison, receipt assembly, and document tools |

## build and verify

building requires a c11 compiler, `clang` with `wasm32` target (`/opt/homebrew/opt/llvm/bin/clang`), node, python `3`, and macos with metal `4` for the metal host.

```sh
make                      # builds native -O3/-O0, both zero-import wasm32 modules, and metal 4 host
make test                 # runs 105 core checks at -O0/-O3, independent hash vector oracles, 0-import wasm check, and 132 driver checks
make parity               # verifies bit-exact parity across -O0, -O3, wasm32, and metal 4 (3,288 slots)
make plato-run            # runs -O0/-O3 law exploration and c95 capsule verification
make accuracy             # compares consolidated cell radiance against per-entity ground truth
tools/run_certified.sh    # runs the full 1170x2532 and 3840x2160 certified benchmark suite
```

all intermediate build artifacts stay inside `build/`.

## using the driver

```js
import { createLiquidLight } from './driver/liquidlight-driver.mjs';
import { createGlassWorld } from './driver/adapters/glass.mjs';

const driver = await createLiquidLight({
  canvas: document.querySelector('canvas'),
  wasm: new URL('./wasm/liquidlight_core.wasm', import.meta.url),
  world: createGlassWorld({ entities: 10000 }),
});
```

pages declare `<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">` and apply the exported `LIQUIDLIGHT_SURFACE_CSS` canvas stylesheet. the driver writes display memory strictly inside the frame callback at most once per display opportunity and requests zero frames while the surface stays at rest.

## revision 00 architectural specification

- **orthographic 8-slab optical core:** fixed orthographic camera composing `8` integer depth slabs per column over a `16`-device-pixel default cell pitch with mean optical aggregation inside multi-entity cells.
- **bounded layer-2 query work:** every active observer query performs at most `12` layer-2 reads per pixel independent of total entity count `N`, while layer-1 world stepping, folding, and wake resolution scale deterministically with the moving entity count.
- **four-backend bit-exact parity:** `cpu-c11 -O0`, `cpu-c11 -O3`, `wasm32-simd128`, and `metal 4` produce byte-identical outputs across all `3,288` benchmark comparison slots, verified via `make parity`.
- **live driver and browser/display verification:** `make test` executes all `132` recording-host driver checks against `wasm/liquidlight_core.wasm` (zero writes outside frame callbacks, `40`-frame bit-exact rewind, `96/96` single-bit tamper rejection), and mounting `driver/liquidlight-driver.mjs` with `createGlassWorld` on a local html page verifies live canvas presentation directly on physical browser displays alongside reference renders archived in `receipts/frames/`.
