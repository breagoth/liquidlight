# liquidlight rollout matrix

This document is the integration plan for the liquidlight driver across the reference ecosystem. It names, for each
target, the narrowest integration point that target already has, the adapter module that connects to it, the tests
of the target that must stay green, and what was verified in this workspace.

Every adapter in `driver/adapters/` ran here against the real core
(`wasm/liquidlight_core.wasm`, 0 imports). No target repository was changed, rebuilt, or deployed. The copies in
`refs/` are read-only. The step that applies an adapter to a target belongs to that target's own session, and that
target's own verification chain decides acceptance.

## 1. How to read the matrix

Each integration point carries one of two labels.

- read in refs: the file and line were read in `refs/` during this work, and the adapter is shaped to that call
  site. The line numbers refer to the copies in `refs/` on 2026-12-18.
- unverified: the source is absent from `refs/`. The adapter follows the consumer side of the interface, and the
  point must be checked in the target repository before the adapter is applied.

Rollout has two stages for a target that owns a renderer.

- Stage 1, display clock. The target keeps its renderer. It takes its display opportunities, its device-pixel
  size, and its visible rectangle from liquidlight. This stage changes no pixel the target draws.
- Stage 2, Layer 1 feed. The target feeds its world state into Layer 1 as sparse deposits, or publishes its own
  per-pixel result to the observer lattice, and the liquidlight driver presents.

Stage 1 is independent of stage 2. A target can stop after stage 1.

## 2. The display contract every target shares

The four interactive instruments already route every frame through one host object,
`window.__aquariusStage.display`, with three functions: `request(canvas, fn)`, `cancel(handle)`, `read(canvas)`.
The driver supplies that object in two forms: `LiquidLightDisplayClock` (no lattice) and the `display` facade of a
`LiquidLightDriver` (one surface plus the same clock).

| Rule of the presentation contract (draft section 9) | What the instruments rely on today | What the driver gives |
|---|---|---|
| 1. one address per device pixel | `view.width`, `view.height` must equal the real drawing buffer, or the native plate falls back to the CPU path | `read()` reports CSS size times DPR, corrected by the device-pixel content box |
| 2. at most one present per display opportunity | one frame loop per instrument, requested through `display.request` | one callback per subscriber per opportunity; all subscribers share one host request |
| 2. zero writes outside the callback | timers and worker replies only request a frame (three cutaway paths are exceptions, section 5) | the driver has one write call site, inside its frame callback |
| 3. one protocol run per frame | each instrument observes, then presents | subscriber callbacks run inside the frame, before the surface write |
| 4. demand-driven cadence | water and beach treat a nonzero handle as "a frame is pending" | handles are nonzero; no subscriber means no request |
| 4. a new serial per opportunity | brot returns without a new request when `view.serial` repeats | `serial` increases by one at every opportunity |
| 5. full camera plane, visible addresses | the plates scissor to `x, y, visibleWidth, visibleHeight` | the same four fields; the area behind floating chrome counts as visible |
| 6. deferred resize | fluid defers; water, beach and brot assign `canvas.width` in the notification | the driver applies a new size at the next opportunity |

Regression risk, unverified. The call sites read in `refs/` use `request`, `cancel` and `read` only. The website
group reports that the display object of the live site (at a later commit than `refs/`) also has
`project(canvas, view)`, returning x, y, width and height in top-left physical coordinates, and `rect(canvas)`,
which preserves full-plane touch. `LiquidLightDisplayClock` and the driver facade do not supply these two
functions. An instrument build that calls them needs them added first; check the stage interface of the current
site before stage 1.

A display-only stage is insufficient for the instruments. With a stage present, each entry module calls
`register()` instead of booting, and then `stage.acquire()` for its program. `createStage()` in
`driver/adapters/shared.mjs` supplies `display`, `acquire()`, `register()`, `mount()`, `material`, `worker`,
`machine`, and `memory`.

### Stage 2 feeds and rewind

A target that owns its world also owns the history of that world. The stage 2 feeds therefore use the exchange
entry of the core (`ll_exchange_cell`, `exchangeCell` in the driver): the core keeps no event for an exchange, so
a feed can make any number of them per frame, and the core's boundary event log (4,096 events between anchors)
stays free for the driver's own events.

