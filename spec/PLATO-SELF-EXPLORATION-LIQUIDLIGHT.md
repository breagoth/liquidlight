# plato self-exploration on liquidlight

This document records one run of a law-discovery loop on the liquidlight core: what was proposed, how each
proposal was checked, what was rejected, what survived, and how a survivor enters `aquariuslab/computer`.

Runner: `tests/plato_liquidlight_explore.c`. Receipt: `receipts/PLATO-EXPLORATION-RECEIPT.json`.
Reproduce with `make plato`.

## 1. Status of the results

- A survivor is a candidate law with zero counterexamples in the recorded trials on the recorded worlds. It is an
  empirical result. No survivor in this document is a proof.
- The candidates were enumerated as full grids from families written for this run. The runner did not invent the
  families. Inside a family it proposes every combination, including the false neighbours of each true law, and
  the rejects are recorded with their first counterexample.
- The charter names commuting U(32) monad views. That construction was not ported. The view family studied here
  is the group (Z/2)^3 of depth-slab exchanges, an exact integer group that acts on the liquidlight column. It is
  a different object from the U(32) wheel of `refs/computer/dwelling/core.mjs`, and section 4.2 says how they
  relate.
- Nothing was written to `refs/computer`. Section 7 gives the integration path and one worked capsule; the growth
  pipeline of that repository could not run from the checkout.

## 2. What the plato line does, as read in `refs/computer`

The repository has no single mechanism named self-exploration. Proposal, checking and sealing are spread over
several loops. Three of them set the method used here.

| Element | Where it lives in `refs/computer` | What this run took from it |
|---|---|---|
| Enumerate, verify, graft | `engine/src/operatorGenesis.ts`: hypotheses run in an N5 pocket and `leakedBits` is a popcount of state before and after (line 1209) | every trial runs in a cavity and the cavity must unfold to its snapshot byte for byte |
| Capsule contract | `dwelling/crystalline-growth.mjs:185-233`: a kernel with `int <px>_selfcheck(void)` and `int <px>_port(const double *, int, double *, int)`, a harness with a `negative_control`, one measured line ending in `PASS` | the form of the worked capsule in section 7 |
| Commuting views | `dwelling/core.mjs:1-11`: U(Theta) = H32 diag(exp(i phi)) H32; every entrant is diagonal in the same basis, so all entrants commute; `proveCommutation` at line 426 | the idea of a family of views that share one basis; replaced here by an exact integer group |
| Da'at | `dwelling/native/monad_cup.c:415-432`: D_t = F_t intersect R_t as a 16-state worked example with D_0 = {11}, D_1 = {2}, D_2 = {7} | the definition D_t = F_t intersect R_t, applied to the observer lattice |
| Calm skip | `dwelling/native/oracle_federation.c:258` (N3a: 0 calm, 1 active, 2 overload) and `calm_region_skips` at lines 698, 830, 839 | the question of how long a calm region may be skipped |

The crystal of that repository holds no law about sleep, wake, or parked observers. The horizon laws of section
4.3 are therefore new to it in subject.

## 3. Method on this substrate

1. Propose. A family is a grid of claims with explicit parameters. The proposer enumerates the whole grid.
2. Isolate. A trial runs inside one speculative cavity: the lattice is brought to rest, an anchor is declared, a
   snapshot of every slab is taken, the trial runs, and the cavity is unfolded. The cavity is accepted only when
   the observers, cells, plate, accumulators, entities, frame header and seal envelope equal the snapshot byte for
   byte, the seal audit holds, and the parity scan finds 0 errors. A cavity is one anchor and unfold bracket;
   revision 00 of the core has one anchor, so cavities do not nest.
3. Verify. The checkers read raw state through the public interface and share no code with the proposer.
   Conservation is exact equality of integer sums (mod 2^32) and of record bytes. Reversibility is the cavity
   unfold. Commutation compares two orders of the same operations on accumulators, entities, and the 63 audited
   observer bits. A claim is evaluated only on states whose full-recompute audit reports 0 state_mismatch.
4. Control. Each family carries planted claims that are false by construction and must be rejected, and planted
   claims that are true by construction and must survive. The checkers also run against three planted faults in
   the core, namely a suppressed wake, a skipped fold, and a cavity left open.
