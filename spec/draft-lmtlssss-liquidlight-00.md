---
docname = draft-lmtlssss-liquidlight-00
title = "liquidlight: A Universal Display-Observer Optical Transport Primitive over softspace and softerspace"
abbrev = liquidlight
category = info
submissiontype = IETF
ipr = trust200902
date = 2026-12-18
author = lmtlssss
organization = colony.technology
email = lmtlssss@colony.technology
keywords = liquidlight, softspace, softerspace, display observer lattice, optical transport, associative observation field, Hilbert lattice, reversible computing, incremental additive-PRF seal, prehistory rewind, presentation contract
---

# Abstract

This document specifies liquidlight, a display-observer optical transport primitive built on softspace and softerspace. A physical display is a fixed lattice of W x H optical sensors read at a hardware cadence. liquidlight gives each device pixel one persistent 16-byte Pass H observer cavity, keeps the optical consequences of the world in a display-bounded field of 32-byte associative cell operators addressed by Skilling 3D Hilbert keys, and lets the world evolve on its own reversible schedule. One observer query reads at most K = 12 field records, so observation work per active pixel has a fixed bound that does not depend on the number of world entities.

Every observer carries an inline two-bit N3a wake state with four values (SLEEP, PHASE_TRACK, DELTA_OBSERVE, DISCONTINUITY). An observer wakes only when a record it reads changes bits. Every mutation of an observer, a cell, or a caustic-plate texel records a sparse N2 XOR tuple and moves a position-bound 128-bit additive SipHash-2-4-128 sum, and one display opportunity commits one 224-byte IMP-9 envelope. An involutory rewind restores an anchored state bit for bit.

The document gives the binary layouts (LiquidLightObserver16, LiquidLightCell32, LiquidLightPlate16, LiquidLightFrameHeader, and the 224-byte envelope), the associative transport algebra, the wake transitions, reverse-projected caustic footprint invalidation, the display-cadence presentation contract, the rewind and seal procedures, and a four-ledger accounting rule. It reports a three-stage glass-shatter experiment measured on Apple M6 with a C11 core, a 0-import wasm32 core, and a Metal 4 backend whose result vectors are equal.

# Introduction {#introduction}

A conventional renderer redoes work in proportion to world complexity on every refresh: each triangle, shard, droplet, and light path is rasterized or traced again whether or not anything a pixel sees has changed. The display does not need that. It asks one question per pixel per refresh: what radiance arrives at this sensor now.

liquidlight answers that question with three layers that are separated by declared boundaries.

- Layer 1, the world cavity, holds matter and advances it with a reversible integer step. It deposits each entity into exact additive accumulators. Matter at rest emits zero traffic.
- Layer 2, the associative observation field, consolidates the optical effect of any amount of matter into fixed-size cell operators on an observer-aligned lattice. Its size depends on the display, not on the entity count.
- Layer 3, the display observer lattice, holds one persistent observer per device pixel. An observer that reads only unchanged records stays asleep and costs zero reads and zero writes.

The design follows the softspace discipline of [SOFTSPACE-04] and the closed-circulation results of [AQUARIUS-220]: interior steps are bijections, state changes are sparse N2 XOR deltas, control state rides in zero-byte N3a fields, integrity is an O(changed) IMP-9 seal, and accounting keeps separate ledgers. liquidlight adds the display as the boundary cut: the device pixel lattice and its presentation cadence are the place where observations leave the cavity.

The reference core performs zero floating-point operations. Every state transition and every query is fixed-point integer arithmetic, so equality of results across optimization levels, wasm32, and the GPU is a property of the text of the algorithm, and a digest chain checks it.

# Conventions and Requirements Language {#conventions}

The key words "MUST", "MUST NOT", "REQUIRED", "SHALL", "SHALL NOT", "SHOULD", "SHOULD NOT", "RECOMMENDED", "NOT RECOMMENDED", "MAY", and "OPTIONAL" in this document are to be interpreted as described in BCP 14 [RFC2119] [RFC8174] when, and only when, they appear in all capitals, as shown here.

All multi-byte fields are little-endian. Bit ranges are written [high:low] with bit 0 the least significant. A lane is a 32-bit unsigned word. Qm.n names an unsigned fixed-point number with m integer bits and n fractional bits. Provenance tags (proved, measured, simulated) have the meaning given in [SOFTSPACE-04].

# Terminology and System Model {#terminology}

The display observer lattice is the W x H device pixels of one display surface. The observer of pixel (x, y) has the permanent address a = y * W + x. Addresses are in device pixels, never in CSS pixels or scaled units.

A display opportunity is one presentation slot of the display hardware, delivered to software as one frame callback.

The observation field is the Layer-2 lattice. Its lateral axes are aligned with the observer lattice and its third axis is depth along the observer ray. A fine cell covers b x b device pixels (b = 2^cell_shift) and one of 8 depth slabs. A column is the set of 8 fine cells behind one b x b block.

The caustic plate is a 2^Lp x 2^Lp lattice of texels on the reference surface, in light space. A texel holds the irradiance that reaches the surface after shadowing and focusing by the matter above it.

An entity is one piece of world matter in Layer 1. The reference core defines thin refractive discs (shards), refractive spheres (droplets), and emissive scattering parcels.

A record is one LiquidLightObserver16, LiquidLightCell32, or LiquidLightPlate16.

A step is one Layer-2 record read by an observer query. K = 12 is the step budget.

An anchor is a state declared as the base of rewind history.

The three layers and their boundaries are:

```ascii-art
     boundary cut B: entity deltas, world clock, visible rectangle
  +------------------------------------------------------------------+
  | Layer 1  world cavity                                            |
  |   entities --(reversible integer step)--> exact additive         |
  |   accumulators per fine cell and per plate texel (abelian group) |
  +--------------------------------+---------------------------------+
                                   | sparse N2 deltas, Hilbert keys
  +--------------------------------v---------------------------------+
  | Layer 2  associative observation field (display-bounded)         |
  |   LiquidLightCell32 x (columns x 8 slabs), levels 0..Lu          |
  |   LiquidLightPlate16 caustic plate in light space                |
  +--------------------------------+---------------------------------+
                                   | wake where read bits changed
  +--------------------------------v---------------------------------+
  | Layer 3  display observer lattice, 1:1 device pixels             |
  |   LiquidLightObserver16 x (W x H), N3a in {0, 1, 2, 3}           |
  |   one query reads at most K = 12 Layer-2 records                 |
  +--------------------------------+---------------------------------+
                                   | at most one present per
                                   v display opportunity
                             display memory
```

Each layer keeps the softspace invariants of [SOFTSPACE-04] that apply to it. Layer 1 is a history-free interior bijection: the inverse step is computed from present state alone, which is logical reversibility in the sense of [BENNETT1973]. Layers 2 and 3 change only through sparse N2 XOR tuples over 16-byte carriers. All three hold records in Pass H normal-shell carriers with algebraic parity and a single-XOR vacuum involution.

# Separating World Entities, Resident Slabs, Observer Work, and Physical Throughput {#separation}

Accounting stays exact when four quantities occupy separate ledger columns. An implementation MUST report them separately and MUST NOT sum one column into another.

1. Logical world entities. The count of entities in Layer 1, the count that moved in a step, and the count of accumulator updates they caused. World-step work grows with the number of moving entities. liquidlight makes no claim that world-step work is independent of the entity count.

2. Resident slab bytes. The bytes of each resident slab: observers, cells, plate, accumulators, entities, the N2 ring, XOR blocks, and working maps. Layer 2 and Layer 3 bytes depend on the display. Layer 1 bytes depend on the entity count, and high-entropy entity state obeys Shannon source-coding conservation: n independent entities occupy n entity records.

3. Active observer work. The count of observers per N3a state, the count woken, the Layer-2 records read, the largest step count of any query, and the observer records read while resolving wake footprints. liquidlight states a bound that is independent of the entity count for this column only, and the bound is K = 12 steps per query.

4. Wall-clock and GPU timings. Measured durations on named hardware, with the timed region stated. Timings are evidence about one machine under one load. They are reported beside the operation counts of column 3 and never replace them.

Consolidation is lossy and the loss has its own measurement. A cell that holds several entities stores their mean optical effect, so a pixel inside it reads a prefiltered value. Section {{measured}} reports the deviation of that value from a per-entity reference. Wall-plug power was not metered for this revision and no power figure appears in this document.

The bound of column 3 is structural. It follows from the query of {{query}}, which reads 8 fine cells, at most 1 coarse cell, and at most 3 plate texels, and it holds for any entity count because the entity count never enters the query.

# Binary Layouts {#layouts}

## Carrier Shell, Vacuum, and Algebraic Parity {#carrier}

Every record is an array of lanes. Every lane is 0x3F800000 | m, where m is a 23-bit mantissa field, so every lane is an IEEE-754 binary32 value in the normal shell [1.0, 2.0). A lane whose top 9 bits differ from 0x3F800000 is altered.

The last lane of a record carries a 17-bit algebraic parity in mantissa bits [22:6]. The parity is CRC-17 with generator

    g(x) = x^17 + x^16 + x^14 + x^13 + x^11 + x^6 + x^4 + x^3 + x + 1   (0x1685B)

zero initial value and zero final XOR, computed over the data bits of the record: every mantissa bit of every lane below the parity field, most significant data bit first, where data bit k of an n-lane record is bit (k mod 23) of lane floor(k / 23). A 4-lane record has 75 data bits and a 92-bit codeword. An 8-lane record has 167 data bits and a 184-bit codeword. The generator is the 17-bit generator of [ISO11898].

The code is linear and g has constant term 1, so every single-bit flip of a mantissa bit leaves a nonzero syndrome, and every flip of a shell bit fails the shell test. Every single-bit alteration of a record is therefore detected (proved). The multiplicative order of x modulo g is 255, which exceeds both codeword lengths, so every double-bit flip inside the mantissa field is detected (proved). Exhaustive enumeration found zero undetected error patterns of weight 2, 3, 4, and 5 in the 92-bit codeword and of weight 2, 3, and 4 in the 184-bit codeword (measured; weight 5 at 184 bits was not enumerated).

The vacuum record has every lane equal to 0x3F800000, which is {1.0, 1.0, 1.0, 1.0} for a 16-byte record. It is a codeword. For any record p, the delta d = p XOR vacuum satisfies p XOR d = vacuum and vacuum XOR d = p: one XOR maps a record to vacuum and back. An untouched lattice is all vacuum, and a full unwind to the first anchor restores vacuum everywhere.

The parity is unkeyed and is not position-bound. Position binding and keyed integrity come from the IMP-9 tags of {{seal}}.

## LiquidLightObserver16 {#observer16}

One per device pixel, 16 bytes, 4 lanes. The 73-bit payload P occupies the mantissa bits below the N3a field.

