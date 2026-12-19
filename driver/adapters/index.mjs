// index.mjs: the adapter registry (metadata only; import an adapter module to use its functions).
import { ADAPTER as glass } from './glass.mjs';
import { ADAPTER as water } from './water.mjs';
import { ADAPTER as beach } from './beach.mjs';
import { ADAPTER as brot } from './brot.mjs';
import { ADAPTER as fluid } from './fluid.mjs';
import { ADAPTER as denserender } from './denserender.mjs';
import { ADAPTER as jolt } from './jolt.mjs';
import { ADAPTER as aquariuslabOrg } from './aquariuslab-org.mjs';
import { ADAPTER as colonyTechnology } from './colony-technology.mjs';

export const ADAPTERS = Object.freeze([glass, water, beach, brot, fluid, denserender, jolt, aquariuslabOrg, colonyTechnology]);