5. Retain. A candidate survives when it held in every trial and at least one trial exercised it (the trial could
   have told the claim from its negation). The survivors are chained through SHA-256 into one seal.

The transcript and the receipt carry no timing. The runner is built at -O0 and at -O3 and the two outputs must be
byte-identical.

## 4. Results

<!-- PLATO:RESULTS:BEGIN -->
One run, seed 0x504c41544f4c4c31. 357 candidates, 53 survivors, 304 rejected, 0 vacuous. The -O0 and -O3 builds produced byte-identical transcripts and receipts (true).

| Family | Candidates | Survivors | Rejected | Trials |
|---|---|---|---|---|
| Da'at equilibrium (4.1) | 67 | 6 | 61 | 201 |
| depth-slab exchange views (4.2) | 85 | 9 | 76 | 5384 |
| horizon laws (4.3) | 31 | 16 | 15 | 47 |
| conserved lane sums (4.4) | 168 | 18 | 150 | 1008 |
| commutation (4.5) | 6 | 4 | 2 | 36 |

Survivors:

| Candidate | Claim | Held in trials |
|---|---|---|
| `daat.sets.000` | D_t = F_t & R_t equals { a : n3a(a,t-1) in {0}, n3a(a,t) in {0}, n3a(a,t+1) in {0} } | 3 of 3 |
| `daat.sets.100` | D_t = F_t & R_t equals { a : n3a(a,t-1) in {0,1}, n3a(a,t) in {0}, n3a(a,t+1) in {0} } | 3 of 3 |
| `daat.sets.010` | D_t = F_t & R_t equals { a : n3a(a,t-1) in {0}, n3a(a,t) in {0,1}, n3a(a,t+1) in {0} } | 3 of 3 |
| `daat.sets.110` | D_t = F_t & R_t equals { a : n3a(a,t-1) in {0,1}, n3a(a,t) in {0,1}, n3a(a,t+1) in {0} } | 3 of 3 |
| `daat.relaxation.monotone` | after the last world change, |D_t| never decreases from one frame to the next | 3 of 3 |
| `daat.rest.is.whole.lattice` | three consecutive frames with zero active observers imply D_t is the whole lattice | 3 of 3 |
| `views.slab.xor1.glass.q1` | observed radiance changes by at most 1 quantum of 1023 per channel when every depth slab s of glass matter moves to s xor 1 | 64 of 64 |
| `views.slab.xor1.absorber.q1` | observed radiance changes by at most 1 quantum of 1023 per channel when every depth slab s of absorber matter moves to s xor 1 | 64 of 64 |
| `views.slab.xor2.absorber.q1` | observed radiance changes by at most 1 quantum of 1023 per channel when every depth slab s of absorber matter moves to s xor 2 | 64 of 64 |
| `views.slab.xor3.absorber.q1` | observed radiance changes by at most 1 quantum of 1023 per channel when every depth slab s of absorber matter moves to s xor 3 | 64 of 64 |
| `views.slab.xor4.absorber.q1` | observed radiance changes by at most 1 quantum of 1023 per channel when every depth slab s of absorber matter moves to s xor 4 | 64 of 64 |
| `views.slab.xor5.absorber.q1` | observed radiance changes by at most 1 quantum of 1023 per channel when every depth slab s of absorber matter moves to s xor 5 | 64 of 64 |
| `views.slab.xor6.absorber.q1` | observed radiance changes by at most 1 quantum of 1023 per channel when every depth slab s of absorber matter moves to s xor 6 | 64 of 64 |
| `views.slab.xor7.absorber.q1` | observed radiance changes by at most 1 quantum of 1023 per channel when every depth slab s of absorber matter moves to s xor 7 | 64 of 64 |
| `views.slab.group` | the slab exchanges form the group (Z/2)^3: T_a T_b = T_b T_a = T_(a xor b) and T_m T_m is the identity, on accumulators (planted true claim) | 8 of 8 |
| `horizon.compose.ripple.k2` | one frame of 2 world ticks and 2 frames of one tick give the same accumulators, entities and audited observer bits (calm ripple) | 3 of 3 |
| `horizon.compose.ripple.k3` | one frame of 3 world ticks and 3 frames of one tick give the same accumulators, entities and audited observer bits (calm ripple) | 3 of 3 |
| `horizon.compose.ripple.k4` | one frame of 4 world ticks and 4 frames of one tick give the same accumulators, entities and audited observer bits (calm ripple) | 3 of 3 |
| `horizon.compose.ripple.k8` | one frame of 8 world ticks and 8 frames of one tick give the same accumulators, entities and audited observer bits (calm ripple) | 3 of 3 |
| `horizon.compose.fracture.k2` | one frame of 2 world ticks and 2 frames of one tick give the same accumulators, entities and audited observer bits (debris in flight) | 3 of 3 |
| `horizon.compose.fracture.k3` | one frame of 3 world ticks and 3 frames of one tick give the same accumulators, entities and audited observer bits (debris in flight) | 3 of 3 |
| `horizon.compose.fracture.k4` | one frame of 4 world ticks and 4 frames of one tick give the same accumulators, entities and audited observer bits (debris in flight) | 3 of 3 |
| `horizon.compose.fracture.k8` | one frame of 8 world ticks and 8 frames of one tick give the same accumulators, entities and audited observer bits (debris in flight) | 3 of 3 |
| `horizon.period.p8` | under the calm ripple, 8 world ticks return the accumulators, the entities and every audited observer bit | 1 of 1 |
| `horizon.period.p16` | under the calm ripple, 16 world ticks return the accumulators, the entities and every audited observer bit | 1 of 1 |
| `horizon.calm.skip.h1` | at rest, 1 frames with zero world ticks wake 0 observers and change 0 bytes of the observer, cell and plate slabs | 1 of 1 |
| `horizon.calm.skip.h2` | at rest, 2 frames with zero world ticks wake 0 observers and change 0 bytes of the observer, cell and plate slabs | 1 of 1 |
| `horizon.calm.skip.h4` | at rest, 4 frames with zero world ticks wake 0 observers and change 0 bytes of the observer, cell and plate slabs | 1 of 1 |
| `horizon.calm.skip.h8` | at rest, 8 frames with zero world ticks wake 0 observers and change 0 bytes of the observer, cell and plate slabs | 1 of 1 |
| `horizon.calm.skip.h16` | at rest, 16 frames with zero world ticks wake 0 observers and change 0 bytes of the observer, cell and plate slabs | 1 of 1 |
| `horizon.calm.skip.h32` | at rest, 32 frames with zero world ticks wake 0 observers and change 0 bytes of the observer, cell and plate slabs | 1 of 1 |
| `lanes.slide.area` | the sum of accumulator lane area over all fine cells (mod 2^32) is unchanged by a slide of 10 device pixels along the screen u axis | 6 of 6 |
| `lanes.slide.my` | the sum of accumulator lane my over all fine cells (mod 2^32) is unchanged by a slide of 10 device pixels along the screen u axis | 6 of 6 |
| `lanes.slide.nu` | the sum of accumulator lane nu over all fine cells (mod 2^32) is unchanged by a slide of 10 device pixels along the screen u axis | 6 of 6 |
| `lanes.slide.nv` | the sum of accumulator lane nv over all fine cells (mod 2^32) is unchanged by a slide of 10 device pixels along the screen u axis | 6 of 6 |
| `lanes.slide.nw` | the sum of accumulator lane nw over all fine cells (mod 2^32) is unchanged by a slide of 10 device pixels along the screen u axis | 6 of 6 |
| `lanes.slide.tau_r` | the sum of accumulator lane tau_r over all fine cells (mod 2^32) is unchanged by a slide of 10 device pixels along the screen u axis | 6 of 6 |
| `lanes.slide.tau_g` | the sum of accumulator lane tau_g over all fine cells (mod 2^32) is unchanged by a slide of 10 device pixels along the screen u axis | 6 of 6 |
| `lanes.slide.tau_b` | the sum of accumulator lane tau_b over all fine cells (mod 2^32) is unchanged by a slide of 10 device pixels along the screen u axis | 6 of 6 |
| `lanes.slide.eta` | the sum of accumulator lane eta over all fine cells (mod 2^32) is unchanged by a slide of 10 device pixels along the screen u axis | 6 of 6 |
| `lanes.slide.sigma` | the sum of accumulator lane sigma over all fine cells (mod 2^32) is unchanged by a slide of 10 device pixels along the screen u axis | 6 of 6 |
| `lanes.slide.var` | the sum of accumulator lane var over all fine cells (mod 2^32) is unchanged by a slide of 10 device pixels along the screen u axis | 6 of 6 |
| `lanes.slide.le_r` | the sum of accumulator lane le_r over all fine cells (mod 2^32) is unchanged by a slide of 10 device pixels along the screen u axis | 6 of 6 |
| `lanes.slide.le_g` | the sum of accumulator lane le_g over all fine cells (mod 2^32) is unchanged by a slide of 10 device pixels along the screen u axis | 6 of 6 |
| `lanes.slide.le_b` | the sum of accumulator lane le_b over all fine cells (mod 2^32) is unchanged by a slide of 10 device pixels along the screen u axis | 6 of 6 |
| `lanes.tumble.lens` | the sum of accumulator lane lens over all fine cells (mod 2^32) is unchanged by a tumble of the facet normal with the centre fixed | 6 of 6 |
| `lanes.tumble.le_r` | the sum of accumulator lane le_r over all fine cells (mod 2^32) is unchanged by a tumble of the facet normal with the centre fixed | 6 of 6 |
| `lanes.tumble.le_g` | the sum of accumulator lane le_g over all fine cells (mod 2^32) is unchanged by a tumble of the facet normal with the centre fixed | 6 of 6 |
| `lanes.tumble.le_b` | the sum of accumulator lane le_b over all fine cells (mod 2^32) is unchanged by a tumble of the facet normal with the centre fixed | 6 of 6 |
| `commute.deposit.deposit` | two cell deposits give the same accumulators in either order (planted true claim) | 6 of 6 |
| `commute.deposit.inverse` | a cell deposit followed by its removal leaves the accumulators unchanged (planted true claim) | 6 of 6 |
| `commute.deposit.step` | a cell deposit and a world step of other matter give the same accumulators and audited bits in either order | 6 of 6 |
| `commute.fracture.deposit` | the fracture impulse and a cell deposit elsewhere give the same accumulators and entities in either order | 6 of 6 |

