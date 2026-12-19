<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/mark-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="assets/mark.svg">
  <img alt="liquidlight" src="assets/mark.svg" width="96">
</picture>

# liquidlight

liquidlight is a display-observer optical transport primitive built on softspace and softerspace
(`draft-lmtlssss-softspace-04`). A display is a fixed lattice of W x H sensors read at a hardware cadence.
liquidlight gives each device pixel one persistent 16-byte observer and answers one question per pixel per
refresh, namely what radiance arrives at this sensor now.

It has three layers.

- Layer 1, the world cavity. Matter advances with a reversible integer step and deposits into exact additive
  accumulators. Matter at rest emits zero traffic.
- Layer 2, the associative observation field. Fixed-size 32-byte cell operators on an observer-aligned lattice
  hold the optical effect of any amount of matter. Its size depends on the display, not on the entity count.
- Layer 3, the display observer lattice. One observer per device pixel. An observer that reads only unchanged
  records sleeps and costs zero reads and zero writes. A query reads at most 12 records.

Every change is a sparse N2 XOR tuple, the whole surface rewinds to an anchor bit for bit, and a 224-byte
incremental seal binds the state after every frame. The reference core performs zero floating-point operations.

## Status

Revision 00, built and measured on one Apple M6 (`Mac18,5`). The numbers, including the targets that were not met,
are in `receipts/`.

<!-- README:STATUS:BEGIN -->
| Item | Result |
|---|---|
| Core verification | 105 checks, 0 failed; -O0 and -O3 transcripts byte-identical: yes |
| Parity of the experiment | -O3 against -O0, wasm32 and Metal 4: 3,288 result slots compared, 0 differ |
| Exact criteria (steps, isolation audit, sleep ratio, rewind and integrity, negative controls) | true on every backend and lattice |
| Stage 2 p50 per active observer, cpu-c11-O3 at 1170x2532 | 52.2 / 56.6 / 61.8 / 64.0 / 64.2 ns for 10^2 / 10^3 / 10^4 / 10^5 / 10^6 entities; ratio 1.229, slope +0.0232 |
| Stage 2 p50 per active observer, cpu-c11-O3 at 3840x2160 | 50.5 / 55.4 / 60.5 / 64.2 / 65.9 ns for 10^2 / 10^3 / 10^4 / 10^5 / 10^6 entities; ratio 1.304, slope +0.0295 |
| Stage 2 p50 per active observer, wasm32-simd128 at 1170x2532 | 63.1 / 69.2 / 75.9 / 80.4 / 80.5 ns for 10^2 / 10^3 / 10^4 / 10^5 / 10^6 entities; ratio 1.275, slope +0.0277 |
| Stage 2 p50 per active observer, wasm32-simd128 at 3840x2160 | 60.0 / 67.0 / 74.2 / 80.0 / 82.3 ns for 10^2 / 10^3 / 10^4 / 10^5 / 10^6 entities; ratio 1.370, slope +0.0350 |
| Stage 2 p50 per active observer, metal4-gpu-query+c11-commit at 1170x2532 | 66.2 / 66.9 / 67.6 / 72.3 / 72.5 ns for 10^2 / 10^3 / 10^4 / 10^5 / 10^6 entities; ratio 1.096, slope +0.0113 |
| Stage 2 p50 per active observer, metal4-gpu-query+c11-commit at 3840x2160 | 62.7 / 65.7 / 67.9 / 69.3 / 70.1 ns for 10^2 / 10^3 / 10^4 / 10^5 / 10^6 entities; ratio 1.117, slope +0.0120 |
| Charter target not met | 224-byte seal commit in 333 ns (charter figure). Measured: 6742.2 ns to 8214.7 ns per commit on -O3, wasm32 and Metal runs |
| Driver verification (recording host under node) | driver verification: 132 checks, 0 failed; adapters executed here against the real core; no target repository was changed, built or deployed |
| Exploration | 357 candidates, 53 survivors, 304 rejected; planted false claims rejected 4 of 4; planted true claims survived 3 of 3; -O0 and -O3 outputs byte-identical: true; survivors are empirical, not proofs |