```ascii-art
  lane 0   m[22:0] = P[22:0]
  lane 1   m[22:0] = P[45:23]
  lane 2   m[22:0] = P[68:46]
  lane 3   m[3:0]  = P[72:69]   m[5:4] = N3a   m[22:6] = CRC-17

   one lane, bit 31 at the left; the shell is bits 31..23

   3                   2                   1
   1 0 9 8 7 6 5 4 3 2 1 0 9 8 7 6 5 4 3 2 1 0 9 8 7 6 5 4 3 2 1 0
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |0 0 1 1 1 1 1 1 1|        mantissa field m (23 bits)           |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

| Payload bits | Field | Class |
|---|---|---|
| [9:0] | radiance R, 10-bit display-referred linear | audited |
| [19:10] | radiance G | audited |
| [29:20] | radiance B | audited |
| [41:30] | dependency cell: level-4 Skilling Hilbert key | audited |
| [42] | dependency cell valid | audited |
| [50:43] | caustic sector mask | audited |
| [62:51] | floor sensitivity k, 4 bits per channel | audited |
| [66:63] | optical entropy | path-dependent |
| [69:67] | age: PHASE_TRACK frames since the last exact query | path-dependent |
| [72:70] | epoch tag: 1 + (frame epoch mod 7) at the last touch | path-dependent |

{#tab-observer} LiquidLightObserver16 payload

The N3a field takes the values 0 SLEEP, 1 PHASE_TRACK, 2 DELTA_OBSERVE, 3 DISCONTINUITY ({{n3a}}). It adds zero bytes to the record.

The 63 audited bits are a pure function of the current Layer-2 state and the pixel address ({{audit}}). The path-dependent bits and the N3a field depend on the order of events and are excluded from the isolation audit.

The epoch tag of an observed record is in the range 1 to 7. The vacuum record is the only record with epoch tag 0, so it means exactly one thing: this observer has not been observed. An observer that observed radiance 0 with no dependency, went back to SLEEP, and has every other field at zero still differs from the vacuum record in its epoch tag. An implementation MUST NOT write the vacuum record for an observed pixel.

The dependency cell and the caustic sector mask are the compact dependency footprint of the observer. The dependency cell names the one coarse cell the query read outside the observer's own column. The sector mask names the plate sectors the query read through refraction. Dependencies inside the observer's own column and its direct plate texel are determined by the address and are not stored.

## LiquidLightCell32 {#cell32}

One Layer-2 transport operator, 32 bytes, 8 lanes (two paired 16-byte particles). Fields are aligned to lanes so a query extracts each field with one shift and one mask.

| Lane | Mantissa bits | Field |
|---|---|---|
| 0 | [7:0] | alpha: mean coverage of the cell footprint, 0..255 |
| 0 | [15:8] | tau_r: optical depth toward the observer, Q3.5 log2 units, 255 opaque |
| 0 | [22:16] | amp: coverage inside the conic, 0..127 |
| 1 | [7:0] | tau_g |
| 1 | [15:8] | tau_b |
| 1 | [22:16] | var: microfacet variance, 0 flat facet, 127 isotropic |
| 2 | [7:0] | eta: refractive deflection gain |
| 2 | [15:8] | sigma: scattering weight |
| 2 | [19:16] | lens: radial deflection shift of a resolved droplet (0 none) |
| 2 | [22:20] | count class: 0, 1, 2-3, 4-15, 16-255, 256-4095, 4096-65535, more |
| 3 | [7:0], [15:8] | nu, nv: mean surface normal, lateral components, int8 |
| 3 | [20:16] | Le_r: emission, 5 bits |
| 3 | [22:21] | epoch[1:0] |
| 4 | [7:0], [15:8] | conic a, b (int8) |
| 4 | [20:16] | Le_g |
| 4 | [22:21] | epoch[3:2] |
| 5 | [7:0], [15:8] | conic c, d (int8) |
| 5 | [20:16] | Le_b |
| 5 | [22:21] | epoch[5:4] |
| 6 | [7:0], [15:8] | conic e, f (int8) |
| 6 | [22:16] | epoch[12:6] |
| 7 | [3:0] | reserved, zero |
| 7 | [5:4] | closure regime |
| 7 | [22:6] | CRC-17 |

{#tab-cell} LiquidLightCell32 lane layout

The closure regime occupies the same two-bit position as the N3a field of an observer: 0 VACUUM (no matter, skipped), 1 SOFT (consolidated moments), 2 CONIC (one resolved entity), 3 SOLID (consolidated and fully covered). The viewer-facing normal component is not stored; a query derives it from nu and nv through a table.

The operator covers the terms a low-order transport needs: directional transmittance (tau toward the observer; the light direction is carried by the caustic plate), a reflection lobe (interface reflectance from the normal, lobe width from var), a refraction lobe (eta, lens), a scattering lobe (sigma), surface-normal moments (nu, nv, var), emission (Le), and a monotonic epoch. The epoch is the frame epoch mod 8192 of the last content change. It moves only when content moves, so a cell whose recomputed content equals its stored content keeps every bit, and its readers stay asleep.

## LiquidLightPlate16 {#plate16}

One caustic-plate texel, 16 bytes, the carrier codec of {{observer16}}.

| Lane | Mantissa bits | Field |
|---|---|---|
| 0 | [11:0] | E_r XOR E0_r: irradiance, Q4.8 |
| 0 | [19:12] | dE_r: change in the texel's last epoch, int8 |
| 0 | [22:20] | epoch[2:0] |
| 1 | [11:0], [19:12], [22:20] | E_g XOR E0_g, dE_g, epoch[5:3] |
| 2 | [11:0], [19:12], [22:20] | E_b XOR E0_b, dE_b, epoch[8:6] |
| 3 | [3:0] | epoch[12:9] |
| 3 | [5:4] | delta class: 0 STATIC, 1 SMOOTH, 2 SHOCK |
| 3 | [22:6] | CRC-17 |

{#tab-plate} LiquidLightPlate16 lane layout

Irradiance is stored XOR the base irradiance E0 of the reference surface, so a vacuum texel reads as base irradiance. The delta class is SMOOTH when every channel changed by at most 8 quanta in the texel's last epoch and SHOCK otherwise.

## LiquidLightFrameHeader {#frameheader}

One per display opportunity, 128 bytes.

| Offset | Bytes | Field |
|---|---|---|
| 0 | 4 | magic "LLF0" = 0x30464C4C |
| 4 | 2 | version = 0 |
| 6 | 2 | header_bytes = 128 |
| 8 | 4 | width in device pixels |
| 12 | 4 | height in device pixels |
| 16 | 1 | cell_shift |
| 17 | 1 | lattice_bits Lu |
| 18 | 1 | slab_bits = 3 |
| 19 | 1 | plate_bits Lp |
| 20 | 1 | step_budget K = 12 |
| 21 | 1 | flags: 0x01 STEP_EXACT, 0x02 ANCHOR, 0x04 REWOUND |
| 22 | 2 | max_steps: largest step count of any query in the frame |
| 24 | 8 | frame_epoch: signed reversible display clock |
| 32 | 8 | world_tick |
| 40 | 16 | n3a_count[4]: observers per N3a state after the frame |
| 56 | 4 | woken: observers touched by a query or a track advance |
| 60 | 4 | patch_observers: N2 tuples recorded for observers |
| 64 | 4 | patch_cells |
| 68 | 4 | patch_plate |
| 72 | 16 | sum_obs: additive seal sum of the observer lattice |
| 88 | 16 | sum_cell |
| 104 | 16 | sum_plate |
| 120 | 8 | chain: SipHash chain over all prior frame headers |

{#tab-header} LiquidLightFrameHeader

The chain field of frame e is the low 64 bits of SipHash-2-4-128, under the public key "liquidlight.chn0", of the 128 header bytes of frame e taken with bytes [120, 128) still holding the chain value of frame e - 1. Two cores that execute the same schedule produce equal chain values if and only if every header field, including the three seal sums, is equal at every frame.

## IMP-9 Envelope {#envelope}

The 224-byte envelope is a 64-byte header of four carriers followed by a 160-byte frame. The layout is that of the softspace IMP-9 envelope of [SOFTSPACE-04].

| Offset | Bytes | Field |
|---|---|---|
| 0 | 16 | carrier 0: sealed bytes (64 bits) |
| 16 | 16 | carrier 1: frame epoch (64 bits, two's complement) |
| 32 | 16 | carrier 2: low 64 bits of the 128-bit header tag |
| 48 | 16 | carrier 3: high 64 bits of the header tag |
| 64 | 4 | magic "HWMO" = 0x4F4D5748 |
| 68 | 4 | SL(2, F_65521) step state: q, p (16 bits each) |
| 72 | 8 | frame epoch |
| 80 | 32 | dk_chain |
| 112 | 32 | prev_hash |
| 144 | 32 | world_root |
| 176 | 32 | payload_merkle16 |
| 208 | 16 | siphash128 over envelope bytes [64, 208) |

{#tab-envelope} 224-byte envelope

Header carriers use the codec of {{carrier}} with the two-bit field set to 2 and payload bits [72:64] holding the domain bytes 0x4C, 0x4C, 0x51, 0x30. {{seal}} defines every field.

# Layer 1: World Cavity {#layer1}

Layer 1 holds entities and the exact accumulators they deposit into. Its internal record layouts are not wire formats. This section fixes the behavior a conforming Layer 1 MUST have, because Layers 2 and 3 depend on it.

## Reversible Integer Step {#world-step}

An entity has a position and a velocity in Q8 device pixels (X right, Y up, Z away from the observer), a dormant register, two orientation phases on the integer phase lattice Z_M with M = 1,474,560,000 [SOFTSPACE-04], a tumble rate, a radius in Q4 device pixels, a kind, a material, and a state (bonded, ballistic, landed).

One tick of a ballistic entity is

    v_y <- v_y - g;   position <- position + v;   tilt <- (tilt + omega) mod M

followed by the landing test. When the new height is below the rest height h of the entity, the step sets pen = h - y, y = h, moves the velocity into the dormant register, stores (0, pen, 0) in the velocity register, marks the entity landed, and records the tick. The step erases no value, because the impact velocity and the penetration depth stay in the record. The inverse tick restores them exactly and then applies

    tilt <- (tilt - omega) mod M;   position <- position - v;   v_y <- v_y + g

Every operation is integer addition modulo a fixed modulus, so the step is a bijection on entity state and its inverse needs zero bytes of history. A bonded ripple entity moves on the phase lattice: its height is base + A (sin(phi + theta) - sin(theta)) with phi advanced by M / 8 per tick, so eight ticks return every ripple entity to its base position bit for bit.

Inputs that cross the boundary cut between frames (a ripple toggle, a fracture impulse, a launch, an added entity, a direct cell deposit, a scene build) are boundary events. The core logs each event with its tick. A rewind undoes events in last-in first-out order between inverse ticks, including events that no frame has absorbed yet. The reference core holds 4,096 events since the last anchor. An implementation MUST refuse a boundary event that does not fit in its log before any state changes, so that a full log never weakens the rewind; the next anchor empties the log.

A client that owns a reversible world of its own (an external solver that already keeps its history) uses the exchange form of the cell deposit. An exchange changes the accumulators exactly as a deposit does and is not logged, so the number of exchanges is unbounded. The rewind contract moves to the client: before it asks the core to undo a frame or to unfold, it applies the opposite exchange for every exchange it made after the state it returns to. The core then restores Layers 2 and 3 by XOR history, and the verification of {{anchor}} (project the accumulators, compare with the cells) checks that the client kept its side: an outstanding exchange is reported as a Layer-2 mismatch.

## Projection onto the Observer Lattice {#projection}

The reference camera is orthographic with pitch theta. With c = cos(theta) and s = sin(theta) in Q14, an entity at (X, Y, Z) has lattice coordinates

    u = X;   v = v0 - floor((Y c + Z s) / 2^14);   w = floor((-Y s + Z c) / 2^14)

and occupies depth slab clamp(floor((w - w_min) / slab_thickness), 0, 7). A disc of radius r with unit normal n projects to an ellipse with conjugate semi-axes p1 and p2. A point x is inside when

    ((x - e) x p2)^2 + (p1 x (x - e))^2 <= (p1 x p2)^2

where e is the projected centre and a x b is the 2D cross product. A sphere projects to a circle. An entity whose radius is below 0.75 device pixels is drawn with radius 0.75 and coverage amp = 127 r^2 / 0.75^2, so it always covers at least one pixel centre and its optical mass is preserved.

For every fine cell that the footprint overlaps, the core counts the pixel centres inside the footprint with the exact test above and derives the conic of the whole entity in that cell's normalized pixel coordinates

    Q(x, y) = a x^2 + b x y + c y^2 + B (d x + e y) + B^2 f,   inside when Q <= 0

with x = 2 i - (B - 1) for pixel column i of a B-pixel cell, and coefficients scaled to 8 bits by one common power of two. An entity deposits into exactly one slab per column, so one column never counts an entity twice.

## Exact Additive Accumulators {#accumulators}

Each fine cell owns 28 accumulators of 32 bits: piece count n, coverage area, two first moments of coverage, three area-weighted normal components, area-weighted material sums (optical depth per channel, eta, sigma, variance, emission per channel), the lens shift, the conic coverage, the six conic coefficients, and four independent-cover moments. Each plate texel owns four: shadow optical depth per channel and focused flux.

A deposit adds a contribution to every accumulator and a removal subtracts the same contribution. Addition is modulo 2^32, so the accumulator vector of a cell is an element of the abelian group (Z / 2^32)^28:

- deposits compose in any order and any grouping to identical bits (associative and commutative);
- every deposit has an exact inverse;
- the contribution of an entity is a pure function of its state, so remove(state) after add(state) restores every accumulator bit.

The step of {{world-step}} removes an entity's contribution, advances the entity, and adds the new contribution. The inverse step does the same with the inverse advance. Layer 1 as a whole is therefore a history-free bijection (proved from the group axioms; measured in {{measured}}).

The reference core treats an accumulator above 2^30 as outside its validity range and counts the event on the first ledger.

## Independent-Cover Moments {#independent-cover}

Let piece i cover a fraction f_i of a cell's footprint with transmittance t_i per channel, including its interface loss. If the pieces are placed independently, the expected transmittance of the cell and the expected clear fraction are

    T = prod_i (1 - f_i (1 - t_i));      1 - alpha = prod_i (1 - f_i)

Both products are sums in the log domain. A deposit adds

    lam_c += -log2(1 - f_i (1 - t_i,c));      kap += -log2(1 - f_i)

in fixed point with 8,192 units per octave. The two limits are the familiar ones: small pieces give the Poisson cover T = exp(-sum f_i (1 - t_i)), and pieces that each fill the cell give layered transmission T = prod t_i. The interface loss of a facet is its reflectance at its normal. The interface loss of a sphere is the mean over its disc, 22/255, because the grazing term (1 - cos)^5 integrates to 2 B(2, 6) = 1/21 over the disc.

## Caustic Plate Deposits {#plate-deposits}

The key light is directional. An entity at height Y casts onto the reference surface at the point displaced by Y (k_x, k_z), where k_x and k_z are the horizontal components of the light direction per unit descent. Plate coordinates are the device-pixel coordinates of the surface point, so the direct plate texel of pixel (x, y) is (floor(x 2^Lp / W), floor(y 2^Lp / H)).

A deposit adds the entity's shadow optical depth to every texel whose centre lies inside the cast ellipse. A droplet also adds focused flux, nine times its focus gain, to the texels inside the inner third of the cast ellipse: the light it intercepts lands on one ninth of the shadow area. A cast footprint smaller than one texel deposits its area fraction into the texel at its centre.

# Layer 2: Associative Observation Field {#layer2}

## Lattice and Skilling Hilbert Addressing {#lattice}

Let b = 2^cell_shift, U = ceil(W / b), V = ceil(H / b), and Lu = max(4, ceil(log2(max(U, V)))). The field has levels 0 through Lu. Level l has

    U_l = ((U - 1) >> (Lu - l)) + 1 columns,   V_l likewise,   S_l = 8 slabs for l >= 3 and 2^l slabs for l < 3

The parent of cell (l, u, v, s) is (l - 1, u >> 1, v >> 1, s') with s' = s when l >= 4 and s' = s >> 1 otherwise. Levels 0 through 3 form an octree. From level 3 down to the fine level each cell has four lateral children in its own slab.

Every cell is named by a Skilling 3D Hilbert key [SKILLING2004]:

    key(l, u, v, s) = H_l(u, v, w_l),   w_l = s << (l - 3) for l >= 3,   w_l = s for l < 3

where H_l is the Skilling transform with l bits per axis. For l >= 3 the triple (u, v, w_l) is the corner of the cell nearest the observer in the octree of side 2^l, so the keys of this slab-quantized hierarchy are ordinary Hilbert keys and

    key(parent) = key(child) >> 3

holds at every level (proved from the prefix property of the transform; measured on 44,000 coordinates). The cell identifier is (l << 40) | key. An implementation MAY store cells in any order. The seal ({{seal}}), N2 tuples, and dependency footprints MUST name cells by identifier. The dependency cell of an observer is the 12-bit key of a level-4 cell.

## Associative Optical Transport Algebra {#algebra}

Three maps define the field.

1. The accumulator group A = (Z / 2^32)^28 of {{accumulators}} with componentwise addition. This is where composition over disjoint and overlapping matter is exactly associative, commutative, and invertible.

2. The projection pi from A to LiquidLightCell32. It is a fixed integer function:
   - n <= 0 or zero area gives VACUUM, the all-vacuum record.
   - n = 1 gives CONIC: the conic coefficients, amp, the lens shift, the material, and the normal of the single piece. The edge of the entity is exact at pixel precision.
   - n >= 2 gives SOFT, or SOLID when coverage is complete: alpha = round(255 (1 - 2^-kap)), mean transmittance T_c = 2^-lam_c, and tau_c chosen so that (1 - alpha) + alpha 2^(-tau_c / 32) equals T_c. The coverage gradient comes from the first moments and reproduces a sloped edge inside the cell. The normal is the area-weighted mean, and var adds the spread 1 - |sum a n|^2 / (sum a)^2 of the normals to the mean intrinsic variance [TOKSVIG2005].

3. The fold phi from the children of a cell to the cell. Mean transmittance is linear under lateral union, so the parent keeps the arithmetic mean of the mean transmittance of its four lateral positions, where two slabs at one lateral position compose by product. Coverage folds the same way. Material, normal, variance, and emission are coverage-weighted means, and the coverage gradient is the difference of the left and right (top and bottom) halves.

The stored hierarchy is canonical: every stored cell at the fine level equals pi of its accumulators, and every stored cell above it equals phi of its stored children. A change propagates upward only while it changes bits. When the recomputed content of a parent equals its stored content, the parent keeps its epoch and every bit, propagation stops, and no reader of that parent wakes.

Along the observer ray, transport composes front to back by the over operator [PORTERDUFF1984]: radiance adds the product of accumulated transmittance and the cell's response, and transmittance multiplies. The operator is associative in exact arithmetic. The query evaluates it in one canonical order, slab 0 to slab 7, so its fixed-point result is unique.

The two regimes answer the two cases of matter. A shard that spans many pixels sits alone in the cells it crosses, each cell is CONIC, and its refractive boundary is sharp. Droplets below a pixel share cells, the cells are SOFT, and their transmittance, deflection, and normal variance are integrated inside the operator.

## Caustic Plate Projection {#plate-projection}

A texel with shadow accumulators tl_c and flux accumulator F has irradiance

    E_c = min(4095, floor(E0_c X(floor(tl_c / 256)) / 2^16) + floor(E0_c F / 2^12))

where X(i) = round(65535 2^(-i/32)) for 0 < i < 255, X(0) = 65536, and X(255) = 0. A texel whose three E values equal its stored values keeps every bit. Otherwise the texel stores the new values, the per-channel change clamped to int8, the frame epoch, and its delta class.

# Layer 3: Display Observer Lattice {#layer3}

## Bounded K-Step Query {#query}

The query of pixel (x, y) is a pure integer function of the pixel address, the frame constants, the fine cells of the pixel's own column, one level-4 cell, and at most three plate texels. It returns the 63 audited bits of {{observer16}}. An implementation MUST produce the bits that the reference text native/liquidlight_query.h produces; {{reference-query}} summarizes it.

For slab s = 0 to 7 the query reads the fine cell of its column (one step each) and skips it when the regime is VACUUM or the coverage at this pixel is zero. Coverage is 255 for SOLID, the sign test of the conic times amp for CONIC, and alpha plus the gradient term for SOFT. For a covered cell the query:

- derives the local normal (the mean normal, plus the conic gradient shifted by lens for a resolved droplet) and the viewer-facing component from a table;
- adds the surface response times accumulated transmittance times coverage to the radiance: interface reflectance (a Schlick term [SCHLICK1994]) times environment radiance plus the key-light lobe whose width follows var, a scattering term weighted by sigma, and emission;
- multiplies the transmittance by (1 - coverage) + coverage 2^(-tau / 32), with the interface loss applied at the pixel for CONIC cells and carried inside tau for consolidated cells;
- accumulates the refractive deflection coverage eta (nu, nv) / 2^13 in Q4 device pixels.

The loop ends early when the transmittance of all three channels is zero.

When any covered cell had a nonzero sigma, the query reads the level-4 ancestor of the first such cell (one step) and adds its consolidated scattering and emission, weighted by the transmittance and coverage at that cell. That cell is the observer's dependency cell.

When transmittance remains, the query reads the caustic plate. With zero deflection it reads the direct texel once. With nonzero deflection, clamped to the frame bound, it reads one texel per channel at the pixel displaced by the deflection times the channel's dispersion gain (three steps), and sets the sector bit of each texel read in the caustic sector mask. The radiance adds transmittance times surface albedo times irradiance, and the 4-bit floor sensitivity per channel is ceil(15 k / 65535) for k = transmittance times albedo.

The step count is at most 8 + 1 + 3 = 12 for every pixel and every field state.

## N3a Four-State Wake Transitions {#n3a}

| Value | State | Meaning |
|---|---|---|
| 0 | SLEEP | Every record the observer reads is unchanged since its last exact query. Zero reads, zero writes. |
| 1 | PHASE_TRACK | Only the direct plate texel changed, smoothly. The observer advances its radiance in registers and reads one texel. |
| 2 | DELTA_OBSERVE | A dependency changed. The observer ran one bounded K-step query. |
| 3 | DISCONTINUITY | The query crossed a resolved edge or a refraction, the radiance stepped by 96 quanta or more, or the observer had never been observed. History is reset. |

{#tab-n3a} N3a states

In each frame an observer has a set of wake causes: CELL (a cell of its column changed inside its support), DEP (its dependency cell changed), PSMOOTH (its direct plate texel changed with class SMOOTH), PSHOCK (a plate texel it reads changed with class SHOCK, or changed at all for a texel read through refraction), STALE (never observed, or revealed by the visible rectangle), SETTLE (it leaves PHASE_TRACK).

```ascii-art
                       cause set = {PSMOOTH}, mask = 0, age < 3,
                       all channels below 1023
            +-----------------------------------------------+
            |                                               v
       +---------+                                 +----------------+
  +--->| 0 SLEEP |                                 | 1 PHASE_TRACK  |--+
  |    +---------+                                 +----------------+  |
  |      |    ^                                       |    ^   same    |
  |      |    | no cause                 no cause:    |    +-----------+
  |      |    +--------------+           SETTLE       |     condition
  |      | any other         |           (exact       |
  |      | cause set         |            query)      | any other
  |      v                   |                        v cause set
  |    +----------------------------------------------------+
  |    | exact query: 2 DELTA_OBSERVE or 3 DISCONTINUITY    |<--+ any
  |    +----------------------------------------------------+---+ cause
  |                          | no cause
  +--------------------------+