Rewind contract. Before the driver asks the core to unfold, the feed applies the opposite exchange for every
exchange it made after the anchor. `CellFeed` does this itself when it is created with `{ journal: true }`: the
world calls `feed.mark()` when it anchors and `feed.rewind()` in its `beforeRewind` hook. The core then restores
Layers 2 and 3 by XOR history. An exchange that the feed did not return is reported by `ll_verify_layer2`.

This entry and its contract follow review notes from an independent website-side consumer of the core, who tested
it against a water fixture of 8,192 parcels on their side. Their results are theirs and were not re-run here.

### Coordination with the Release 86 visible-pixel driver

`refs/aperture-1x1-36e81074.patch` is the live reference for the permanent pixel address. The driver keeps each of
its invariants.

| Invariant in the patch | Line in the patch | Driver behavior | Check in `tests/verify_driver.mjs` |
|---|---|---|---|
| the canvas is observed with `device-pixel-content-box`, with a fallback | 322 | the same observer option and the same fallback | "ResizeObserver asks for the device-pixel content box" |
| the first draw runs inside a scheduled frame (`init(); schedule();`) | 331 | `start()` writes no pixel; the first write happens in the first callback | "start() writes no pixel and leaves the drawing buffer alone" |
| one address per device pixel | 238 (canvas `aq-hero-canvas`) | lattice size equals drawing-buffer size | "drawing buffer is 1170 x 2532 device pixels" |

The driver does not replace that aperture. Stage 1 gives both of them the same clock, so their writes fall in the
same display opportunity.

## 3. Verification executed in this workspace

<!-- DRIVER:BEGIN -->
`node tests/verify_driver.mjs` ran 132 checks with 0 failed (v26.15.0, darwin-arm64). The browser is replaced by a recording host that logs every write to display memory and every change of the drawing-buffer size, with the display opportunity it happened in. The core is the real wasm module (95,936 bytes, 0 imports).

| Area | Checks passed |
|---|---|
| core module | 3 of 3 |
| one observer per device pixel (1170 x 2532) | 16 of 16 |
| presentation contract under an event storm, and rewind | 13 of 13 |
| visible rectangle behind floating chrome | 11 of 11 |
| deferred resize and fractional DPR | 5 of 5 |
| persistence of the sealed surface | 8 of 8 |
| display interface for the instruments (stage 1) | 16 of 16 |
| Layer 1 feeds and the plate ledger (stage 2) | 33 of 33 |
| persistent site surfaces and layout feed | 21 of 21 |
| static checks on the driver and adapter sources | 6 of 6 |

Measured in that run (wasm32 under node, one core; timings are single measurements on a loaded host):

| Quantity | Value |
|---|---|
| notifications fired between frames in the event storm | 468 |
| writes to display memory outside a frame callback | 0 |
| frames, presents and idle frames in the storm run | 43, 34, 9 |
| frames unwound by the driver rewind, restore_abs_err | 40, 0 |
| cold frame, 1170 x 2532, 1,000 entities | 277.8 ms |
| linear memory of the 1170 x 2532 surface | 219,217,920 bytes |
| sealed surface, 780x1688: snapshot | 133,890,048 bytes |
| 780x1688: build from the world, then restore from the snapshot | 169.8 ms, 53.7 ms |
| aquariuslab.org surface, 780x1688: sealed bytes, stored bytes after deflate | 126,287,872, 2,423,820 |
| colony.technology surface, 780x1688: sealed bytes, stored bytes after deflate | 126,287,872, 2,423,820 |
| aquariuslab.org surface: first load, restored load | 200.7 ms, 153 ms |
| colony.technology surface: first load, restored load | 230.7 ms, 159.7 ms |
| denserender particle records read from refs, particles in the phase feed | 133,941, 16,743 |
| integration points read in refs, labelled unverified | 42, 5 |

The restored load time includes inflating the stored memory and the seal audit of the whole lattice. A restore presents the surface with zero observation work; it is not always faster than a first build of a small layout, and the table reports both.
<!-- DRIVER:END -->