Phase 1 status as recorded: exact criteria C1, C2, C6, C7, C8 true on every backend and lattice; parity equal on every slot; timing criteria false on 0 of 8 backend-lattice cells; 1 charter target(s) not met.
<!-- README:STATUS:END -->

## Layout

| Path | Content |
|---|---|
| `spec/draft-lmtlssss-liquidlight-00.md`, `.xml` | the specification as an Internet-Draft (markdown source and RFCXML v3) |
| `spec/ROLLOUT-MATRIX.md` | integration plan for water, beach, brot, fluid, denserender, jolt and the two sites |
| `spec/PLATO-SELF-EXPLORATION-LIQUIDLIGHT.md` | the law-exploration run and its survivors |
| `native/liquidlight_core.c`, `.h` | the reference core, strict ISO C11, zero dependencies |
| `native/liquidlight_query.h` | the query, one text shared by C11 and the Metal Shading Language |
| `native/liquidlight_metal.mm` | Metal 4 host: GPU query, C11 commit, cross audit |
| `native/liquidlight_experiment.c` | the Glass-Shatter experiment as a host-driven step machine |
| `wasm/liquidlight_core.wasm` | the core for wasm32, zero imports |
| `driver/liquidlight-driver.mjs` | the display driver, one ESM module, zero dependencies |
| `driver/adapters/` | adapter modules for the reference ecosystem |
| `tests/` | core verification, benchmark hosts, driver verification, accuracy study, exploration runner |
| `plato/capsules/` | one worked capsule for `aquariuslab/computer` |
| `receipts/` | measured evidence as JSON, with the backend documents of the certified run |
| `tools/` | table generation, parity comparison, receipt and document generation |

## Build and verify

The build needs a C11 compiler, `clang` with the wasm32 target (`/opt/homebrew/opt/llvm/bin/clang`), node and
python3, and for the Metal host macOS with Metal 4.

```sh
make            # native builds at -O3 and -O0, both wasm modules, the Metal host
make test       # core checks at -O0 and -O3 (identical transcripts), hash vectors against independent
                # oracles, wasm import check, driver verification
make parity     # the experiment on -O0, -O3, wasm32 and Metal; every result slot must be equal
make plato-run  # the exploration runner at -O0 and -O3, the capsule check, and its receipt
make accuracy   # consolidation error against the per-entity reference
tools/run_certified.sh   # the full benchmark on 1170x2532 and 3840x2160 (about 26 minutes)
```

Every intermediate file stays under `build/`.

## Using the driver

```js
import { createLiquidLight } from './driver/liquidlight-driver.mjs';
import { createGlassWorld } from './driver/adapters/glass.mjs';

const driver = await createLiquidLight({
  canvas: document.querySelector('canvas'),
  wasm: new URL('./wasm/liquidlight_core.wasm', import.meta.url),
  world: createGlassWorld({ entities: 10000 }),
});
```

The page needs `<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">` and the
canvas style exported as `LIQUIDLIGHT_SURFACE_CSS`. The driver writes display memory only inside the frame
callback, at most once per display opportunity, and requests no frame while the surface is at rest.

## Limits of revision 00

- The camera is orthographic and fixed during a run.
- Depth has 8 slabs. A cell that holds several entities stores their mean optical effect, so a pixel inside it
  reads a value prefiltered at the cell pitch (16 device pixels by default).
- The world step, the fold, and wake resolution run on one core inside the frame and scale with the number of
  moving entities.
- The driver was verified in a recording host under node. No browser and no physical display took part in the
  verification in this workspace.
- The reference scene is a test scene. Its frames in `receipts/frames/` show the cell-pitch blocks of dense matter
  and speckle in the focused caustic of the intact glass.