```

The transition rules are:

1. An observer with an empty cause set and state DELTA_OBSERVE or DISCONTINUITY becomes SLEEP. An observer with an empty cause set and state SLEEP is not touched.
2. An observer with an empty cause set and state PHASE_TRACK receives the cause SETTLE and runs one exact query. It becomes SLEEP in the following frame. A tracked value is therefore never left in a sleeping observer.
3. An observer whose cause set is exactly {PSMOOTH}, whose sector mask is zero, whose age is below 3, and whose three radiance channels are below 1023 becomes PHASE_TRACK. For each channel it adds sign(dE) floor((4 k |dE| + 7) / 15) to its radiance, where dE is the change field of its direct texel and k its floor sensitivity, clamps to [0, 1023], and increments age. It reads one record.
4. Every other woken observer runs the exact query. Its state is DISCONTINUITY when the query crossed a CONIC cell, read the plate through refraction, changed any channel by 96 or more, or found the observer in vacuum. Otherwise it is DELTA_OBSERVE. Age returns to zero and entropy records the bit length of the largest channel change.

The radiance of a PHASE_TRACK observer differs from the exact query by a bounded residual. Radiance is linear in irradiance with coefficient k / 2^14 per quantum, the stored k is within 1/15 of the true coefficient, a SMOOTH change is at most 8 quanta per channel, and an exact query runs at age 3 at the latest. The stated residual bound is 16 radiance quanta of 1023. An implementation MUST demote an observer to the exact query whenever rule 3 does not hold.

## Wake Resolution and Reverse-Projected Caustic Footprints {#wake}

Wake resolution maps changed Layer-2 records to the observers that read them. It runs once per frame after projection and fold, and it never visits an observer outside a changed footprint.

Primary. When a fine cell changes, the observers of its b x b block whose coverage is nonzero in the old record or in the new record receive CELL. An observer with zero coverage in both does not read any other field of that cell, so it is not woken. A moving shard wakes the pixels of its old and new footprints and no others.

Dependency. When a level-4 cell changes, its key enters the frame's changed-key set, and the occupied columns of its block are flagged. An observer in a flagged column receives DEP when its dependency cell is valid and its stored key is in the set.

Caustic, direct. When a plate texel changes, the device pixels whose direct texel it is form a rectangle that is computed by inverting the pixel-to-texel map. That rectangle is the reverse projection of the texel. Observers in the rectangle receive PSMOOTH or PSHOCK by the texel's class. An observer drops the cause when its sector mask is nonzero (it reads displaced texels, not the direct one) or its floor sensitivity is zero (no light from the surface reaches it).

Caustic, refracted. Deflection is bounded by the frame constant defl_max, so an observer's displaced taps land within a fixed reach of its own position. For each changed plate tile of 16 x 16 texels, refractive columns inside the tile's device rectangle dilated by that reach are flagged, and the sector of the changed texel enters the frame's dirty-sector mask. An observer in a flagged column receives PSHOCK when its sector mask intersects the dirty-sector mask.

The first three rules are exact: an observer is woken if and only if a record it reads changed. The fourth is conservative within one sector. All four rules are sound, which means that no observer whose query result would change is left asleep. The isolation audit checks soundness on every audited frame, and the fraction of exact queries whose audited bits changed measures tightness.

## Audited Fields and the Isolation Audit {#audit}

After any frame, for every observer outside a held region:

- state SLEEP, DELTA_OBSERVE, or DISCONTINUITY: the 63 audited bits equal the query of the current field, bit for bit;
- state PHASE_TRACK: the dependency cell, its valid bit, the sector mask, and the floor sensitivity equal the query, and each radiance channel is within the residual bound of {{n3a}}.

The isolation audit recomputes the query for every pixel and counts the observers that violate these statements (state_mismatch). A conforming implementation has state_mismatch = 0 on every frame. The audit is the statement that incremental observation equals full recomputation, and it is falsifiable: suppressing the wake of one frame makes the count nonzero ({{measured}}).

# Display-Cadence Presentation Contract {#presentation}

A liquidlight driver is the single owner of presentation for one display surface. It MUST satisfy the following.

1. One address per device pixel. The surface is W x H device pixels and the lattice is W x H observers. Display memory pixel (x, y) receives the radiance of observer y * W + x and of no other observer. The driver MUST NOT scale, resample, or blend between the lattice and display memory. On the web the drawing-buffer size MUST equal the lattice size; the driver obtains it from the device-pixel content box [RESIZE-OBSERVER] and checks it against the size the context reports.

2. At most one present per display opportunity. Every write to display memory MUST happen inside the frame callback of a display opportunity ([HTML] requestAnimationFrame on the web). Input handlers, timers, worker replies, network replies, and resize notifications MUST NOT write display memory. They record state and request a frame. The count of writes outside the callback is zero.

3. One frame, one protocol run. Inside the callback the driver runs: world step and field update, wake resolution, observation of the active list, frame end with seal commit, then one write of the frame's dirty rectangle. A frame with zero active observers writes nothing.

4. Demand-driven cadence. When no input is pending and the last frame had zero active observers, the driver stops requesting display opportunities. A static surface costs zero work per refresh and its pixels persist in display memory.

5. Full camera plane, visible addresses. The camera plane is the full edge-to-edge surface, including the area behind translucent or floating browser chrome, so the scene does not move or rescale when chrome appears or collapses. The driver tracks the rectangle of device-pixel addresses that is visible and passes it to the core. Observers outside the rectangle keep their addresses and are held; they are observed when the rectangle next covers them. The reference core holds whole b x b cells.

6. Deferred resize. A change of surface size is applied at the next display opportunity: the driver creates a lattice of the new size and every observer runs one exact query.

7. Persistence. The complete state of a surface is the core's linear memory. A driver MAY store it and restore it later. A restored surface MUST pass the seal audit of {{seal}} before its first present. The present buffer is a function of the observer lattice alone: pixel a shows the display encoding of the radiance of observer a, and a vacuum observer shows nothing. A driver MUST derive the present buffer of a restored surface from the accepted observers and MUST NOT present stored display bytes.

A host that changes what an observer would read without changing a Layer-2 record (a camera change, a presentation change, an external query backend that published new values) holds the affected observers: it names the whole lattice or a device-pixel rectangle, and each held observer runs one exact query at the next frame. A held observer whose audited bits do not change is not presented.

Deployment follows from the contract. On the web, the driver is one ESM module that binds the 0-import wasm core to one canvas. On a native display it binds the same core, or a GPU query backend, to the scanout surface. Under this model the driver presents, each application feeds Layer 1 through an adapter, and application code writes no pixel. The four interactive instruments of the reference ecosystem already route presentation through one host display object with a request, cancel, and read interface, and the aperture reference from Release 86 moved its first draw from load time into the scheduled frame and gave each pixel a permanent address; the contract above states those invariants for any surface.

# N2 Involutory Rewind {#rewind}

## N2 Tuples and the Frame Record {#tuples}

Every mutation of a record is recorded as one N2 XOR tuple:

```ascii-art
  +----------------------+----------------------------------------+
  | head (32 bits)       | x = old XOR new                        |
  | slab[31:30] idx[29:0]| 4 lanes (observer, texel) or 8 (cell)  |
  +----------------------+----------------------------------------+
    slab: 0 observer lattice, 1 cell slab, 2 caustic plate
    idx : pixel address, cell storage index, or texel index
