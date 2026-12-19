// jolt.mjs: liquidlight adapter for colonytech/jolt (drafting-sheet web harness).
//
// The drafting sheet owns a WebGL2 canvas and an unconditional requestAnimationFrame loop with a DPR cap and a
// frame-rate governor. Stage 1 gives it the display clock (one callback per opportunity, a frame only on
// demand) and the exact device-pixel size. Stage 2 presents the sheet's panels as a persistent surface.
// A phone PWA (manifest, service worker, offline store) is absent from the jolt tree in refs/; the persistent
// surface below is the piece such a shell would mount.

import { seam, createSurfaceWorld, layoutRects } from './shared.mjs';

export const ADAPTER = Object.freeze({
  id: 'jolt',
  target: 'colonytech/jolt',
  seams: [
    seam('softspace/ui/index.html', '338', '<canvas id="field">: the sheet surface', true),
    seam('softspace/ui/index.html', '1247-1248', 'resize(): DPR is min(devicePixelRatio, 2) * dprScale; the canvas is not 1:1 above DPR 2 or under the governor', true),
    seam('softspace/ui/index.html', '1310-1312', 'draw(now) requests the next animation frame unconditionally', true),
    seam('softspace/ui/index.html', '1397', 'start(): the first requestAnimationFrame(draw)', true),
    seam('(phone PWA)', '-', 'no manifest, service worker or offline store exists in the tree', false),
  ],
  keepGreen: ['no display test exists in the jolt tree; the sheet keeps its WebGL2 program and its DOM'],
  status: 'stage 1 and stage 2 executed here against a consumer shaped like the listed call sites; jolt itself was not rebuilt or run',
});

/** Exact device-pixel size of a canvas: CSS box times devicePixelRatio, no cap. */
export function nativeSize(canvas, dpr) {
  const r = canvas.getBoundingClientRect();
  return { width: Math.max(1, Math.round(r.width * dpr)), height: Math.max(1, Math.round(r.height * dpr)) };
}

/**
 * Stage 1: replaces `requestAnimationFrame(draw)` at lines 1312 and 1397. The sheet calls loop.wake() from its
 * input and state handlers; draw(time, view) runs once per display opportunity while the sheet reports motion.
 */
export function createSheetLoop(clock, canvas, draw, { moving = () => false } = {}) {
  let handle = 0, running = false;
  const tick = (time, view) => {
    handle = 0;
    if (!running) return;
    draw(time, view);
    if (moving()) wake();
  };
  function wake() { if (running && !handle) handle = clock.request(canvas, tick); }
  return {
    start() { if (!running) { running = true; wake(); } },
    stop() { running = false; if (handle) { clock.cancel(handle); handle = 0; } },
    wake,
    get pending() { return handle !== 0; },
  };
}

/** Stage 2: the sheet's panels as slabs of one persistent surface. */
export function createSheetWorld({ document: doc, selector = '[data-liquidlight]', store = null, key = 'jolt-sheet', materials = [] } = {}) {
  return createSurfaceWorld({ rects: (driver) => layoutRects(doc, driver, selector), store, key, materials, options: { maxEntities: 16, ringBytes: 1 << 20 } });
}