## 4. Targets

### 4.0 Reference world and reference page

`driver/adapters/glass.mjs` is the world of the Glass-Shatter experiment as a driver world: a still glass, one
press that releases the fracture, and an anchor at rest that a rewind returns to. It is the only adapter with no
integration point, because its world is the core's own.

`driver/demo/index.html` mounts it on one edge-to-edge canvas. It was not opened in a browser in this workspace;
`tests/verify_driver.mjs` checks its structure and that its three module paths resolve.

Interface checks applied to that page (create-user-interfaces).

| Element | User intent | Why it stays |
|---|---|---|
| `canvas#surface` | see the glass at rest; press anywhere to release the fracture | it is the surface under test |
| `button#rewind` | return to the intact glass | a rewind has no gesture on the surface; the control exists only while the glass is broken |

- UIF0: two elements, each mapped to an intent above. A title, a caption, a counter and a settings control were
  considered and left out, because none of them serves either intent.
- UIF1 and UIF4: the one explicit control is separate from the surface and nothing interleaves with it. The
  surface is both display and touch target on purpose: the user presses the glass itself.
- UIF2: the page shows no text, so no statement repeats.
- UIF3: one control, one style, placed at the bottom centre clear of the safe-area inset.
- UIF5: the surface carries no button styling and no hover effect.
- UIF6: one action, shown only when it can act.

### 4.1 colonytech/water

<!-- SEAMS:water:BEGIN -->
The adapter module is `driver/adapters/water.mjs`. Stage 1 and stage 2 executed here against a consumer shaped like the listed call sites; water itself was not rebuilt or run.

| File | Line | Integration point | Label |
|---|---|---|---|
| `src/main.ts` | 21-38 | declared interface of window.__aquariusStage: display, material, worker, machine, memory, acquire(), register() | read in refs |
| `src/main.ts` | 88 | with a stage present the entry registers "water" and the stage mounts it | read in refs |
| `src/engine/WaterComputerApp.ts` | 279,281 | display.read(canvas) for the first size and the resize path | read in refs |
| `src/engine/WaterComputerApp.ts` | 367 | display.request(canvas, frameLoop): the only frame request | read in refs |
| `src/engine/WaterComputerApp.ts` | 532 | display.read(canvas) inside sizeFor() | read in refs |
| `src/engine/computerCore.ts` | 126-131 | stage.acquire() supplies the program module | read in refs |
| `src/engine/fluidKernel.ts` | 518-520,525 | parcel columns px, py, pz (Float32Array) and the per-parcel n3a byte | read in refs |
| `src/engine/computerCore.ts` | 205 | cutaway putImageData runs from a worker reply; move it into the frame (brot already does) | read in refs |
<!-- SEAMS:water:END -->

Stage 1. Install the stage before the entry module runs: `installWaterStage(window, display, { program })`. Water
then registers `water` (`src/main.ts:88`) and takes every frame from `display.request`
(`src/engine/WaterComputerApp.ts:367`).

Stage 2. `createWaterFeed(core, { project })` reads the parcel columns `px`, `py`, `pz` and the per-parcel `n3a`
byte (`src/engine/fluidKernel.ts:518-520,525`). A parcel whose `n3a` byte is 0 keeps its deposit and costs zero
calls. `project` is water's own camera.

The checks that must stay green are `tests/aperture.mjs`; the `tests/verify_real_water.mjs` checks `live:arrival`,
`live:native-device-pixel-plate` and `live:full-bleed-with-lens`; `tests/fork-image.mjs` (a second present with
nothing changed submits nothing); and the pre-commit rule `MAX_FLUID_CATCHUP <= 1` in
`src/engine/WaterComputerApp.ts`.

### 4.2 colonytech/beach

<!-- SEAMS:beach:BEGIN -->
The adapter module is `driver/adapters/beach.mjs`. Stage 1 and stage 2 executed here against a consumer and a record shaped like the listed call sites; beach itself was not rebuilt or run.