```

XOR on a record is its own inverse, so applying the tuples of a frame to the state after the frame gives the state before it, and applying them again gives the state after it. A record changes at most once per frame: accumulators absorb every deposit of the frame's world ticks and each dirty cell or texel is projected once, which is the coalescing step of boundary-cut fanout reduction [SOFTSPACE-04].

The frame record of one display opportunity holds the tuples of that frame together with the frame header and the envelope that were current before it, the world tick before it, the tick count of the frame, and the event-log mark.

## Step-Exact Ring and Per-Slot XOR Blocks {#ring}

History has two tiers and a fixed memory ceiling.

The ring holds the frame records of the most recent frames in a byte budget chosen at initialization. Undoing the newest ring frame applies its tuples, restores the previous header and envelope, and steps Layer 1 back with the inverse tick of {{world-step}}. This is step-exact rewind.

When the ring is full, the oldest frame record is folded: each of its tuples is XORed into a per-slot XOR block. XOR deltas of one slot compose, (a XOR b) XOR (b XOR c) = a XOR c, so a block holds the delta from the anchor to the state at the fold boundary for every slot it covers. A block covers 4,096 carriers (64 KiB) and is allocated on first touch from a pool managed by a coalescing interval free list. A frame larger than the whole ring folds as it is written. The blocks can never exceed the bytes of the three slabs.

Unfolding to the anchor undoes every ring frame in reverse, XORs every block into its slab, returns every block to the pool, restores the anchor's header and envelope, and steps Layer 1 back to the anchor tick. After a full unfold the pool has zero blocks in use and one free interval.

The two tiers give two guarantees, stated separately:

- step-exact depth: the number of frames currently in the ring; each can be undone alone;
- full unwind: always available back to the anchor, whatever the number of frames, under the fixed ceiling.

A rewind keeps presentation consistent with the lattice. For each observer it restores, the core rewrites that pixel of the present buffer from the restored record, and it reports the bounding rectangle of the pixels whose bytes changed; the driver writes that rectangle at the next display opportunity under rule 2 of {{presentation}}. A rewind that returns an observer to the vacuum record holds its column again, so the observer is observed when the visible rectangle next covers it.

## Anchor and Exactness {#anchor}

An anchor is declared when no observer is awake and no accumulator is pending. It discards history, clears the event log, sets the ANCHOR flag, and reseals. The state at initialization (every record vacuum) is the first anchor.

After an unfold to an anchor, every observer, cell, and texel, the frame header, and the envelope equal their values at the anchor bit for bit (restore_abs_err = 0.0), every accumulator and every entity equal their values at the anchor, and replaying the same inputs reproduces the same chain values. Two independent mechanisms meet at that state: Layers 2 and 3 arrive by XOR history, and Layer 1 arrives by inverse dynamics. Projecting the restored accumulators and comparing with the restored cells checks one against the other.

# IMP-9 Incremental Vault Seal {#seal}

## Position-Bound Tags and Additive Sums {#tags}

The core derives five subkeys from a 128-bit seal key with SipHash-2-4-128 [SIPHASH] over an 8-byte label and the 8-byte domain "LLQ00": one per slab, one for the envelope header, one for the envelope frame.

Each 16-byte carrier C at position i of a slab contributes the tag

    T_i = SipHash-2-4-128(K_slab, LE64(i) || C)

The position of an observer is its pixel address. The positions of the two carriers of a cell are 2 id and 2 id + 1 for the cell identifier id of {{lattice}}, so a cell is bound to its level and Hilbert key. The position of a texel is its index. Each slab keeps the sum of its tags modulo 2^128.

When a carrier changes, the core subtracts its old tag and adds its new tag. A frame that changes k carriers moves the sums with 2 k tag evaluations. The domain is bound through the subkeys and the epoch through the envelope, as in the softspace reference substrate, so advancing the epoch does not touch unchanged carriers and the commit is O(changed).

## Envelope {#envelope-fields}

At the end of each frame the core rebuilds the 224-byte envelope of {{envelope}}:

- the header tag is SipHash-2-4-128 under the header subkey of total sum || sealed bytes || frame epoch || domain, where total sum is the sum of the three slab sums modulo 2^128;
- the four header carriers hold sealed bytes, frame epoch, and the two halves of the header tag;
- world_root is SHA-256 [RFC6234] of "liquidlight.world.v0" padded to 24 bytes, the lattice shape, and the three slab sums;
- payload_merkle16 is the 16-shard Merkle-SHA256 root, in the construction of [SOFTSPACE-04], over the 64 header bytes followed by the 128 frame-header bytes;
- prev_hash is SHA-256 of the previous 160-byte frame, and dk_chain is SHA-256 of "DKCH" followed by the previous dk_chain;
- the step state (q, p) advances by the SL(2, F_65521) matrix [[2, 1], [1, 1]];
- siphash128 is SipHash-2-4-128 under the frame subkey of envelope bytes [64, 208).

The envelope depends on the three sums and the frame header, never on the lattice size, so its cost is constant. An undo restores the previous envelope from the frame record, bit for bit.

## Verification Levels {#verification-levels}

A relying party has four checks, from cheapest to strongest.

1. Record parity. Shell and CRC-17 of one record, O(1). The fail-closed read of an observer returns zero radiance and a zero state when this check fails.
2. Envelope check. Recompute the header carriers, world_root, payload_merkle16, and siphash128 from the running sums and the frame header and compare with the stored envelope, O(1).
3. Seal audit. Recompute the three sums from every carrier and run the envelope check, O(lattice).
4. Isolation audit ({{audit}}) and Layer-2 check (every stored cell equals pi or phi of its inputs), O(lattice).

Record parity detects every single-bit and double-bit alteration of a record without a key. It does not detect a valid record moved to another address. The seal audit does, because tags are position-bound.

# Wire Format and Verification Procedure {#wire-format}

The records of {{layouts}} and the N2 tuples of {{tuples}} are the wire format between a core and a replica of its three slabs. A frame travels as the tuples of that frame followed by the new 128-byte frame header and the new 224-byte envelope. The receiver holds the seal key, applies the tuples, moves its three sums by the old and new tags of each touched carrier, and accepts the frame only when the envelope check holds against its own sums and the chain field continues its previous chain value. This is serialize-once boundary-cut fanout [SOFTSPACE-04] applied to observers: one frame delta serves every replica of the surface.

A state descriptor accompanies receipts and checkpoints. It is deterministic CBOR [RFC8949] in the conventions of [SOFTSPACE-04], with schema identifier "aquarius.liquidlight.v0". The schema below is written in CDDL [RFC8610]:

```cddl
LiquidLightStateDescriptor = {
  1 => tstr,                  ; "aquarius.liquidlight.v0"
  2 => "proved" / "measured" / "simulated", ; provenance_tag
  3 => uint,                  ; width in device pixels
  4 => uint,                  ; height in device pixels
  5 => uint .le 5,            ; cell_shift (3..5)
  6 => uint .le 12,           ; lattice_bits Lu
  7 => uint .le 11,           ; plate_bits Lp
  8 => uint,                  ; step_budget K (12)
  9 => int,                   ; frame_epoch (signed display clock)
  10 => uint,                 ; world_tick
  11 => [4*4 uint],           ; observers per N3a state
  12 => bstr .size 16,        ; sum_obs (128-bit little-endian)
  13 => bstr .size 16,        ; sum_cell
  14 => bstr .size 16,        ; sum_plate
  15 => bstr .size 8,         ; frame header chain value
  16 => bstr .size 224,       ; IMP-9 envelope
  ? 17 => LiquidLightLedgers,
  ? 18 => LiquidLightAuditReceipt
}