Rejected candidates are listed in the receipt with their first counterexample. Three examples:

- `daat.control.sleep.now.suffices`: world N=120: 86101 observers sleep at t and are outside D_t.
- `views.slab.xor7.emitter`: trial 0: 92 observers differ (first at x=96 y=64), largest difference 47 quanta.
- `horizon.period.p7`: difference mask 7 (1 accumulators, 2 entities, 4 audited bits), 963 observers.
<!-- PLATO:RESULTS:END -->

### 4.1 Da'at equilibrium on pixel cavities

For a frame t, F_t is the set of observers whose 16-byte record is unchanged by the forward step t to t+1, R_t is
the set unchanged by the reverse step t to t-1, and D_t = F_t intersect R_t. The checker computes D_t from record
bytes alone. A candidate claims that D_t equals the set of observers whose N3a values at t-1, t, and t+1 lie in
three given sets; the grid has 64 such claims.

Surviving law. D_t is the set of observers that are in SLEEP at t-1, at t, and at t+1. Three two-bit fields decide
membership, and no record is read. Three more grid points survive because they describe the same set on every
state the core can reach. A PHASE_TRACK observer never goes to SLEEP without an exact query in between, so
allowing PHASE_TRACK at t-1 or at t adds no observer. The planted claim "D_t is the set of observers that sleep
at t" is rejected, because an observer that sleeps at t and wakes at t+1 is outside D_t.