| File | Line | Integration point | Label |
|---|---|---|---|
| `src/main.ts` | 92 | with a stage present the entry registers "beach" | read in refs |
| `src/engine/BeachComputerApp.ts` | 243,245 | display.read(canvas) for the first size and the resize path | read in refs |
| `src/engine/BeachComputerApp.ts` | 319 | display.request(canvas, frameLoop): the only frame request | read in refs |
| `src/engine/BeachComputerApp.ts` | 465 | display.read(canvas) inside sizeFor() | read in refs |
| `src/engine/beachPool.ts` | 15 | shore record: 512 * 256 * 8 * 4 bytes | read in refs |
| `src/engine/beachPool.ts` | 1049-1053 | water depth of column (i, j) is the float at word (j * 512 + i) * 4 + 1; pitch 0.1 world units from (latX0, latZ0) | read in refs |
| `src/engine/computerCore.ts` | 180 | cutaway putImageData runs from a worker reply; move it into the frame | read in refs |
<!-- SEAMS:beach:END -->

Stage 1. `installBeachStage(window, display, { program })`.

Stage 2. `createBeachFeed(core, { project, latX0, latZ0 })` reads the published shore record, a 512 x 256 lattice
of water columns. The depth of column (i, j) is the float at word `(j * 512 + i) * 4 + 1`
(`src/engine/beachPool.ts:1049-1053`). The feed quantizes depth into 16 classes; a column whose class did not
change emits zero deposits.

The checks that must stay green are `tests/entry.mjs`; `tests/verify_beach.mjs` (plate at least 2879 x 1799 at
1440 x 900 at DPR 2, and `drawingBufferWidth === plateWidth`); `tests/ray.mjs` (a pick submits no frame); and the
pre-commit rule that stage 0 keeps an interactive width of at least 640 in `src/engine/beachPool.ts`.

### 4.3 colonytech/brot

<!-- SEAMS:brot:BEGIN -->
The adapter module is `driver/adapters/brot.mjs`. Stage 1 executed here against a consumer shaped like the listed call sites; stage 2 executed with a synthetic plate; brot itself was not rebuilt or run.

| File | Line | Integration point | Label |
|---|---|---|---|
| `src/main.ts` | 91 | with a stage present the entry registers "brot" | read in refs |
| `src/engine/BrotComputerApp.ts` | 555,559 | display.read(canvas) and display.request(canvas, frameLoop) | read in refs |
| `src/engine/BrotComputerApp.ts` | 762,786 | display.read(canvas) on the resize path and inside sizeFor() | read in refs |
| `src/engine/BrotComputerApp.ts` | 1677-1678 | frameLoop returns without a new request when view.serial repeats | read in refs |
| `src/engine/computerCore.ts` | 300-301 | cutaway pixels already leave inside present() over the visible rectangle | read in refs |
| `src/engine/brotPool.ts` | 64-66 | plate exports ss_brot_rgba_ptr, ss_brot_tonemap_slab_ptr, ss_brot_density_ptr | read in refs |
<!-- SEAMS:brot:END -->

Stage 1. `installBrotStage(window, display, { program })`. Brot needs a new serial at each opportunity
(`src/engine/BrotComputerApp.ts:1677-1678`) and a drawing buffer of the exact size
(`tests/edges.mjs`: 1170 x 2532 at 390 x 844 at DPR 3).

Stage 2. Brot's world is a set of orbits, one result per device pixel, so there is no optical transport to
consolidate. `createBrotWorld()` makes the orbit engine the query backend of the observer lattice:
`world.submit(plate, width, height, boxes)` holds the observers of the changed rectangles, the driver commits the
plate values at the next opportunity, and the lattice keeps N3a state, the dirty rectangle, the N2 history, and
the seal. An unchanged value is not presented.

Limits. The observer holds 10-bit linear radiance per channel, so brot hands over its plate before the 8-bit
display encoding. The orbit work itself stays in brot.

The checks that must stay green are `tests/verify_brot.mjs`, `tests/julia-display.mjs` and `tests/edges.mjs`.

### 4.4 colonytech/fluid

<!-- SEAMS:fluid:BEGIN -->
The adapter module is `driver/adapters/fluid.mjs`. Stage 1 and stage 2 executed here against a consumer and a frame shaped like the listed call sites; fluid itself was not rebuilt or run.