LiquidLightLedgers = {
  1 => uint,                  ; ledger 1: logical world entities
  2 => uint,                  ; ledger 1: entities moving in the last step
  3 => uint,                  ; ledger 2: resident bytes, observers
  4 => uint,                  ; ledger 2: resident bytes, cells
  5 => uint,                  ; ledger 2: resident bytes, caustic plate
  6 => uint,                  ; ledger 2: resident bytes, accumulators
  7 => uint,                  ; ledger 2: resident bytes, entities
  8 => uint,                  ; ledger 2: resident bytes, ring + blocks
  9 => uint,                  ; ledger 3: observers woken, last frame
  10 => uint,                 ; ledger 3: Layer-2 records read
  11 => uint .le 12,          ; ledger 3: largest step count
  ? 12 => float64,            ; ledger 4: ns per active observer, p50
  ? 13 => tstr                ; ledger 4: hardware and timed region
}

LiquidLightAuditReceipt = {
  1 => uint,                  ; state_mismatch (MUST be 0)
  2 => uint,                  ; PHASE_TRACK residual violations (0)
  3 => uint,                  ; layer-2 mismatches (MUST be 0)
  4 => uint,                  ; parity errors (MUST be 0)
  5 => bool,                  ; seal audit holds (true)
  6 => float64,               ; restore_abs_err (0.0 after unfold)
  7 => uint,                  ; leaked XOR blocks after unfold (0)
  8 => uint,                  ; free-list fragments after unfold (1)
  9 => [2*2 uint]             ; single-bit alterations detected, tested
}
```

Before a runtime presents from a received frame, a restored surface, or a checkpoint, the relying party MUST execute the checks below and stop on the first state_mismatch.

- Check the shell and CRC-17 of every record it will read.
- Check the envelope against its running sums and frame header.
- For a restored surface or a checkpoint, run the seal audit over every carrier.
- Confirm that the frame epoch and the chain value continue the previous frame, or that the ANCHOR flag is set.
- Confirm max_steps <= 12 in the frame header.
- When an audit receipt is present, confirm state_mismatch = 0, zero residual violations, zero Layer-2 mismatches, zero parity errors, zero leaked blocks, and one free-list fragment.

The reference core implements the records, the tuples, the frame record, the envelope, and every check above. It does not contain a CBOR encoder; the receipts of this document are JSON with the same field meanings.

# Measured Evidence: the Glass-Shatter Proof Benchmark {#measured}

<!-- MEASURED:BEGIN -->
Every number in this section was measured on one machine (provenance tag: measured). The benchmark numbers are those of the certified run and are copied from receipts/LIQUIDLIGHT-M6-RECEIPT.json; the backend documents of that run are stored beside it with their SHA-256 digests. One table adds the flatness numbers of the two earlier, superseded runs. The consolidation study and the driver verification have their own receipts, named in their sections.

The host is an Apple M6 (Mac18,5) with 12 logical CPUs and 16 GiB of unified memory on OS version 27.0. The run lasted from 2026-12-19T00:44:24Z to 2026-12-19T01:11:27Z (UTC). Other sessions ran on the host during the whole run and were left running, and the 1-minute load average at the start of the four backend legs was 17.52, 17.42, 21.83, 20.14. The native compiler is Apple LLVM 21.0.0 (clang-2100.5.3.3), the wasm32 runtime is node v26.15.0 (V8 14.6.202.34-node.58), and the GPU path is Metal 4 (MTL4CommandQueue, MTL4CommandBuffer, MTL4ArgumentTable, MTL4Compiler).

## Experiment and Criteria {#experiment}

The Glass-Shatter experiment is a fixed script. It builds a glass of water from N bonded fragments on the reference surface under one directional light, observes the cold frame, holds 3 still frames, runs 8 frames of a calm ripple, declares the intact anchor, releases every bond with one impulse, and runs 16 shatter frames of 2 world ticks each. It then undoes one frame, unfolds to the intact anchor, verifies, and replays the shatter four more times from the same anchor. Negative controls run last. The entity counts are 100, 1,000, 10,000, 100,000, 1,000,000 on lattices of 1170x2532 and 3840x2160 device pixels; cells are 16 x 16 pixels, the plate is 2^10 x 2^10 texels, the ring holds 64 MiB.

The timed region of Stage 2 is one batch of 4,096 active observers: query, observer commit, N2 tuple, and two seal tags. The 16 shatter frames run five times from the same intact anchor (first pass and four replays); each batch of 4,096 active observers keeps the minimum of its five timings; percentiles are over batches. The criteria were fixed in the benchmark source before any run on these lattices:

- C1: the largest step count of any query in any frame is at most 12.
- C2: the full-recompute audit of every audited frame finds 0 state_mismatch observers, 0 Layer 2 mismatches, and 0 PHASE_TRACK residuals above 16 quanta.
- C3: Stage 2 p50 per active observer: largest over smallest across the five entity counts at most 1.60, and absolute log-log slope against the entity count at most 0.05.
- C4: Stage 2 p95 largest over smallest at most 2.00 and p99 largest over smallest at most 3.00.
- C5: the per-entity reference (sum over entities, per pixel) has log-log slope at least 0.80 on the same scenes.
- C6: the still scene has more than 95% of observers in SLEEP on every still frame.
- C7: unfold to the intact anchor: 0 bytes differ, restore_abs_err 0, 0 parity errors, 0 leaked blocks, 1 free-list fragment, seal audit true, 128 of 128 single-bit observer changes refused.
- C8: each of the five negative controls is reported with a count above 0.

## Stage 1: Equilibrium {#stage1}

| Lattice | Entities | Still sleep ratio | Ripple sleep ratio (min) | Cold frame ms | Cold ns per observer | Still frame us | PHASE_TRACK advances / max residual |
|---|---|---|---|---|---|---|---|
| 1170x2532 | 100 | 1.0000 | 0.9891 | 153.6 | 44.4 | 8 | 30 / 1 |
| 1170x2532 | 1,000 | 1.0000 | 0.9857 | 151.0 | 45.4 | 8 | 413 / 2 |
| 1170x2532 | 10,000 | 1.0000 | 0.9827 | 189.9 | 62.5 | 9 | 2523 / 3 |
| 1170x2532 | 100,000 | 1.0000 | 0.9810 | 177.7 | 49.8 | 10 | 909 / 3 |
| 1170x2532 | 1,000,000 | 1.0000 | 0.9851 | 148.3 | 47.1 | 8 | 29 / 3 |
| 3840x2160 | 100 | 1.0000 | 0.9900 | 408.1 | 43.0 | 8 | 170 / 2 |
| 3840x2160 | 1,000 | 1.0000 | 0.9861 | 432.6 | 45.4 | 9 | 1444 / 3 |
| 3840x2160 | 10,000 | 1.0000 | 0.9833 | 548.9 | 58.4 | 10 | 9179 / 4 |
| 3840x2160 | 100,000 | 1.0000 | 0.9815 | 890.2 | 86.4 | 8 | 7685 / 4 |
| 3840x2160 | 1,000,000 | 1.0000 | 0.9852 | 740.3 | 76.4 | 13 | 20 / 2 |

{#tab-stage1} Stage 1 on cpu-c11-O3

On a still frame zero observers wake, zero records are read, and the frame costs the fixed bookkeeping shown in the seventh column. The calm ripple changes the caustic plate inside the glass: the woken observers are those whose plate texels changed, and the lowest sleep ratio of any ripple frame is 0.9810.

## Stage 2: Fracture Ramp {#stage2}

| Backend | Lattice | Entities | p50 ns | p95 ns | p99 ns |
|---|---|---|---|---|---|
| cpu-c11-O3 | 1170x2532 | 100 | 63.7 | 76.9 | 95.5 |
| cpu-c11-O3 | 1170x2532 | 1,000 | 72.0 | 104.2 | 143.3 |
| cpu-c11-O3 | 1170x2532 | 10,000 | 87.4 | 128.2 | 155.8 |
| cpu-c11-O3 | 1170x2532 | 100,000 | 91.8 | 108.2 | 116.0 |
| cpu-c11-O3 | 1170x2532 | 1,000,000 | 93.5 | 107.9 | 114.5 |
| cpu-c11-O3 | 3840x2160 | 100 | 59.8 | 76.4 | 94.5 |
| cpu-c11-O3 | 3840x2160 | 1,000 | 64.9 | 82.8 | 93.0 |
| cpu-c11-O3 | 3840x2160 | 10,000 | 75.2 | 95.5 | 104.2 |
| cpu-c11-O3 | 3840x2160 | 100,000 | 87.9 | 107.2 | 122.1 |
| cpu-c11-O3 | 3840x2160 | 1,000,000 | 95.9 | 113.8 | 125.2 |
| wasm32-simd128 | 1170x2532 | 100 | 90.8 | 131.2 | 154.5 |
| wasm32-simd128 | 1170x2532 | 1,000 | 97.5 | 130.4 | 152.0 |
| wasm32-simd128 | 1170x2532 | 10,000 | 99.8 | 123.9 | 141.5 |
| wasm32-simd128 | 1170x2532 | 100,000 | 112.9 | 135.0 | 155.4 |
| wasm32-simd128 | 1170x2532 | 1,000,000 | 115.3 | 140.0 | 161.4 |
| wasm32-simd128 | 3840x2160 | 100 | 74.2 | 91.8 | 111.3 |
| wasm32-simd128 | 3840x2160 | 1,000 | 80.9 | 99.7 | 109.4 |
| wasm32-simd128 | 3840x2160 | 10,000 | 92.5 | 114.0 | 122.6 |
| wasm32-simd128 | 3840x2160 | 100,000 | 102.9 | 122.0 | 127.8 |
| wasm32-simd128 | 3840x2160 | 1,000,000 | 112.0 | 128.2 | 133.6 |
| metal4-gpu-query+c11-commit | 1170x2532 | 100 | 66.9 | 71.3 | 152.7 |
| metal4-gpu-query+c11-commit | 1170x2532 | 1,000 | 68.6 | 76.2 | 109.1 |
| metal4-gpu-query+c11-commit | 1170x2532 | 10,000 | 69.8 | 77.4 | 154.8 |
| metal4-gpu-query+c11-commit | 1170x2532 | 100,000 | 70.3 | 76.9 | 113.5 |
| metal4-gpu-query+c11-commit | 1170x2532 | 1,000,000 | 71.5 | 97.2 | 134.0 |
| metal4-gpu-query+c11-commit | 3840x2160 | 100 | 64.0 | 69.1 | 93.0 |
| metal4-gpu-query+c11-commit | 3840x2160 | 1,000 | 68.1 | 71.8 | 78.6 |
| metal4-gpu-query+c11-commit | 3840x2160 | 10,000 | 70.3 | 74.0 | 87.2 |
| metal4-gpu-query+c11-commit | 3840x2160 | 100,000 | 74.2 | 98.4 | 109.9 |
| metal4-gpu-query+c11-commit | 3840x2160 | 1,000,000 | 71.5 | 83.0 | 109.6 |
| cpu-c11-O0 | 1170x2532 | 100 | 439.2 | 505.4 | 599.9 |
| cpu-c11-O0 | 1170x2532 | 10,000 | 512.5 | 610.8 | 656.5 |
| cpu-c11-O0 | 3840x2160 | 100 | 433.8 | 505.1 | 576.7 |
| cpu-c11-O0 | 3840x2160 | 10,000 | 482.7 | 569.3 | 604.7 |

{#tab-stage2} Stage 2 latency per active observer, best of five passes

| Backend | Lattice | p50 max/min | p50 slope | p95 max/min | p99 max/min | Reference slope | False among C1 to C8 |
|---|---|---|---|---|---|---|---|
| cpu-c11-O3 | 1170x2532 | 1.467 | +0.0439 | 1.667 | 1.632 | 1.046 | none |
| cpu-c11-O3 | 3840x2160 | 1.604 | +0.0542 | 1.489 | 1.347 | 1.051 | C3 |
| wasm32-simd128 | 1170x2532 | 1.269 | +0.0270 | 1.130 | 1.141 | 0.959 | none |
| wasm32-simd128 | 3840x2160 | 1.510 | +0.0462 | 1.397 | 1.221 | 0.958 | none |
| metal4-gpu-query+c11-commit | 1170x2532 | 1.069 | +0.0069 | 1.363 | 1.419 | 0.998 | none |
| metal4-gpu-query+c11-commit | 3840x2160 | 1.160 | +0.0134 | 1.424 | 1.397 | 0.997 | none |
| cpu-c11-O0 | 1170x2532 | 1.167 | +0.0335 | 1.209 | 1.094 | 1.104 | none |
| cpu-c11-O0 | 3840x2160 | 1.113 | +0.0232 | 1.127 | 1.049 | 1.157 | none |

{#tab-criteria} Stage 2 criteria as measured

Criteria that are false in this run: C3 on cpu-c11-O3 at 3840x2160.

| Backend | Lattice | Run 1 | Run 2 | Certified run |
|---|---|---|---|---|
| cpu-c11-O3 | 1170x2532 | +0.0493, 1.522, true | +0.0451, 1.462, true | +0.0439, 1.467, true |
| cpu-c11-O3 | 3840x2160 | +0.0448, 1.500, true | +0.0532, 1.583, false | +0.0542, 1.604, false |
| wasm32-simd128 | 1170x2532 | +0.0436, 1.467, true | +0.0280, 1.311, true | +0.0270, 1.269, true |
| wasm32-simd128 | 3840x2160 | +0.0418, 1.428, true | +0.0481, 1.535, true | +0.0462, 1.510, true |
| metal4-gpu-query+c11-commit | 1170x2532 | +0.0171, 1.177, true | +0.0003, 1.059, true | +0.0069, 1.069, true |
| metal4-gpu-query+c11-commit | 3840x2160 | +0.0018, 1.322, true | +0.0060, 1.058, true | +0.0134, 1.160, true |
| cpu-c11-O0 | 1170x2532 | +0.0458, 1.235, true | +0.0550, 1.288, false | +0.0335, 1.167, true |
| cpu-c11-O0 | 3840x2160 | +0.0227, 1.110, true | +0.0280, 1.137, true | +0.0232, 1.113, true |

{#tab-c3-runs} Criterion C3 across the runs of this workspace: p50 slope, p50 max/min, C3

The certified lattices were measured 3 times. The earlier runs were superseded because the core changed after them; the changes lie outside the timed region. Between runs on this shared host the slope of one cell moves by up to 0.0215. C3 took both values across the runs on: cpu-c11-O3 at 3840x2160; cpu-c11-O0 at 1170x2532. The certified run misses C3 on: cpu-c11-O3 at 3840x2160 (false in 2 of 3 runs, slope 0.0448 to 0.0542). That is a miss of the registered criterion. The thresholds and the statistic were not changed after the first run.

| Lattice | Entities | Active peak | Active fraction peak | Mean steps | Max steps | Changed fraction | World, fold, wake ms per frame | Per-entity reference us per pixel |
|---|---|---|---|---|---|---|---|---|
| 1170x2532 | 100 | 313,392 | 0.106 | 10.86 | 12 | 0.889 | 7.1 | 1.0 |
| 1170x2532 | 1,000 | 457,489 | 0.154 | 10.98 | 12 | 0.970 | 14.4 | 11.7 |
| 1170x2532 | 10,000 | 598,796 | 0.202 | 11.45 | 12 | 0.993 | 27.0 | 113.4 |
| 1170x2532 | 100,000 | 737,221 | 0.249 | 11.58 | 12 | 0.975 | 60.7 | 987.4 |
| 1170x2532 | 1,000,000 | 759,650 | 0.256 | 11.42 | 12 | 0.928 | 412.4 | 15394.5 |
| 3840x2160 | 100 | 1,018,901 | 0.123 | 10.83 | 12 | 0.895 | 16.2 | 1.0 |
| 3840x2160 | 1,000 | 1,505,817 | 0.182 | 10.84 | 12 | 0.968 | 30.6 | 8.8 |
| 3840x2160 | 10,000 | 1,914,456 | 0.231 | 11.25 | 12 | 0.988 | 58.5 | 93.0 |
| 3840x2160 | 100,000 | 2,336,274 | 0.282 | 11.53 | 12 | 0.988 | 124.6 | 1428.8 |
| 3840x2160 | 1,000,000 | 2,716,713 | 0.328 | 11.51 | 12 | 0.945 | 610.7 | 13146.0 |

{#tab-stage2-work} Stage 2 observer work and the cost outside the observer on cpu-c11-O3

Three statements follow from these tables, and they are separate claims.

- Structure. The largest number of records read by any query in any frame of any run is 12. The bound of 12 does not depend on the entity count.
- Time per active observer. The measured p50 rises by the ratio in {{tab-criteria}} across four decades of entity count. The per-entity reference on the same scenes has a log-log slope of 0.958 to 1.051 on the five-point ramps.
- Cost outside the observer. The world step, the fold, and wake resolution scale with the number of moving entities and run on one core inside the frame in the reference core. At 1,000,000 entities they take 412 and 611 ms per frame on the two lattices, which is longer than one display interval at 60 Hz (16.7 ms). That cost belongs to ledgers 1 and 2 of {{separation}} and is reported in its own column.

Where the rise is, and what is not known. The Metal backend runs the query on the GPU and commits with the same C11 code as the other backends. Its p50 ratio is 1.069 and 1.160, against 1.467 and 1.604 for cpu-c11-O3. The commit, the N2 tuple, and the seal tags are therefore close to flat in the entity count, and most of the rise of the C11 and wasm32 numbers lies in the CPU execution of the query inside a frame. This revision does not identify the mechanism further.

| Lattice | Entities | Resolved-edge pixel ns | Consolidated pixel ns | Empty pixel ns | Mean steps in the frames |
|---|---|---|---|---|---|
| 1170x2532 | 100 | 24.9 | 23.7 | 10.0 | 10.86 |
| 1170x2532 | 1,000,000 | 79.7 | 40.8 | 13.2 | 11.42 |
| 3840x2160 | 100 | 21.7 | 22.2 | 10.1 | 10.83 |
| 3840x2160 | 1,000,000 | 70.3 | 34.0 | 11.3 | 11.51 |

{#tab-pure-query} The query alone in a repeated loop (minimum over batches) at both ends of the ramp, cpu-c11-O3

Read against the frame numbers: the consolidated-pixel query costs 23.7 and 22.2 ns at 100 entities and 40.8 and 34.0 ns at 1,000,000 in this loop, and the resolved-edge query costs 24.9 and 21.7 ns and 79.7 and 70.3 ns. The loop repeats the same pixels, so it measures arithmetic with warm caches; inside a frame each pixel is queried once. A second test, three alternating pairs of two cell storage orders (slab-major and column-major), left the p50 at 1,000,000 entities unchanged.

## Stage 3: Rewind and Integrity {#stage3}

| Lattice | Entities | Frames unwound | Bytes differing | restore_abs_err | Leaked slots | Parity errors | Unfold ms |
|---|---|---|---|---|---|---|---|
| 1170x2532 | 100 | 15 of 15 | 0 | 0 | 0 | 0 | 39 |
| 1170x2532 | 1,000 | 15 of 15 | 0 | 0 | 0 | 0 | 88 |
| 1170x2532 | 10,000 | 15 of 15 | 0 | 0 | 0 | 0 | 286 |
| 1170x2532 | 100,000 | 15 of 15 | 0 | 0 | 0 | 0 | 726 |
| 1170x2532 | 1,000,000 | 15 of 15 | 0 | 0 | 0 | 0 | 6855 |
| 3840x2160 | 100 | 15 of 15 | 0 | 0 | 0 | 0 | 71 |
| 3840x2160 | 1,000 | 15 of 15 | 0 | 0 | 0 | 0 | 132 |
| 3840x2160 | 10,000 | 15 of 15 | 0 | 0 | 0 | 0 | 378 |
| 3840x2160 | 100,000 | 15 of 15 | 0 | 0 | 0 | 0 | 1180 |
| 3840x2160 | 1,000,000 | 15 of 15 | 0 | 0 | 0 | 0 | 8190 |

{#tab-stage3} Stage 3 rewind on cpu-c11-O3

| Lattice | Entities | Observer bits refused | Envelope bits detected | Replay chain | Negative controls |
|---|---|---|---|---|---|
| 1170x2532 | 100 | 128/128 | 1792/1792 | 64/64 | 54,759, 1, 1, 1, 1 |
| 1170x2532 | 1,000 | 128/128 | 1792/1792 | 64/64 | 75,865, 1, 1, 1, 1 |
| 1170x2532 | 10,000 | 128/128 | 1792/1792 | 64/64 | 67,166, 1, 1, 1, 1 |
| 1170x2532 | 100,000 | 128/128 | 1792/1792 | 64/64 | 77,001, 1, 1, 1, 1 |
| 1170x2532 | 1,000,000 | 128/128 | 1792/1792 | 64/64 | 45,791, 1, 1, 1, 1 |
| 3840x2160 | 100 | 128/128 | 1792/1792 | 64/64 | 235,303, 1, 1, 1, 1 |
| 3840x2160 | 1,000 | 128/128 | 1792/1792 | 64/64 | 318,776, 1, 1, 1, 1 |
| 3840x2160 | 10,000 | 128/128 | 1792/1792 | 64/64 | 268,225, 1, 1, 1, 1 |
| 3840x2160 | 100,000 | 128/128 | 1792/1792 | 64/64 | 239,724, 1, 1, 1, 1 |
| 3840x2160 | 1,000,000 | 128/128 | 1792/1792 | 64/64 | 303,156, 1, 1, 1, 1 |

{#tab-stage3-integrity} Stage 3 integrity on cpu-c11-O3; the controls are wake, fold, leak, parity, restore

Over the 34 runs of all backends, the sum of bytes that differ after the unfold and of restore_abs_err is 0: the observers, cells, texels, accumulators, entities, frame header, and envelope are compared with their values at the intact anchor byte for byte. Each negative control alters one mechanism on purpose (a suppressed wake, a skipped fold, a block kept allocated, one flipped record bit). Every control reported a count above zero in every run: true. A control that reports zero would mean the check cannot fail.

## Four Ledgers at One Scale {#ledgers-measured}

| Ledger | Measured at 3840x2160 with 1,000,000 entities on cpu-c11-O3 |
|---|---|
| 1. Logical world entities | 1,000,000 entities (600,000 shards, 400,000 droplets); 143,382,603 deposit updates in 16 frames |
| 2. Resident slab bytes | observers 132,710,400, cells 11,082,784, plate 16,777,216 (display-bounded: 19.36 bytes per observer); accumulators 45,807,616; entities 64,001,024; ring 67,108,864; XOR blocks peak 139,460,608 |
| 3. Observer work | 8,294,400 observers; 24,503,056 active in 16 frames; 279,085,415 query steps; mean 11.51 and max 12 steps per query |
| 4. Physical throughput | p50 95.9 ns per active observer; world, fold and wake 611 ms per frame; unfold 8190 ms; seal commit 9578 ns |

{#tab-ledgers-measured} The four ledgers of one run, kept separate

## Parity Across Backends {#parity}

| Compared with cpu-c11-O3 | Runs | Result slots | Slots that differ | Equal |
|---|---|---|---|---|
| cpu-c11-O0 | 4 | 548 | 0 | true |
| wasm32-simd128 | 10 | 1,370 | 0 | true |
| metal4-gpu-query+c11-commit | 10 | 1,370 | 0 | true |

{#tab-parity} Bit-exact parity of the experiment

A result slot is an integer that does not depend on timing: counts, step totals, audit results, rewind checks, and the SipHash chain over every frame header, which binds the three slab sums. The Metal backend ran 171,792 dispatches on the Metal 4 path. Each of its 270 audited frames was audited on the GPU and on the CPU, and 0 frames gave a different verdict.

## Consolidation Error Against a Per-Entity Reference {#accuracy}

A cell that holds several entities stores the moments of their independent cover, so the value a pixel reads is prefiltered at the cell pitch. The study in receipts/LIQUIDLIGHT-ACCURACY.json compares the 8-bit transmittance of the query with a reference that composes every entity covering the pixel centre. It reports two quantities on the 1170x2532 lattice: the difference per pixel, which includes the spatial detail a prefiltered cell does not carry, and the difference of the means over one cell, which is the quantity the closure estimates. Errors are fractions of full scale.

| Entities | Debris pixels | Per-pixel mean abs | Per-pixel signed | Per-pixel p95 | Cells | Cell-mean abs | Cell-mean signed | Intact per-pixel mean abs | Intact per-pixel signed |
|---|---|---|---|---|---|---|---|---|---|
| 100 | 4,096 | 0.0278 | +0.0116 | 0.1490 | 256 | 0.0130 | +0.0103 | 0.0609 | +0.0113 |
| 1,000 | 4,096 | 0.0541 | +0.0093 | 0.2000 | 256 | 0.0116 | +0.0071 | 0.0995 | -0.0026 |
| 10,000 | 4,096 | 0.0759 | -0.0002 | 0.2392 | 256 | 0.0067 | -0.0003 | 0.0983 | +0.0039 |
| 100,000 | 4,096 | 0.0949 | -0.0086 | 0.2784 | 256 | 0.0092 | -0.0052 | 0.0812 | +0.0012 |
| 1,000,000 | 2,500 | 0.1200 | +0.0381 | 0.3490 | 62 | 0.0332 | +0.0315 | 0.0793 | +0.0538 |

{#tab-accuracy} Consolidation error; the first column group is the debris after 16 shatter frames

The per-pixel difference is a fidelity limit of this revision: inside a cell that holds several entities the query does not resolve one entity's edge. A single entity in a cell keeps a pixel-exact edge through the CONIC regime.

## Driver Verification {#driver-evidence}

tests/verify_driver.mjs replaces the browser with a recording host and runs the driver against the wasm32 core. It ran 132 checks with 0 failed. No browser and no physical display took part.

Every statement of this paragraph is one or more of those checks. In the event-storm run 468 notifications (input, viewport, scroll, resize, timers, worker replies) fired between frames and the count of writes to display memory outside a frame callback was 0; the driver presented 34 times in 43 frames, at most once per display opportunity. A rewind through the driver unwound 40 frames and returned display memory byte for byte. With floating chrome over the lower rows, the held observers were written zero times while hidden and the surface equalled the unobstructed one after the reveal. A stored surface of 780x1688 device pixels (133,890,048 bytes) restored with one write and zero observers woken, and 96 of 96 single-bit changes to a stored lattice were refused.

## Targets Not Met and Limits of the Evidence {#misses}

- Not met, stage 2: bounded O(1) per-active-observer latency independent of N. The measured values are cpu-c11-O3 1170x2532 p50 63.7/72.0/87.4/91.8/93.5 ns, ratio 1.467, slope 0.0439; cpu-c11-O3 3840x2160 p50 59.8/64.9/75.2/87.9/95.9 ns, ratio 1.604, slope 0.0542; wasm32-simd128 1170x2532 p50 90.8/97.5/99.8/112.9/115.3 ns, ratio 1.269, slope 0.0270; wasm32-simd128 3840x2160 p50 74.2/80.9/92.5/102.9/112.0 ns, ratio 1.510, slope 0.0462; metal4-gpu-query+c11-commit 1170x2532 p50 66.9/68.6/69.8/70.3/71.5 ns, ratio 1.069, slope 0.0069; metal4-gpu-query+c11-commit 3840x2160 p50 64.0/68.1/70.3/74.2/71.5 ns, ratio 1.160, slope 0.0134. The step count is at most 12 for every query at every entity count (structural); the measured time per active observer rises by the ratio shown across four decades of entity count, against a log-log slope of 0.96 to 1.05 for the per-entity reference.
- Not met, 224-byte seal commit in 333 ns (charter figure). The measured values are 6968.8 ns to 13927.2 ns per commit on -O3, wasm32 and Metal runs. The timed rebuild of the envelope runs 48 SHA-256 compressions in portable C (46 in the 16-leaf Merkle tree, 2 for the world root) and two SipHash-2-4-128 evaluations; a commit that advances the frame adds 4 more compressions (previous-frame hash and key chain). It runs once per frame and its cost does not depend on lattice size or entity count.
- Criterion C3 is false on cpu-c11-O3 at 3840x2160.
- One machine. Timings come from a shared host and carry its noise; counts, steps, audits, and chain values do not.
- The reference world is one scene family. The bound on steps is structural; the timings are those of this scene.
- The driver was verified in a recording host under node. No browser and no physical display took part.
<!-- MEASURED:END -->

# Implementation Status {#implementation-status}

This section records the status of known implementations at the time of posting, in accordance with [RFC7942].

- liquidlight reference core (native/liquidlight_core.c, native/liquidlight_core.h, native/liquidlight_query.h; strict ISO C11, zero external dependencies, zero floating-point operations): implements every layout, the three layers, the wake transitions, the rewind, the seal, and every verification level of this document. It compiles with zero warnings under -O3 -std=c11 -Wall -Wextra -Werror -ffp-contract=off.
- wasm32 core (wasm/liquidlight_core.wasm): the same source compiled with --target=wasm32 -O3 -msimd128 -mbulk-memory -fno-builtin -nostdlib; zero imports.
- Metal backend (native/liquidlight_metal.mm): compiles the text of the query at run time and runs it on the GPU through the Metal 4 command model, with the classic command queue as a recorded fallback. The core commits the samples and audits them.
- Verification suite (tests/test_core.c) and the benchmark hosts (tests/bench_glass_shatter.c, tests/bench_glass_shatter_wasm.mjs): produce the evidence of {{measured}}.
- Browser driver (driver/liquidlight-driver.mjs) with its verification (tests/verify_driver.mjs): implements the presentation contract of {{presentation}} over the wasm32 core. The verification replaces the browser with a recording host; no browser and no physical display took part ({{driver-evidence}}).
- Adapter modules (driver/adapters/): integration code for the reference instruments and sites. Their status, including which integration points were checked against source, is recorded in spec/ROLLOUT-MATRIX.md.
- Accuracy study (tests/accuracy_study.c): measures the consolidation error of {{accuracy}}.
- Exploration runner (tests/plato_liquidlight_explore.c): proposes candidate laws of the state machine from seeded families and checks each one in a cavity that must unfold to its snapshot. It found one defect of the unfold, which was corrected before the certified run. Its results are recorded in spec/PLATO-SELF-EXPLORATION-LIQUIDLIGHT.md and are outside the normative text of this document.

Limits of this revision, stated so that no reader has to infer them:

- The camera is orthographic and fixed during a run. A camera change holds every observer for one exact query.
- Depth has 8 slabs. Matter inside one slab of one column composes without order.
- The reference surface is one plane with one directional key light. The caustic plate carries shadow and one focusing term.
- Light that reaches matter is not shadowed by other matter; only the reference surface receives shadows and caustics.
- Refraction displaces the reference surface behind matter. It does not displace other matter.
- A cell that holds several entities stores their mean optical effect, so a pixel inside it reads a value prefiltered at the cell pitch. {{accuracy}} gives the measured difference from a per-entity reference.
- The world step, the fold, and wake resolution run on one core inside the frame. Their cost scales with the number of moving entities ({{stage2}}).
- One anchor exists at a time, so speculative cavities do not nest.
- The boundary event log holds 4,096 events between anchors. A client that needs more uses the exchange form of {{world-step}} and keeps its own history.
- The driver writes one bounding rectangle per frame, which can cover addresses that did not change.
- The wire transport of {{wire-format}} between two processes was not exercised; the frame record and the checks it relies on were.

# Security Considerations {#security}

Integrity has two layers with different reach. The unkeyed CRC-17 detects every single-bit and double-bit alteration of a record and needs no key, so any reader can refuse an altered record before using it. It is linear and public, so it does not stop a deliberate substitution of one valid record for another. The keyed, position-bound additive sums do: replacing, moving, or swapping carriers changes a sum unless the tags collide under a key the altering party does not hold.

An additive sum over a public multiset of tags is only as strong as the secrecy of the key. A surface that runs inside a page shares its memory with that page, so there the seal protects against alteration at rest and in transit, and against a nonconforming_peer that sends frames, and it does not protect against code that runs with the surface's own authority. A deployment that needs the second property keeps the key and the seal audit on the verifying side of the boundary.

A replayed frame fails the chain and epoch check of {{wire-format}}. A frame that claims more than 12 steps fails the header check. A restored surface that fails the seal audit MUST NOT be presented.

The fail-closed read returns zero radiance and a zero state for an altered observer, and the reference core clears its output before it checks, so a caller that ignores the return value presents black, never stale or attacker-chosen radiance.

Wake activity follows what changes on the display. The N3a states and the dirty rectangle of a frame reveal which pixels changed and when. The display itself emits the same information. A deployment that treats the timing of changes as sensitive holds a constant presentation cadence at the driver.

Resource limits are fixed at initialization: the arena, the entity capacity, the ring budget, and the event-log capacity. An input that exceeds one of them is refused with an error code and changes no state. The visible rectangle bounds observation work to visible addresses.

The presentation contract of {{presentation}} is also a safety property: because only the frame callback writes display memory, no input handler, timer, or network reply can show a frame that the seal has not committed.

# IANA Considerations {#iana}

This document has no IANA actions. Registration of a CBOR tag and a media type for "aquarius.liquidlight.v0" descriptors is deferred to a future revision.

# References

## Normative References

[RFC2119]: Bradner, S., "Key words for use in RFCs to Indicate Requirement Levels", BCP 14, RFC 2119, DOI 10.17487/RFC2119, March 1997, <https://www.rfc-editor.org/rfc/rfc2119>.

[RFC6234]: Eastlake 3rd, D. and T. Hansen, "US Secure Hash Algorithms (SHA and SHA-based HMAC and HKDF)", RFC 6234, DOI 10.17487/RFC6234, May 2011, <https://www.rfc-editor.org/rfc/rfc6234>.

[RFC8174]: Leiba, B., "Ambiguity of Uppercase vs Lowercase in RFC 2119 Key Words", BCP 14, RFC 8174, DOI 10.17487/RFC8174, May 2017, <https://www.rfc-editor.org/rfc/rfc8174>.

[RFC8610]: Birkholz, H., Vigano, C., and C. Bormann, "Concise Data Definition Language (CDDL): A Notational Convention to Express Concise Binary Object Representation (CBOR) and JSON Data Structures", RFC 8610, DOI 10.17487/RFC8610, June 2019, <https://www.rfc-editor.org/rfc/rfc8610>.

[RFC8949]: Bormann, C. and P. Hoffman, "Concise Binary Object Representation (CBOR)", STD 94, RFC 8949, DOI 10.17487/RFC8949, December 2020, <https://www.rfc-editor.org/rfc/rfc8949>.

[SIPHASH]: Aumasson, J.-P. and D. J. Bernstein, "SipHash: a fast short-input PRF", Progress in Cryptology, INDOCRYPT 2012, Lecture Notes in Computer Science Vol. 7668, pp. 489-508, 2012.

[SOFTSPACE-04]: lmtlssss, "softspace and softerspace: Boundary-Locked and Nested Reversible State Spaces, Nested softspace Thinking, Pure-softspace Training, Boundary-Cut Fanout, and Verifiable Cavity Memory", Work in Progress, Internet-Draft, draft-lmtlssss-softspace-04, 17 December 2026, <https://datatracker.ietf.org/doc/html/draft-lmtlssss-softspace-04>.

## Informative References

[AQUARIUS-220]: lmtlssss, "aquarius: Exact Reading and Writing in a Closed Circulation (Version 2.2.0)", DOI 10.5281/zenodo.24958314, December 2026, <https://doi.org/10.5281/zenodo.24958314>.

[BENNETT1973]: Bennett, C. H., "Logical Reversibility of Computation", IBM Journal of Research and Development Vol. 17, No. 6, pp. 525-532, November 1973.

[HTML]: WHATWG, "HTML Living Standard", <https://html.spec.whatwg.org/>.

[ISO11898]: International Organization for Standardization, "Road vehicles, Controller area network (CAN), Part 1: Data link layer and physical signalling", ISO 11898-1:2015, December 2015.

[PORTERDUFF1984]: Porter, T. and T. Duff, "Compositing Digital Images", Computer Graphics (SIGGRAPH 84 Proceedings) Vol. 18, No. 3, pp. 253-259, July 1984.

[RESIZE-OBSERVER]: World Wide Web Consortium, "Resize Observer", W3C Working Draft, <https://www.w3.org/TR/resize-observer/>.

[RFC7942]: Sheffer, Y. and A. Farrel, "Improving Awareness of Running Code: The Implementation Status Section", BCP 205, RFC 7942, DOI 10.17487/RFC7942, July 2016, <https://www.rfc-editor.org/rfc/rfc7942>.

[SCHLICK1994]: Schlick, C., "An Inexpensive BRDF Model for Physically-based Rendering", Computer Graphics Forum Vol. 13, No. 3, pp. 233-246, 1994.

[SKILLING2004]: Skilling, J., "Programming the Hilbert Curve", AIP Conference Proceedings Vol. 707, pp. 381-387, 2004.

[TOKSVIG2005]: Toksvig, M., "Mipmapping Normal Maps", Journal of Graphics Tools Vol. 10, No. 3, pp. 65-71, 2005.

# Appendix: Reference Query {#reference-query}

The normative text of the query is native/liquidlight_query.h. It is written in the common subset of ISO C11 and the Metal Shading Language and uses 32-bit integers only. This appendix gives its outline. fl(v, n) is floor(v / 2^n) for either sign.

```c
sample observe(frame fr, cells, plate, hil4, x, y):
  cu = x >> cs;  cv = y >> cs
  xq = 2 (x mod B) - (B - 1);  yq = 2 (y mod B) - (B - 1)
  T[3] = 65535;  L[3] = 0;  du = dv = 0;  steps = 0
  for s in 0..7:                                  # 8 steps
    c = cells[fine(cu, cv, s)];  steps += 1
    if c.regime == VACUUM: continue
    cov = coverage(c, xq, yq)                     # 0..255
    if cov == 0: continue
    n = local normal (lens gradient for a resolved droplet)
    nz = NZ[(nu nu + nv nv) >> 7]
    F = eta ? 10 + ((245 POW5[nz]) >> 8) : 0
    for each channel k:
      sh = (F (env_k + ((key_k lobe) >> 8))) >> 8
         + (sigma (((key_k >> 2) ndl) >> 7)) >> 8 + Le_k 2048
      L[k] += (T[k] ((cov min(sh, 65535)) / 255)) >> 16
      t = EXP2[tau_k];  if c.regime == CONIC: t = (t (255 - F)) / 255
      T[k] = (T[k] (((255 - cov) 65535 + cov t) / 255)) >> 16
    if eta: du += fl(cov eta nu, 13);  dv += fl(cov eta nv, 13)
    if T == 0: break
  if a covered cell had sigma != 0:               # 1 step
    C = cells[level4(cu, cv, slab of the first such cell)]
    L += lobe weight * consolidated scatter and emission of C
    dep = hil4[C];  steps += 1
  if T != 0:
    clamp (du, dv) to +- defl_max
    if du == 0 and dv == 0:                       # 1 step
      E = plate[texel(x, y)] XOR E0;  steps += 1
    else:                                         # 3 steps
      for each channel k:
        (px, py) = (x, y) + fl(fl((du, dv) disp_k, 8), 4)
        E_k = plate[texel(px, py)].E_k XOR E0_k
        mask |= 1 << sector(texel);  steps += 1
    k = (T albedo) / 255;  L += (k E) >> 8
    khat = ceil(15 k / 65535)
  return (min(L >> 6, 1023), dep, mask, khat, steps)