Two further claims survive. After the last world change the size of D_t never decreases from one frame to the
next. Three consecutive frames with zero active observers have D_t equal to the whole lattice.

Use. D_t is the set a driver may skip. The law gives it from the N3a fields the driver already holds.

### 4.2 Depth-slab exchange views

The 8 depth slabs of a column carry a three-bit index. View T_m reads slab (s xor m) at depth s. The seven
non-trivial views commute, each is its own inverse, and T_a T_b = T_(a xor b); the runner confirms this group
structure on the accumulators as a planted true claim.

A candidate claims that the observed radiance is the same in view T_m for matter of one class, either exactly or
within 1 quantum of 1023 per channel. The grid is 6 material classes by 7 views by 2 tolerances.

Result. Exact invariance is rejected for every class and every view. For pure absorbers (optical depth only) the
difference is exactly 1 quantum where it occurs: the query truncates after each slab, and truncated products do
not commute in the last bit. Within 1 quantum, all 7 views survive for absorbers in 64 of 64 trials each. For
refracting, scattering, and emitting matter the views are rejected at both tolerances, and the differences are
many quanta, because light emitted or scattered behind a slab is attenuated by it and deflection accumulates in
order. One further grid point survives at the 1-quantum tolerance for the glass class in the
adjacent-pair view (m = 1). The runner has no explanation for it; it is recorded as a survivor of its trials and
is the first candidate to test with more worlds.