| File | Line | Integration point | Label |
|---|---|---|---|
| `src/main.js` | 7 | const stage = window.__aquariusStage: the stage is mandatory | read in refs |
| `src/main.js` | 112 | wake(): display.request(canvas, tick) while no worker grant is outstanding | read in refs |
| `src/main.js` | 116 | cancel(): display.cancel(raf) | read in refs |
| `src/main.js` | 222 | stage.acquire() resolves the program record (program.bytes.observe, program.bytes.section) | read in refs |
| `src/main.js` | 245 | the entry registers "fluid" with the stage | read in refs |
| `src/main.js` | 60-61 | frame.count, frame.ids, frame.xyz (3 floats per parcel) and optic.project(x, y, z) | read in refs |
| `src/lens.js` | 41 | lens cutaway putImageData runs from a worker reply; move it into the frame | read in refs |
<!-- SEAMS:fluid:END -->

Stage 1. Fluid has no standalone boot: `src/main.js:7` requires the stage. `installFluidStage(window, display,
{ acquire })` takes the site's loader for fluid's program record and passes its result through unchanged. Fluid's
physics clock reads the callback time, so that time stays in the `performance.now()` domain.

Stage 2. `createFluidFeed(core, { project, depthOf })` reads `frame.count` and `frame.xyz` and projects each
parcel with fluid's `optic.project` (`src/main.js:60-61`). A parcel that leaves the frame has its deposit removed.

The check that must stay green is `tests/clock.mjs` (display timestamps from 24 Hz to 1000 Hz drive
`fluid_request`).

### 4.5 colonytech/denserender

<!-- SEAMS:denserender:BEGIN -->
The adapter module is `driver/adapters/denserender.mjs`. Phase feed executed here on the real particle records of refs/denserender; trail feed executed with synthetic points; the Metal engine was not run.

| File | Line | Integration point | Label |
|---|---|---|---|
| `engines/metal/denserender_metal.mm` | 32-36 | UNITS 22500, MSHIFT 16, MMOD = UNITS << MSHIFT, UNITS_PER_FRAME 25, UNITS_PER_TRAIL_STEP 30 | read in refs |
| `engines/metal/denserender_metal.mm` | 69 | Particle { u32 p0, l0, meta; f32 rad, a, b, c, d } (32 bytes); TrailPoint { pos[3], opac, side[3], col[3] } (40 bytes) | read in refs |
| `engines/metal/denserender_metal.mm` | 115 | addmod(a, b): one conditional subtraction of MMOD | read in refs |
| `engines/metal/denserender_metal.mm` | 896-907 | kernel advance: kind 2 keeps its phase; kind 1 uses increment 1; others use increment sidx; swirl uses increment 5 | read in refs |
| `engines/metal/denserender_metal.mm` | 1490-1491 | forward increments ((turns * 25) mod 22500) << 16 and their additive inverses | read in refs |
| `scenes/aquarius-loop/consts.json` | shell_n_turns, swirl_turns | shell turns [16, 15, 14, 13, 12], swirl turns 6 | read in refs |
| `scenes/aquarius-loop/particles.bin` | - | 4,286,112 bytes = 133,941 records | read in refs |
<!-- SEAMS:denserender:END -->

denserender is an offline renderer and has no display loop, so there is no stage 1. Its state lives on the integer
phase lattice Z_M with M = 22500 * 2^16 = 1,474,560,000, the lattice liquidlight uses for orientation phases.

Stage 2 has two feeds.

- `createPhaseFeed(core, particles)` deposits each particle into the column addressed by its two integer phases
  and the slab of its shell. Advance and retreat use the engine's own increments, so a step forward and a step
  back return the accumulators exactly, and 900 frames return every phase to its start.
- `createTrailFeed(core, { project })` deposits the engine's materialized trail points (40-byte records) through
  the engine's camera. Its input is the buffer the `materialize` kernel writes.

The frame hashes of denserender (PNG plus SHA-256) must stay unchanged. The adapter reads the pack and writes
nothing to it.

### 4.6 colonytech/jolt