```

# Appendix: Reference Values {#reference-values}

<!-- VALUES:BEGIN -->
An implementation can check itself against the values below. The hash and PRF answers were also computed by independent oracles (SHA-256 by a second library, SipHash-2-4-128 by a second library); tools/verify_vectors.py runs that comparison.

```
sha256 0 e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b785
    2b855
siphash128 0 a3817f04ba25a8e66df67214c7550293
sha256 1 084fed08b978af4d7d196a7446a86b58009e636b611db16211b65a9aadf
    f29c5
siphash128 1 152ed8801e71b0369036fdf752c9822e
sha256 7 ab764db46a4b504f034619a51475e900366a04738693b13a742845930da
    f74e4
siphash128 7 4dc8ec25a19cab4636d44872e4e8d6ff
sha256 8 0865c1be255b33b69c4c1b7df3646cd2b7feab36f595044ab191176f166
    8d9ad
siphash128 8 c38b6777a9d63d87a62e1582170fce58
sha256 15 98b03249d75e642ef41f16fc71486ea85b551fc8c90324be773d396785
    2f790c
siphash128 15 a7a5d0ed3edc27c112b49a5213dcf5ee
sha256 24 73281455a5e6186744d4ddbb1d5a10958c9d8e34f150c9f8912eaa4b8f
    3996ad