Relation to the U(32) views. Both families are sets of operators that commute because they share one basis: the
Walsh-Hadamard basis diagonalizes the U(32) wheel and it also diagonalizes every xor translation of an index. The
slab exchanges are xor translations of a 3-bit index, so they are the integer, permutation-valued members of that
picture. They are not the U(32) wheel: they carry no phases and act on 8 slabs, not on 32 amplitudes.

### 4.3 Horizon laws: tick composition, period, calm skip

- Tick composition. One frame of k world ticks and k frames of one tick give the same accumulators, the same
  entities, and the same audited observer bits after the tracked values settle, for k in {2, 3, 4, 8}, under a
  calm ripple and with debris in flight. A driver that falls behind may run several ticks in one frame.
- Period. Under the calm ripple, p world ticks return the accumulators, the entities, and every audited observer
  bit exactly when p is a multiple of 8. The 14 other values of p from 1 to 16 are rejected.
- Calm-skip horizon. At rest, h frames with zero ticks wake 0 observers and change 0 bytes of the observer, cell,
  and plate slabs, for every h tested up to 32. The frame header chain still advances. The planted claim that one
  ripple tick is calm is rejected.

### 4.4 Conserved lane sums of the accumulator field

The fine-cell accumulator has 28 lanes of Z/2^32. A candidate claims that the sum of one lane over all fine cells
is unchanged by one class of motion. The grid is 28 lanes by 6 motions, and the checker knows the lanes only as
positions.

- A slide by a whole number of device pixels along u conserves the lanes listed in the table: covered area, the
  first moment across the slide, the three components of the area-weighted normal, optical depth per channel,
  deflection, scattering, variance, and emission.
- The same slide by a fractional pixel count conserves no lane. The conserved sums are a consequence of the
  translation symmetry of the pixel lattice, and that symmetry holds only for whole pixels.
- A tumble conserves only the lanes that do not depend on orientation.
- A drift in depth, a fall, and a flight off the lattice conserve no lane.

The lane count n (deposited pieces), the first moment along the slide, the conic coefficients, and the
independent-cover lanes lam and kap are not conserved by any motion: they depend on how matter is split across
cells.

### 4.5 Commutation of boundary operations

Two cell deposits commute; a deposit and its removal cancel; a deposit commutes with a world step of other
matter; the fracture impulse commutes with a deposit elsewhere. The planted false claims (a launch against a world
step, the fracture impulse against two world ticks) are rejected.

## 5. Controls

<!-- PLATO:CONTROLS:BEGIN -->
| Control | Result |
|---|---|
| planted false claims rejected | 4 of 4 |
| planted true claims that survived | 3 of 3 |
| suppressed wake is reported by the audit | reported 1491, pass |
| skipped fold is reported by the Layer 2 verification | reported 1, pass |
| a cavity left open fails the byte comparison | reported 1, pass |
| the same cavity is exact after its unfold | reported 1, pass |
| cavities entered by trials | 5592 |
| cavities exact after the unfold | 5592 |
| cavities with state_mismatch after the unfold | 0 |
| seal audit failures, parity errors after an unfold | 0, 0 |
| frames run, audits run | 18498, 5509 |
| state_mismatch observers and Layer 2 mismatches found by audits inside trials | 0 |

