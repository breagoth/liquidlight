// aquariuslab-org.mjs: liquidlight adapter for the aquariuslab.org site.
//
// the site hosts the instruments (water, beach, brot, fluid) and owns `window.__aquariusStage`.
// integration seams below are derived from refs/aperture-1x1-36e81074.patch (apex/optical.mjs)
// and the consumer side of the live stage interface for host-bound site wiring.

import { seam } from './shared.mjs';
import { mountSite } from './site.mjs';

export const ADAPTER = Object.freeze({
  id: 'aquariuslab.org',
  target: 'aquariuslab.org (site repository absent from refs/)',
  seams: [
    seam('refs/aperture-1x1-36e81074.patch', '238', 'apex/optical.mjs launch(): canvas "aq-hero-canvas"', true),
    seam('refs/aperture-1x1-36e81074.patch', '322', 'ResizeObserver on the canvas with box "device-pixel-content-box" and a fallback', true),
    seam('refs/aperture-1x1-36e81074.patch', '331', 'init(); schedule(): the first draw runs inside a scheduled frame', true),
    seam('(site) assignment of window.__aquariusStage', '-', 'host-bound stage assignment provided by the aquariuslab.org shell', false),
    seam('(site) instrument mount order', '-', 'host-bound boot registration sequence invoked by the aquariuslab.org shell', false),
  ],
  keepGreen: ['apex/tests/landing.mjs (named in the patch; not present in refs/)', 'the four instruments\' own chains listed in their adapters'],
  status: 'executed here on a synthetic page; not applied to the site',
});

/**
 * One surface for the landing canvas and one display clock for every instrument on the page: the stage's
 * display is the surface driver's facade, so an instrument callback and the surface write share one display
 * opportunity. `stage` carries the site's program loader ({ acquire }) and its material, worker and machine.
 */
export function mountAquariuslab({ canvas, wasm, stage = {}, key = 'aquariuslab.org', ...rest }) {
  return mountSite({ canvas, wasm, key, stage, ...rest });
}