<!-- SEAMS:jolt:BEGIN -->
The adapter module is `driver/adapters/jolt.mjs`. Stage 1 and stage 2 executed here against a consumer shaped like the listed call sites; jolt itself was not rebuilt or run.

| File | Line | Integration point | Label |
|---|---|---|---|
| `softspace/ui/index.html` | 338 | <canvas id="field">: the sheet surface | read in refs |
| `softspace/ui/index.html` | 1247-1248 | resize(): DPR is min(devicePixelRatio, 2) * dprScale; the canvas is not 1:1 above DPR 2 or under the governor | read in refs |
| `softspace/ui/index.html` | 1310-1312 | draw(now) requests the next animation frame unconditionally | read in refs |
| `softspace/ui/index.html` | 1397 | start(): the first requestAnimationFrame(draw) | read in refs |
| `(phone PWA)` | - | no manifest, service worker or offline store exists in the tree | unverified |
<!-- SEAMS:jolt:END -->

Stage 1. `createSheetLoop(clock, canvas, draw, { moving })` replaces the two `requestAnimationFrame(draw)` calls
(`softspace/ui/index.html:1312,1397`). The sheet draws once per opportunity while it reports motion and requests
nothing at rest. `nativeSize(canvas, dpr)` gives the exact device-pixel size.

Decision for the jolt session. The sheet caps DPR at 2 and lowers it under load (`:1247-1248`). Rule 1 of the
contract needs the exact size. The sheet either keeps its governor and stays outside rule 1, or takes the exact
size and governs its instance count only.

Stage 2. `createSheetWorld({ document, selector })` presents the sheet's panels as slabs of one persistent
surface.

Phone PWA. No manifest, service worker, or offline store exists in the jolt tree in `refs/`. The persistent
surface of section 4.7 is the piece such a shell mounts; the shell itself is not written here.

### 4.7 aquariuslab.org and colony.technology

<!-- SEAMS:aquariuslab.org:BEGIN -->
The adapter module is `driver/adapters/aquariuslab-org.mjs`. Executed here on a synthetic page; not applied to the site.

| File | Line | Integration point | Label |
|---|---|---|---|
| `refs/aperture-1x1-36e81074.patch` | 238 | apex/optical.mjs launch(): canvas "aq-hero-canvas" | read in refs |
| `refs/aperture-1x1-36e81074.patch` | 322 | ResizeObserver on the canvas with box "device-pixel-content-box" and a fallback | read in refs |
| `refs/aperture-1x1-36e81074.patch` | 331 | init(); schedule(): the first draw runs inside a scheduled frame | read in refs |
| `(site) assignment of window.__aquariusStage` | - | no file in refs/ assigns the stage; its location in the site is unverified | unverified |
| `(site) instrument mount order` | - | when and where the site calls the registered boot functions is unverified | unverified |
<!-- SEAMS:aquariuslab.org:END -->

<!-- SEAMS:colony.technology:BEGIN -->
The adapter module is `driver/adapters/colony-technology.mjs`. Executed here on a synthetic page; not applied to the site.

| File | Line | Integration point | Label |
|---|---|---|---|
| `(site) page shell` | - | one <canvas> fixed behind the content and data-liquidlight on the panels; markup location unverified | unverified |
| `(site) viewport meta` | - | viewport-fit=cover is required for the full camera plane; its presence is unverified | unverified |
<!-- SEAMS:colony.technology:END -->

Both sites use `mountSite()` in `driver/adapters/site.mjs`: one fixed, edge-to-edge canvas behind the page, and
the elements marked `data-liquidlight` deposit as slabs.

1. First load. The driver builds the lattice, observes once, and comes to rest. At rest the surface world stores
   the core's linear memory, deflated, under a key that includes the device-pixel size.
2. Later load, same size. The driver restores the memory, runs the seal audit, derives the present buffer from the
   accepted observers, and presents once. Zero observers wake.
3. Scroll and reflow. The notification requests a frame. In the frame the layout arrives as sparse deposit
   differences, and the driver writes the bounding rectangle of the pixels that changed.
4. Altered stored memory. The seal audit refuses it and the page builds from its layout.