siphash128 24 df3a613c85c227567b7bdcd0eb7f1847
sha256 55 e7313d333c272e639f790978283f9eb392e843d0f29b7016828bb1daa4
    aac70b
siphash128 55 f181ab1f639d2579c277f6a415253725
sha256 56 4324d65f3c103567f5589c710bc08f8523f929a9272e3af36fc968e52a
    bc6c27
siphash128 56 bd0566ee17d36b47a7a71188d3769e49
sha256 64 39e3d7b6b5d075d37d053ad89b24b41bef4f3c29760c84447cab3f3be1
    882241
siphash128 64 4c1e0601fbd7edb654065027d246e47e
sha256 144 01a4b7965629e3a2ec0a5abb04e129c54b384c6388666e5c0608a4557
    9a59e18
siphash128 144 868d1c465486b8a449f2fddfb4bdf647
sha256 192 ec6732214091fa8455ee2251fb756475b04ec62610fbceaa64218a11f
    af571cd
siphash128 192 b0c6fe46ff12c1f7c802f0dc94eec18a
sha256 200 2c7e18c942ef065b526a2d4e5546283749cd3ddfb51d8fc71f4271736
    3685f46
siphash128 200 511a87309c0e5105d3e7a542c00efd4e
merkle16 192 3bd659135c470286019c1dd46385ece10c91bf12e8844e702d0602c
    e2d5e3f82
