// colony-technology.mjs: liquidlight adapter for the colony.technology site.
//
// A static site: one persistent observer surface, no instruments. No source for this site exists in refs/, so
// every integration point is unverified; the module is the complete client side and needs only a canvas and
// the marked elements.

import { seam } from './shared.mjs';
import { mountSite } from './site.mjs';

export const ADAPTER = Object.freeze({
  id: 'colony.technology',
  target: 'colony.technology (site repository absent from refs/)',
  seams: [
    seam('(site) page shell', '-', 'one <canvas> fixed behind the content and data-liquidlight on the panels; markup location unverified', false),
    seam('(site) viewport meta', '-', 'viewport-fit=cover is required for the full camera plane; its presence is unverified', false),
  ],
  keepGreen: ['no site test is visible in refs/'],
  status: 'executed here on a synthetic page; not applied to the site',
});

export function mountColonyTechnology({ canvas, wasm, key = 'colony.technology', ...rest }) {
  return mountSite({ canvas, wasm, key, stage: null, ...rest });
}