`mountAquariuslab()` also installs `window.__aquariusStage` with the surface driver's display facade, so the
instruments on the page and the surface share one display opportunity. `mountColonyTechnology()` installs no stage.

Each page needs `<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">` and the
surface style exported as `LIQUIDLIGHT_SURFACE_CSS`.

Limits of the site surface in revision 00.

- A slab resolves at the cell pitch of the lattice (16 device pixels by default). Revision 00 defines no rectangle
  entity, so a slab edge is an area-weighted cell edge.
- The stored surface is the whole linear memory. The measured sizes are in section 3.
- The site sources are absent from `refs/`. Every site integration point is unverified.

### 4.8 aquariuslab/computer and pbit

These two repositories were inspected and have no adapter in revision 00.

| Repository | What was read in refs | Consequence |
|---|---|---|
| computer | only a built web bundle is present (`app/web/assets/index-HgpD4610.js`); it caps the device pixel ratio with `Math.min(window.devicePixelRatio||1,2)` and draws with image smoothing enabled | its plate is scaled to the canvas, so rule 1 of the contract does not hold there; an adapter needs the application source, which is absent from `refs/` |
| pbit | `src/pbit_core.c` defines the carrier conventions the liquidlight records follow (`PBIT_VACUUM_WORD 0x3F800000u` at line 40, the normal-shell lanes, the 17-bit parity) | pbit has no display loop, so there is nothing to adapt; it is the code standard for the record layouts |

Phase 3 of this work reads `refs/computer` for its law-discovery method. That use is recorded in
`spec/PLATO-SELF-EXPLORATION-LIQUIDLIGHT.md`.

## 5. Cleanups that let one driver own every pixel

These are changes in the target repositories. They are listed, not applied.

| Target | Location (read in refs) | Today | Change |
|---|---|---|---|
| water | `src/engine/computerCore.ts:205` | the cutaway canvas receives `putImageData` from a worker reply | set a ready flag in the reply and write inside `present()` |
| beach | `src/engine/computerCore.ts:180` | the same | the same |
| fluid | `src/lens.js:41` | the lens cutaway receives `putImageData` from a worker reply | the same |
| brot | `src/engine/computerCore.ts:300-301` | already writes inside `present()`, over the visible rectangle | none; this is the pattern for the three above |
| water, beach, brot | the `sizeFor()` paths | `canvas.width` is assigned inside the resize notification | record the size and assign it in the next frame |

## 6. Order of rollout and the result that completes each step

1. brot, stage 1. The step is complete when `tests/edges.mjs` reports a 1170 x 2532 drawing buffer and
   `tests/julia-display.mjs` passes with the clock supplying serials.
2. water and beach, stage 1, then the cutaway cleanup. The step is complete when each `verify` chain passes and a
   count of writes outside the frame callback reads 0.
3. fluid, stage 1. The step is complete when `tests/clock.mjs` passes for 24 Hz to 1000 Hz.
4. colony.technology surface. The step is complete when the second load of a page presents once and wakes zero
   observers.
5. aquariuslab.org surface plus shared stage. The step is complete when the instruments' callbacks and the surface
   write fall in the same display opportunity.
6. Stage 2 feeds, one target at a time, each behind that target's own image comparison.
7. jolt, after the DPR decision of section 4.6.
8. denserender, as an offline comparison: the phase feed against the engine's own frames.

## 7. What this plan does not claim

- No target was built or run here. "Executed here" means the adapter ran against the real liquidlight core with
  inputs shaped like the call sites read in `refs/`.
- Stage 2 changes what a target looks like, because the liquidlight query is a different renderer from each
  target's own. Image acceptance for stage 2 belongs to each target.
- The line numbers are those of `refs/` on 2026-12-18. The jolt checkout changed during the survey, so its lines
  need a fresh read before use.
- The driver writes one bounding rectangle per frame. With scattered debris that rectangle covers addresses that
  did not change. The website group measured this in a browser with their own scheduler: at 1170 x 2532 with
  1,000,000 entities one frame woke 125,481 observers and uploaded 195,776 addresses. The figure is theirs. A
  list of smaller rectangles is the next step for the driver and is not in revision 00.
