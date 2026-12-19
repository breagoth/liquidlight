// glass.mjs: the reference world of the Glass-Shatter experiment as a driver world.
// A still glass of water on the reference surface; one pointer press releases every bond.

export const ADAPTER = Object.freeze({
  id: 'glass',
  target: 'liquidlight reference world (native/liquidlight_core.c, ll_scene_glass_build)',
  stage: 2,
  seams: [],
  keepGreen: ['make test', 'make parity'],
  status: 'executed in tests/verify_driver.mjs against wasm/liquidlight_core.wasm',
});

export function createGlassWorld({ entities = 10000, seed = 0x51A7n, ripple = false, options = undefined } = {}) {
  let moving = false, lastTick = -1n, broken = false, anchored = false;
  return {
    options: { maxEntities: Math.max(4096, entities + 64), ...(options ?? {}) },
    mount(core) {
      if (core.sceneGlass(entities, seed) < 0) throw new Error('glass: the scene does not fit this lattice');
      core.ripple(ripple);
      moving = false; broken = false; anchored = false; lastTick = -1n;
    },
    input(event, core) {
      if (event.type !== 'pointerdown' || broken) return;
      core.fracture();
      broken = true; moving = true; lastTick = core.header().worldTick;
    },
    /** True while a world step still moves an entity. A frame with zero ticks keeps the previous answer. */
    active(core) {
      if (moving) {
        const tick = core.header().worldTick;
        if (tick !== lastTick) { lastTick = tick; moving = core.stats().entitiesMoving > 0; }
      }
      return moving || ripple;
    },
    /** At rest and intact: this state becomes the rewind anchor. */
    rest(core) { if (!broken && !anchored) anchored = core.anchor() === 0; },
    rewound() { broken = false; moving = false; lastTick = -1n; },
    get broken() { return broken; },
    get anchored() { return anchored; },
  };
}