```

Chain values of the experiment (the same on every backend that ran the run):

| Lattice | Entities | Cold frame | Intact anchor | 16 shatter frames |
|---|---|---|---|---|
| 1170x2532 | 100 | a3cf844fd03eb199 | f4d8eda79c108ed4 | d3c4271c847fa30e |
| 1170x2532 | 1,000 | 6d45faf4b24ad9c0 | 2a7131acdc05b1e7 | 6c34e7dbcd7991b0 |
| 1170x2532 | 10,000 | d0520a8a24606dc5 | b67588963e20691c | 43725cfdfce171ce |
| 1170x2532 | 100,000 | 58e507b91b4d6055 | f4f1e47640ac4124 | 54bf0235a974d832 |
| 1170x2532 | 1,000,000 | 1fb1c4d5ccbc0192 | 031b438960de0432 | 26f742b66c5e1bfc |
| 3840x2160 | 100 | ede080b3b1490dd3 | 83430c1a636819c0 | 556ea53a872c6306 |
| 3840x2160 | 1,000 | 0f5cd33772b9f936 | 21a9f17ca7b69aa5 | f83566ddb8fcdc5b |
| 3840x2160 | 10,000 | 9e839369781141a4 | 55e1f96c34863493 | e18dcb0b0c6272cd |
| 3840x2160 | 100,000 | 205a451f9541bbc0 | 307dc4cb36ff0033 | f3c887b5f7813785 |
| 3840x2160 | 1,000,000 | 488fafb8b630ee71 | b533efcf7a804a15 | 570dc26ba25f5e8e |

{#tab-chain} Header chain values (hexadecimal)

The value after the unfold equals the value at the intact anchor in every row: true.
<!-- VALUES:END -->