Survivor seal (SHA-256 chain over the survivors in order): `d4c9fec488b89d29f4e5f5ef5ec4dd6cd35932d85f35638aa7195fa05033ecc7`.
<!-- PLATO:CONTROLS:END -->

## 6. A defect this run exposed in the core

The first runs reported cavities that were not exact after the unfold, in the group check of section 4.2 and in
the commutation trials of section 4.5. Those are the trials that deposit and unfold without running a frame. The
cause was in the core, where `ll_unfold_to_anchor` returned without undoing boundary events when no frame had run
since the anchor, so a deposit that was made and then unfolded stayed in the accumulators. The correction is in
`native/liquidlight_core.c` (the unfold now rewinds every boundary event since the anchor) with a check in
`tests/test_core.c`. It was made before the final certified benchmark run, and the receipt of this document comes
from the corrected core.

Two mistakes in the runner itself were found by its own controls in the same pass and corrected: a comparison
that used the size of the entity table after the cavity had closed, and a planted claim that the core refuses to
execute (a fracture while the ripple runs), which made it vacuous.

## 7. Integration path into `aquariuslab/computer`

A law enters that repository as a capsule triple under `dwelling/growth/capsules/`:
`<id>.contract.json`, `<id>.kernel.c`, `<id>.harness.c`. The kernel is at most 12,500 bytes of standard C11 with
no I/O and no heap, every file-scope name carries one prefix, and it defines `int <px>_selfcheck(void)` and
`int <px>_port(const double *x, int n, double *y, int m)`. The harness has an independent oracle, at least one
`negative_control`, and prints one measured line that ends in `PASS`
(`dwelling/crystalline-growth.mjs:185-233`).

A capsule cannot include the liquidlight core, so each law is restated as a self-contained kernel that carries
its own arithmetic.

The worked capsule is `plato/capsules/c95-liquidlight-slab-exchange.{contract.json,kernel.c,harness.c}` with
prefix `llx`. It states the absorber law of section 4.2 on its own terms: a column of 8 slabs composed in Q16 with
truncation
has the same transmittance in every exchange view up to 7 units of 2^-16, which is at most 1 quantum of a 10-bit
code; each view lies less than 8 units below the order-free real product; an emissive column is refused through
the invariant path.

<!-- PLATO:CAPSULE:BEGIN -->
Local check (`node tools/check_capsule.mjs plato/capsules/c95-liquidlight-slab-exchange`): 0 contract errors; kernel 5278 bytes, harness 4183 bytes; harness time 0.484 s. Measured line:

```
llx columns=20000 views=7 max_units_below_real=5.269 max_view_units=4 max_code_quanta=1 emissive_refused=1999/2000 PASS
```
<!-- PLATO:CAPSULE:END -->

Steps for the session that owns `aquariuslab/computer`.

1. Copy the three files into `dwelling/growth/capsules/`.
2. Confirm that cycle 95 and prefix `llx` are free, and set `stratum` and the bridge facet from the crystal as it
   stands. The contract proposes one bridge, to `op_c93_continuum_pyro_planck_rte`, which the checkout in `refs/`
   names in `dwelling/growth/GROWTH-RECEIPT.json`.
3. Run `node dwelling/crystalline-growth.mjs --verify`, then `--grow`. The growth receipt must show the existing
   records byte-equal and the new capsule with its measured `PASS` line.

`--verify` and `--grow` were not run here. They need `engine/dist` and the crystal state, which are absent from
the checkout. The local check applies the contract rules that need no other part of that repository.

The other survivors follow the same path. The Da'at law needs a kernel that carries a small N3a transition
automaton; the horizon and lane laws need the reversible integer step and a rasterizer. Those kernels are not
written here.

## 8. Limits

- Worlds are small (256 x 256 and 512 x 512 observers) and few. A survivor may fall to a larger search.
- The families were chosen by the author of the runner. A law outside these grids cannot be found by this run.
- The depth-slab family replaces the charter's U(32) views; it does not implement them.
- One cavity depth. Recursive speculative search with nested cavities is outside revision 00 of the core.
