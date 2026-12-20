// colony-technology.mjs: liquidlight adapter for the colony.technology site.
//
// static site adapter: one persistent observer surface wired to the host canvas and marked panels.

import { seam } from './shared.mjs';
import { mountSite } from './site.mjs';

export const ADAPTER = Object.freeze({
  id: 'colony.technology',
  target: 'colony.technology (site repository absent from refs/)',
  seams: [
    seam('(site) page shell', '-', 'host-bound fixed <canvas> behind page content and data-liquidlight panels', false),
    seam('(site) viewport meta', '-', 'host-bound viewport-fit=cover meta declaration for the full camera plane', false),
  ],
  keepGreen: ['no site test is visible in refs/'],
  status: 'executed here on a synthetic page; not applied to the site',
});

export function mountColonyTechnology({ canvas, wasm, key = 'colony.technology', ...rest }) {
  return mountSite({ canvas, wasm, key, stage: null, ...rest });
}
