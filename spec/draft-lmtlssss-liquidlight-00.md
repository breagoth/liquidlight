---
docname = draft-lmtlssss-liquidlight-00
title = "liquidlight: A Universal Display-Observer Optical Transport Primitive and Reversible Boundary-Cut Presentation Protocol over softspace and softerspace"
abbrev = liquidlight
category = info
submissiontype = IETF
ipr = trust200902
date = 2026-12-19
author = lmtlssss
organization = colony.technology
email = lmtlssss@colony.technology
keywords = liquidlight, softspace, softerspace, display observer lattice, optical transport, associative observation field, Hilbert lattice, reversible computing, N3a wake protocol, N2 involutory rewind, IMP-9 incremental seal, display cadence presentation, CBOR
---

# liquidlight: A Universal Display-Observer Optical Transport Primitive and Reversible Boundary-Cut Presentation Protocol over softspace and softerspace

## Abstract {#abstract}

This document specifies liquidlight, a display-observer optical transport primitive, wire format, and boundary-cut presentation protocol over softspace and softerspace. A conventional graphics pipeline treats the display as a passive canvas that it repaints on every refresh, so frame work follows scene complexity and stationary pixels recompute answers they already hold. liquidlight inverts that relationship: the physical display panel becomes the boundary observer of a reversible computational interior.

A display is a fixed lattice of W x H device pixels, known before the simulation starts: 2,962,440 observers at 1170 x 2532, 8,294,400 at 3840 x 2160, 33,177,600 at 7680 x 4320, and 132,710,400 at 15360 x 8640. liquidlight separates simulation from observation across three bounded layers. Layer 1, the World Cavity, advances matter on its own reversible integer schedule and deposits it into exact additive accumulators. Layer 2, the Associative Observation Field, consolidates any amount of matter into a display-bounded hierarchy of 32-byte LiquidLightCell32 transport operators named by Skilling 3D Hilbert keys, beside a 16-byte LiquidLightPlate16 caustic plate. Layer 3, the Display Observer Lattice, holds one persistent 16-byte LiquidLightObserver16 per device pixel with an inline zero-byte N3a wake state (SLEEP, PHASE_TRACK, DELTA_OBSERVE, DISCONTINUITY).

One observer query reads at most K = 12 Layer-2 records, a structural bound that holds at every world entity count, and an observer whose records are unchanged stays in SLEEP at zero reads and zero writes. Every mutation records a sparse N2 XOR tuple and moves a position-bound 128-bit additive SipHash-2-4-128 sum, every display opportunity commits one 224-byte IMP-9 envelope, and an involutory rewind restores an anchored state bit for bit (restore_abs_err = 0.0). This document specifies the carrier layouts, the fixed-point transport algebra, the wake and reverse-projected caustic invalidation rules, the display-cadence presentation contract for native and web runtimes, the deterministic CBOR schema aquarius.liquidlight.v0, and four-ledger accounting.

In certified Run 3 on Apple M6, the C11 core at -O3 and -O0, a 0-import wasm32-simd128 module, and an Apple Metal 4 query backend agree bit for bit on every compared result slot (1,370 of 1,370 for wasm32-simd128 and for Metal 4, 548 of 548 for -O0), and no query read more than 12 records. Across a 10,000-fold entity ramp (N = 100 to 1,000,000), the median time per active observer rose by 1.069x and 1.160x on Metal 4, 1.269x and 1.510x on wasm32-simd128, and 1.467x and 1.604x on C11 -O3; the last value misses the registered 1.60x flatness criterion and is reported as measured. Unfold to the anchor was exact in 34 of 34 runs, 128 of 128 single-bit observer alterations were refused in every run, and a checker-verified law exploration kept 5,592 of 5,592 speculative cavities exact and retained 53 of 357 candidate laws as empirical survivors.

## 1. Introduction {#introduction}

The companion specification [SOFTSPACE-04] and the closed-circulation results of [AQUARIUS-220] establish how computation evolves inside a fixed boundary cut without erasing interior logical bits. State lives in 16-byte IEEE 754 [IEEE754] normal-shell Pass H carriers, mutable changes ride as sparse N2 XOR overlays, control regimes ride in zero-byte N3a fields, speculative branches execute in isolated N5 cavities, and IMP-9 additive-PRF seals certify integrity in O(changed) work.

At the boundary between a reversible computational vessel and the glass of a display, conventional software still falls back to a one-way broadcast. On every refresh tick the host traverses triangles, particles, voxels, or layout trees, projects them onto the viewport, shades every pixel, and overwrites the framebuffer. That broadcast has three structural defects:

- (1) Per-frame work follows the scene, because as matter grows from tens of rigid objects to a million refractive shards and droplets, frame latency scales with entity count rather than with display size.
- (2) Stationary glass costs power, because unchanged margins, settled typography, and calm surfaces are recomputed and retransmitted on every refresh, spending mobile energy and memory bandwidth to rediscover values the pixel already holds.
- (3) The display boundary erases optical history, because once pixels enter a one-way framebuffer, the optical state detaches from the reversible physics beneath it, so bit-exact visual time reversal falls back to video capture or forward replay.

liquidlight supplies the missing layer across the rim of softspace to the display glass. It installs one persistent optical observer at every physical device pixel and places an associative consolidation field between the world and the screen. The lattice size W x H is fixed before the simulation starts. Table 1 gives the observer counts of four reference panels and the observer reads per second that a full-cadence repaint would perform; both columns are arithmetic, and Section 10 reports measurements on the first two lattices only.

| Panel | Lattice | Hz | Observers | Observer reads per second |
|---|---|---|---|---|
| Mobile | 1170x2532 | 120 | 2,962,440 | 355,492,800 |
| Desktop 4K | 3840x2160 | 144 | 8,294,400 | 1,194,393,600 |
| Studio 8K | 7680x4320 | 120 | 33,177,600 | 3,981,312,000 |
| Reference 16K | 15360x8640 | 250 | 132,710,400 | 33,177,600,000 |

*Table 1: Concurrent Observers per Display Lattice (Computed)*

Fixing the observer count is not sufficient unless each active observer resolves its light query in bounded work. liquidlight sets a hard ceiling of K = 12 Layer-2 record reads per observer query, evaluated in fixed-point integer arithmetic. Every interior step, consolidation, observer update, and rewind is integer arithmetic with zero floating-point operations, so one source text compiled natively at -O3 and -O0, compiled to a 0-import wasm32-simd128 module, and compiled at run time as Metal Shading Language for the GPU query produces equal result slots, including a SipHash chain over every frame header that binds the three slab seal sums.

```ascii-art
+-----------------------------------------------------------------+
| LAYER 1  WORLD CAVITY (reversible integer schedule)             |
|   entities -> exact additive accumulators, (Z/2^32)^28 per cell |
|   matter at rest emits zero deposits                            |
+--------------------------------+--------------------------------+
                                 | sparse deposits, world clock
                                 v
+-----------------------------------------------------------------+
| LAYER 2  ASSOCIATIVE OBSERVATION FIELD (display-bounded)        |
|   LiquidLightCell32: columns x 8 depth slabs, levels 0..Lu,     |
|     named by Skilling 3D Hilbert cell identifiers               |
|   LiquidLightPlate16: 2^Lp x 2^Lp caustic plate, light space    |
+--------------------------------+--------------------------------+
                                 | wake where read bits changed;
                                 | one query reads <= 12 records
                                 v
+-----------------------------------------------------------------+
| LAYER 3  DISPLAY OBSERVER LATTICE (W x H device pixels)         |
|   LiquidLightObserver16 at a = y * W + x, inline N3a state:     |
|   0 SLEEP  1 PHASE_TRACK  2 DELTA_OBSERVE  3 DISCONTINUITY      |
+--------------------------------+--------------------------------+
                                 | frame end: N2 tuples, 128-byte
                                 | header, 224-byte IMP-9 envelope
                                 v
                  at most one present per display opportunity
```

*Figure 1: Three-Layer Display-Observer Optical Transport Architecture*

Sections 3 through 9, Section 12, and Appendix A are normative. Section 10 reports measured evidence and Section 11 records implementation status; neither changes a requirement. The step bound K = 12 is structural. Time per active observer is a Ledger 4 measurement (Section 4), and Section 10 reports it with its misses.

## 2. Conventions and Requirements Language {#conventions}

The key words "MUST", "MUST NOT", "REQUIRED", "SHALL", "SHALL NOT", "SHOULD", "SHOULD NOT", "RECOMMENDED", "NOT RECOMMENDED", "MAY", and "OPTIONAL" in this document are to be interpreted as described in BCP 14 [RFC2119] [RFC8174] when, and only when, they appear in all capitals, as shown here.

All multi-byte integers are little-endian. LE32(v) and LE64(v) denote the 4-byte and 8-byte little-endian encodings of v, and a || b denotes byte concatenation. Bit ranges are written [high:low] with bit 0 the least significant bit. A lane is an unsigned 32-bit integer. Qm.n denotes an unsigned fixed-point value with m integer bits and n fractional bits, and "Qn" alone denotes n fractional bits. The operator fl(v, n) is floor(v / 2^n) for either sign of v, sext8(v) is the two's-complement value of the low 8 bits of v, x mod M is the non-negative remainder, and XOR, AND, <<, and >> act on unsigned integers. Hexadecimal digests print the first byte first, except that the 64-bit chain values of Appendix B print the integer value, most significant digit first.

Provenance tags ("proved", "measured", "simulated") carry the meanings of [SOFTSPACE-04]. A statement tagged "proved" follows from the definitions of this document; a statement tagged "measured" was observed on named hardware or by exhaustive computation and is reproducible from the cited evidence.

## 3. Terminology and System Model {#terminology}

- **Display Observer Lattice:** The W x H device pixels of one display surface. The observer of pixel (x, y) has the permanent address a = y * W + x, counted in physical device pixels and never in CSS pixels or scaled logical units.
- **Display Opportunity:** One presentation slot of the display hardware or host compositor, delivered to software as one frame callback (for example one requestAnimationFrame callback [HTML] or one native display-link callback).
- **Record:** One LiquidLightObserver16, LiquidLightCell32, or LiquidLightPlate16.
- **Carrier:** One 16-byte unit of four lanes. An observer and a texel are one carrier each; a cell is two carriers.
- **Observation Field (Layer 2):** The display-aligned hierarchy of LiquidLightCell32 operators. Its lateral axes are aligned with the observer lattice and its third axis is depth along the observer ray. A fine cell covers b x b device pixels (b = 2^cell_shift, cell_shift in 3..5) and one of 8 depth slabs; a column is the set of 8 fine cells behind one b x b block.
- **Caustic Plate:** A 2^Lp x 2^Lp lattice (plate_bits Lp in 7..11) of LiquidLightPlate16 texels on the reference surface, in light space, holding the irradiance that reaches the surface after shadowing and focusing by the matter above it. The plate is divided into 8 sectors of 4 columns by 2 rows.
- **World Cavity (Layer 1):** The reversible physical or symbolic engine (fracture, fluid, shoreline, fractal, reactive interface tree, or inference sheet) that deposits matter into Layer 2 on its own deterministic schedule.
- **Entity:** One piece of world matter in Layer 1. The reference core defines thin refractive discs (shards), refractive spheres (droplets), and emissive scattering parcels.
- **Boundary Event:** An input that crosses the boundary cut between frames: a ripple toggle, a fracture impulse, a launch, an added entity, a direct cell deposit, or a scene build.
- **Step and Step Budget:** A step is one Layer-2 record read by an observer query. The step budget K = 12 (LL_STEP_BUDGET) is the hard ceiling on the steps of one query.
- **Anchor:** A sealed state declared as the base of rewind history, to which an involutory unfold returns bit for bit (restore_abs_err = 0.0, Section 8.3).
- **Boundary Cut:** The declared interface where observations leave the reversible interior and where gestures, clocks, and visible-rectangle changes enter. liquidlight places the boundary cut at the device pixel lattice and its presentation cadence.
- **Held Observer:** An observer outside the visible rectangle, or inside a rectangle named for re-observation, that keeps its address and runs one exact query when the rectangle next covers it.
- **Relying Party:** A replica, verifier, or display driver that accepts a frame, a checkpoint, or a restored surface only after the checks of Section 9.

Each layer keeps the softspace invariants of [SOFTSPACE-04] that apply to it. Layer 1 is a history-free interior bijection: its inverse step is computed from present state alone, which is logical reversibility in the sense of [BENNETT1973]. Layers 2 and 3 change only through sparse N2 XOR tuples over carriers. All three layers hold their records in Pass H normal-shell carriers with algebraic parity and a single-XOR vacuum involution.

## 4. Four-Ledger Conservation Accounting {#four-ledgers}

Following Section 4 of [SOFTSPACE-04], every liquidlight implementation, benchmark, and receipt MUST report the four ledgers below in separate columns and MUST NOT sum one column into another.

- (1) **Ledger 1, World Entities:** the logical entity count N, the entities that moved in the last world step, the accumulator updates they caused, and the accumulator overflow events. World-step work grows with the number of moving entities, scaling linearly with moving entity count M while Layer-2/Layer-3 queries stay bounded at <= 12 reads per pixel.
- (2) **Ledger 2, Resident Bytes:** the allocated bytes of each slab: observers (16 W H), cells (32 bytes per cell over all levels), caustic plate (16 * 4^Lp), accumulators (112 bytes per fine cell and 16 bytes per texel), entities (64 bytes per entity of capacity), the N2 ring, the peak XOR-block bytes, working maps, the optional RGBA8 present buffer (4 W H), and the arena total. Layer-2 and Layer-3 bytes are functions of W, H, cell_shift, and Lp only and MUST NOT grow with N. Layer-1 bytes grow with N, and high-entropy entity state obeys Shannon source-coding conservation: n independent entities occupy n entity records.
- (3) **Ledger 3, Observer Work:** the observers per N3a state, the observers woken, the Layer-2 records read, the queries, the PHASE_TRACK advances, the observer records read while resolving wake footprints, and the largest step count of any query (max_steps), which MUST satisfy max_steps <= 12. The bound K = 12 applies to this column only.
- (4) **Ledger 4, Physical Timing:** wall-clock latency per active observer (p50, p95, p99 nanoseconds), cold frame time, seal commit time, and presentation cadence on named hardware, each with its timed region stated. Timings are evidence about one machine under one load; they are reported beside the operation counts of Ledger 3 and never replace them. Wall-plug power was not metered for this revision, and no power figure appears in this document.

Table 2 gives the display-bounded bytes (observers, cells, and plate) of the four reference lattices, computed from the layout rule of Section 6.2.1. The two lattices measured in Run 3 report the same values in their Ledger 2 columns (23.025 and 19.359 bytes per observer).

| Lattice | U x V | Lu | Cells | Display-bounded bytes | Bytes per observer |
|---|---|---|---|---|---|
| 1170x2532 | 74x159 | 8 | 126,037 | 68,209,440 | 23.025 |
| 3840x2160 | 240x135 | 8 | 346,337 | 160,570,400 | 19.359 |
| 7680x4320 | 480x270 | 9 | 1,383,137 | 591,879,200 | 17.840 |
| 15360x8640 | 960x540 | 10 | 5,530,337 | 2,317,114,400 | 17.460 |

*Table 2: Display-Bounded Resident Bytes at cell_shift 4 and Lp 10 (Computed)*

Consolidation is lossy, and its loss has its own measurement. A cell that holds several entities stores the moments of their independent cover (Section 6.1.5), so a pixel inside it reads a value prefiltered at the cell pitch; Layer 2 is not lossless source compression of microscopic coordinates. Section 10.7 reports the deviation from a per-entity reference.

## 5. Binary Carrier Layouts and Integrity Primitives {#layouts}

### 5.1. Pass H Normal Shell, Vacuum Involution, and CRC-17 Parity {#carrier-shell}

A record is an array of n lanes, with n = 4 for a 16-byte record and n = 8 for a 32-byte record. Every lane MUST satisfy (lane AND 0xFF800000) = 0x3F800000, which places it inside the IEEE 754 binary32 normal shell [1.0, 2.0) with a 23-bit mantissa field m = lane AND 0x007FFFFF (LL_MANT_MASK) and excludes NaN, infinity, zero, and subnormal encodings. A lane whose top 9 bits differ from 0x3F800000 is altered.

The last lane of every record carries a 17-bit algebraic parity in mantissa bits [22:6]. liquidlight instantiates the "algebraic-parity17" particle integrity class of the softspace v2 packing profile [SOFTSPACE-04] as CRC-17 with the 17-bit generator of [ISO11898] (LL_CRC17_POLY), zero initial value, and zero final XOR, computed bit-serially over the data bits of the record, most significant data bit first. Data bit k of an n-lane record is bit (k mod 23) of lane floor(k / 23), for k = 0 through 23 (n - 1) + 5:

```ascii-art
  g(x) = x^17 + x^16 + x^14 + x^13 + x^11 + x^6 + x^4 + x^3 + x + 1
  (0x1685B: g(x) without its x^17 term)

  r = 0
  for k = 23 * (n - 1) + 5 down to 0:
      d   = bit (k mod 23) of lane floor(k / 23)
      top = (bit 16 of r) XOR d
      r   = (r << 1) AND 0x1FFFF
      if top = 1: r = r XOR 0x1685B
  last lane: m[22:6] = r
```

A 4-lane record has 75 data bits and a 92-bit codeword; an 8-lane record has 167 data bits and a 184-bit codeword. The code has these properties:

- Every alteration of a shell bit fails the shell test (proved).
- g(x) has an even number of terms, so (x + 1) divides g(x), every codeword has even weight, and every alteration of odd Hamming weight inside a codeword yields a nonzero syndrome (proved).
- The multiplicative order of x modulo g(x) is 255, which exceeds both codeword lengths, so every alteration of weight 2 yields a nonzero syndrome (proved).
- Exhaustive enumeration finds zero codewords of weight 4 at length 92 and at length 184 (measured).

Every alteration of Hamming weight 1 through 5 inside the codeword of a record is therefore detected, and the minimum distance of both codes is at least 6.

The vacuum record sets every lane to LL_VACUUM_WORD = 0x3F800000 (+1.0f); its data bits are zero, so its parity is zero and it is a codeword. For any record p, the delta d = p XOR vacuum satisfies p XOR d = vacuum and vacuum XOR d = p, so one XOR maps a record to vacuum and back. An untouched lattice is all vacuum, and an unfold to the first anchor restores vacuum everywhere. The parity is unkeyed and is not position-bound; keyed, position-bound integrity comes from the IMP-9 tags of Section 8.4.

### 5.2. LiquidLightObserver16 (16 Bytes) {#observer16}

One persistent 4-lane record resides at each device pixel address a = y * W + x. Its 73-bit payload P fills the mantissa bits below the inline two-bit N3a field (lane 3 bits [5:4]) and the CRC-17 field (lane 3 bits [22:6]):

```ascii-art
  lane 0   m[22:0] = P[22:0]
  lane 1   m[22:0] = P[45:23]
  lane 2   m[22:0] = P[68:46]
  lane 3   m[3:0]  = P[72:69]   m[5:4] = N3a   m[22:6] = CRC-17

  one lane, bit 31 at the left; the shell is bits [31:23] = 0x07F

   3                   2                   1
   1 0 9 8 7 6 5 4 3 2 1 0 9 8 7 6 5 4 3 2 1 0 9 8 7 6 5 4 3 2 1 0
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |0 0 1 1 1 1 1 1 1|         mantissa field m (23 bits)          |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

| Payload bits | Field | Class |
|---|---|---|
| [9:0] | Radiance R, 10-bit display-referred linear | audited |
| [19:10] | Radiance G | audited |
| [29:20] | Radiance B | audited |
| [41:30] | Dependency cell: 12-bit level-4 Skilling Hilbert key | audited |
| [42] | Dependency cell valid | audited |
| [50:43] | Caustic sector mask: plate sectors read through refraction | audited |
| [62:51] | Floor sensitivity khat, 4 bits per channel: R [54:51], G [58:55], B [62:59] | audited |
| [66:63] | Optical entropy | path-dependent |
| [69:67] | Age: PHASE_TRACK frames since the last exact query | path-dependent |
| [72:70] | Epoch tag: 1 + (frame_epoch mod 7) at the last query or track advance | path-dependent |

*Table 3: LiquidLightObserver16 Payload Fields*

The N3a field takes the values 0 SLEEP, 1 PHASE_TRACK, 2 DELTA_OBSERVE, and 3 DISCONTINUITY (Section 6.3.2) and adds zero bytes to the record. The 63 audited bits P[62:0] are a pure function of the current Layer-2 state and the pixel address (Section 6.3.4). The path-dependent bits and the N3a field depend on the order of events and are excluded from the isolation audit. The optical entropy is 15 after a DISCONTINUITY query, the bit length of the largest channel change (at most 15) after a DELTA_OBSERVE query, and 1 after a PHASE_TRACK advance.

The epoch tag of every observed record lies in 1..7, and the vacuum record is the only record with epoch tag 0, so it means exactly one thing: the observer has not been observed. An observer that observed zero radiance with no dependency still differs from the vacuum record in its epoch tag. An implementation MUST NOT write the vacuum record for an observed pixel.

The dependency cell and the caustic sector mask are the compact dependency footprint of the observer. The dependency cell names the one coarse cell that the query read outside the observer's own column, and the sector mask names the plate sectors that the query read through refraction. The cells of the observer's own column and its direct plate texel follow from the address and are not stored.

### 5.3. LiquidLightCell32 (32 Bytes) {#cell32}

One Layer-2 transport operator occupies 8 lanes, which form two paired carriers (lanes 0..3 and 4..7). Every field is lane-aligned, so a query extracts it with one shift and one mask:

| Lane | Bits | Field | Meaning |
|---|---|---|---|
| 0 | [7:0] | alpha | mean coverage of the cell footprint, 0..255 |
| 0 | [15:8] | tau_r | optical depth toward the observer, Q3.5 log2 units: transmittance 2^(-tau/32), 255 opaque |
| 0 | [22:16] | amp | coverage inside the conic, 0..127 |
| 1 | [7:0] | tau_g | as tau_r |
| 1 | [15:8] | tau_b | as tau_r |
| 1 | [22:16] | var | microfacet variance, 0 flat facet to 127 isotropic |
| 2 | [7:0] | eta | refractive deflection gain |
| 2 | [15:8] | sigma | scattering weight |
| 2 | [19:16] | lens | radial deflection shift of a resolved droplet, 0 none |
| 2 | [22:20] | count class | pieces: 0, 1, 2-3, 4-15, 16-255, 256-4095, 4096-65535, 65536 or more |
| 3 | [7:0], [15:8] | nu, nv | mean surface normal, lateral components, int8 |
| 3 | [20:16] | Le_r | emission, 5 bits |
| 3 | [22:21] | epoch[1:0] |  |
| 4 | [7:0], [15:8] | conic a, b | int8 |
| 4 | [20:16] | Le_g | emission, 5 bits |
| 4 | [22:21] | epoch[3:2] |  |
| 5 | [7:0], [15:8] | conic c, d | int8; SOFT: d is the u coverage gradient |
| 5 | [20:16] | Le_b | emission, 5 bits |
| 5 | [22:21] | epoch[5:4] |  |
| 6 | [7:0], [15:8] | conic e, f | int8; SOFT: e is the v coverage gradient |
| 6 | [22:16] | epoch[12:6] |  |
| 7 | [3:0] | reserved | MUST be 0 |
| 7 | [5:4] | regime | closure regime: 0 VACUUM, 1 SOFT, 2 CONIC, 3 SOLID |
| 7 | [22:6] | CRC-17 | parity of Section 5.1 |

*Table 4: LiquidLightCell32 Lane Layout*

The closure regime occupies the bit position of the N3a field of an observer. VACUUM holds no matter and is skipped by the query; SOFT holds consolidated moments; CONIC holds one resolved entity with an exact conic edge at pixel precision; SOLID is consolidated and fully covered. The viewer-facing normal component is not stored; a query derives it from nu and nv through the table NZ of Appendix A.2.

In regime CONIC the six signed coefficients q_a through q_f describe the footprint in cell-normalized pixel coordinates. For pixel column i and row j of a cell of side b, with xq = 2 i - (b - 1) and yq = 2 j - (b - 1), the pixel is inside when

```ascii-art
  Q = q_a xq^2 + q_b xq yq + q_c yq^2 + b (q_d xq + q_e yq)
      + b^2 q_f  <=  0
```

and its coverage is 2 amp + (amp >> 6), which maps amp = 127 to 255. In regime SOFT the coverage at a pixel is alpha + fl(q_d xq + q_e yq, cell_shift - 1), clamped to 0..255. In regime SOLID the coverage is 255.

The 13-bit epoch holds frame_epoch mod 8192 of the last content change. A cell whose recomputed content equals its stored content MUST keep every bit, including its epoch, so the observers that read it stay asleep. The VACUUM record has every field, including its epoch, equal to zero.

### 5.4. LiquidLightPlate16 (16 Bytes) {#plate16}

Each texel of the caustic plate is one carrier in the codec of Section 5.2, lane-aligned per channel:

| Lane | Bits | Field |
|---|---|---|
| 0 | [11:0] | E_r XOR E0_r: irradiance, Q4.8 |
| 0 | [19:12] | dE_r: change at the texel's last epoch, int8 |
| 0 | [22:20] | epoch[2:0] |
| 1 | [11:0], [19:12], [22:20] | E_g XOR E0_g, dE_g, epoch[5:3] |
| 2 | [11:0], [19:12], [22:20] | E_b XOR E0_b, dE_b, epoch[8:6] |
| 3 | [3:0] | epoch[12:9] |
| 3 | [5:4] | delta class: 0 STATIC, 1 SMOOTH, 2 SHOCK |
| 3 | [22:6] | CRC-17 |

*Table 5: LiquidLightPlate16 Lane Layout*

Irradiance is stored XOR the base irradiance E0 of the reference surface (Q4.8, 256 = 1.0), so a vacuum texel reads as unperturbed base irradiance. The epoch is frame_epoch mod 8192 of the last change. The delta class is SMOOTH when every channel changed by at most LL_SMOOTH_DE = 8 quanta in that epoch and SHOCK otherwise; dE stores the change clamped to -128..127. STATIC (0) is the class of the vacuum texel; a texel that has changed carries SMOOTH or SHOCK.

The direct texel of pixel (x, y) is t = (j << Lp) | i with i = (x * su) >> 16, j = (y * sv) >> 16, su = floor(2^(Lp + 16) / W), and sv = floor(2^(Lp + 16) / H). Texel t lies in sector (i >> (Lp - 2)) + 4 (j >> (Lp - 1)), one of 8 sectors.

### 5.5. LiquidLightFrameHeader (128 Bytes) {#frameheader}

Every display opportunity produces one 128-byte frame header:

| Offset | Size | Field | Meaning |
|---|---|---|---|
| 0 | 4 | magic | "LLF0" = 0x30464C4C |
| 4 | 2 | version | 0 |
| 6 | 2 | header_bytes | 128 |
| 8 | 4 | width | W in device pixels |
| 12 | 4 | height | H in device pixels |
| 16 | 1 | cell_shift | 3..5 |
| 17 | 1 | lattice_bits | Lu, 4..12 |
| 18 | 1 | slab_bits | 3 |
| 19 | 1 | plate_bits | Lp, 7..11 |
| 20 | 1 | step_budget | K = 12 |
| 21 | 1 | flags | 0x01 STEP_EXACT, 0x02 ANCHOR, 0x04 REWOUND |
| 22 | 2 | max_steps | largest step count of any query in the frame |
| 24 | 8 | frame_epoch | signed reversible display clock |
| 32 | 8 | world_tick | Layer-1 tick after the frame |
| 40 | 16 | n3a_count[4] | observers per N3a state after the frame |
| 56 | 4 | woken | observers touched by a query or a track advance |
| 60 | 4 | patch_observers | N2 tuples recorded for observers |
| 64 | 4 | patch_cells | N2 tuples recorded for cells |
| 68 | 4 | patch_plate | N2 tuples recorded for texels |
| 72 | 16 | sum_obs | additive seal sum of the observer lattice |
| 88 | 16 | sum_cell | additive seal sum of the cell slab |
| 104 | 16 | sum_plate | additive seal sum of the caustic plate |
| 120 | 8 | chain | running SipHash chain over the frame headers |

*Table 6: LiquidLightFrameHeader Layout*

Each 128-bit sum is stored as its low 64 bits followed by its high 64 bits. STEP_EXACT marks a frame held in the step-exact ring (Section 8.2), and ANCHOR marks a state declared as the anchor (Section 8.3). REWOUND (0x04) is defined for a state reached by an involutory undo and is reserved in this revision: a rewind restores the header of the target state verbatim, so a restored header compares equal to the original, and the reference core never sets the bit.

The chain field of frame e is the first 8 bytes, read as LE64, of SipHash-2-4-128 [SIPHASH] under the public 16-byte key "liquidlight.chn0" of the 128 header bytes of frame e, taken while bytes [120, 128) still hold the chain value of frame e - 1. Two cores that execute the same schedule produce equal chain values when every header field, including the three seal sums, is equal at every frame, and a difference in any field at any frame changes every later chain value except with the collision probability of a 64-bit output. The chain is public; keyed integrity comes from the envelope.

### 5.6. IMP-9 Envelope (224 Bytes) {#envelope}

Each committed frame header is sealed by one 224-byte envelope: a 64-byte header of four carriers followed by a 160-byte frame. The layout is compatible with the SsSealVault header[4] and the SsHwm1Oracle160 frame of the IMP-9 envelope of [SOFTSPACE-04]:

| Offset | Size | Field | Meaning |
|---|---|---|---|
| 0 | 16 | carrier 0 | sealed bytes, domain byte 0x4C |
| 16 | 16 | carrier 1 | frame epoch (two's complement), domain byte 0x4C |
| 32 | 16 | carrier 2 | header tag bits [63:0], domain byte 0x51 |
| 48 | 16 | carrier 3 | header tag bits [127:64], domain byte 0x30 |
| 64 | 4 | magic | "HWMO" = 0x4F4D5748 |
| 68 | 4 | step state | SL(2, F_65521) state: q in bits [15:0], p in bits [31:16] |
| 72 | 8 | epoch | frame epoch (two's complement) |
| 80 | 32 | dk_chain | delayed-key chain, advanced once per commit |
| 112 | 32 | prev_hash | SHA-256 of the previous 160-byte frame |
| 144 | 32 | world_root | SHA-256 binding the lattice shape and the three sums |
| 176 | 32 | payload_merkle16 | 16-shard Merkle-SHA256 over the header carriers and the frame header |
| 208 | 16 | siphash128 | SipHash-2-4-128 over envelope bytes [64, 208) |

*Table 7: IMP-9 Envelope Layout (Envelope Offsets)*

Each header carrier uses the codec of Section 5.2 with its 64-bit value in P[63:0], its domain byte in P[72:64], and the two-bit field set to 2. The four domain bytes spell "LLQ0". Section 8.5 defines every field.

## 6. Three-Layer Transport Mechanics {#layers}

### 6.1. Layer 1: Reversible World Cavity {#layer1}

Layer 1 holds entities and the exact accumulators they deposit into. Its internal record layouts are not wire formats. This section fixes the behavior a conforming Layer 1 MUST have, because Layers 2 and 3 depend on it, and it describes the reference projection that the reference scene uses.

#### 6.1.1. Reversible Integer Step {#world-step}

An entity holds a position p and a velocity v in Q8 device pixels (X right, Y up, Z away from the observer), a dormant register, two orientation phases (tilt and azimuth) on the integer phase lattice Z_M with M = LL_PHASE_M = 1,474,560,000 = 22,500 * 2^16 [SOFTSPACE-04], a tumble rate omega, a radius in Q4 device pixels, a kind, a material slot 0..15, and a state (bonded, ballistic, or landed). One world tick of a ballistic entity is:

```ascii-art
  v_y  <- v_y - g
  p    <- p + v
  tilt <- (tilt + omega) mod M
  if p_y < h:                        h: rest height of the entity
      pen <- h - p_y;  p_y <- h
      rest <- v;  v <- (0, pen, 0)
      state <- landed;  t_event <- tick
```

The landing branch erases no value: the impact velocity moves into the dormant register and the penetration depth stays in the velocity register. The inverse of tick t first returns every entity that landed at t (p_y <- p_y - pen, v <- rest, register cleared, state ballistic) and then applies tilt <- (tilt - omega) mod M, p <- p - v, and v_y <- v_y + g to every ballistic entity. An entity that landed at another tick is dormant and does not move in either direction. Every operation is integer addition modulo a fixed modulus, so the step is a bijection on entity state and its inverse reads zero bytes of history (proved).

A bonded entity of the calm ripple moves on the phase lattice: its height is base + fl(A (S(phi + theta) - S(theta)), 14), where S is the 1,024-entry sine table of the reference core, theta is the entity's own phase, and phi advances by M / 8 per tick. Eight ticks therefore return every ripple entity to its base position bit for bit.

#### 6.1.2. Boundary Events and the Exchange Form {#boundary-events}

Boundary events (ripple toggle, fracture impulse, launch, added entity, direct cell deposit, scene build) enter between frames. The core logs each event with its tick, and a rewind undoes events in last-in, first-out order between inverse ticks, including events that no frame has absorbed yet. The reference log holds LL_EVENT_LOG_CAPACITY = 4,096 events between anchors. A conforming Layer 1 MUST refuse an event that does not fit in its log before any state changes, so that a full log never weakens the rewind; the next anchor empties the log.

A client that owns a reversible world of its own uses the exchange form of the cell deposit. An exchange changes the accumulators exactly as a deposit does and is not logged, so the number of exchanges is unbounded. The rewind contract then moves to the client: before it asks the core to undo a frame or to unfold, it MUST apply the opposite exchange for every exchange it made after the state it returns to. The Layer-2 check of Section 8.3 reports an outstanding exchange as a Layer-2 mismatch.

#### 6.1.3. Reference Projection onto the Observer Lattice {#projection}

The reference camera is orthographic with pitch theta. With c = cos(theta) and s = sin(theta) in Q14, the world origin at screen row v0, and Q8 world coordinates (X, Y, Z), an entity has its lattice centre and depth slab at:

```ascii-art
  v_q8   = v0 - fl(Y c + Z s, 14)
  w_q8   = fl(-Y s + Z c, 14)
  centre = (fl(X, 4), fl(v_q8, 4))                 Q4 device pixels
  slab   = clamp(floor((w_q8 - w_min) / slab_thickness), 0, 7)
```

A disc of radius r with unit normal n projects to an ellipse with conjugate semi-axes p1 and p2, and a sphere projects to a circle. With e the projected centre and a x b the 2D cross product, a pixel centre x lies inside the footprint when ((x - e) x p2)^2 + (p1 x (x - e))^2 <= (p1 x p2)^2. An entity whose radius is below 0.75 device pixels (12 in Q4) is drawn with radius 0.75 and coverage amp = max(1, floor(127 r^2 / 144)) for r in Q4, so it covers at least one pixel centre and keeps its optical mass.

For every fine cell that its footprint overlaps, the core counts the covered pixel centres with the exact test above and derives the conic of the whole entity in that cell's normalized pixel coordinates (Section 5.3), scaling the six coefficients to int8 by one common power of two with rounded magnitudes clamped to 127. Each covered pixel contributes the area weight w = floor((256 amp + 63) / 127). An entity deposits into exactly one slab, so one column never counts an entity twice.

#### 6.1.4. Exact Additive Accumulators {#accumulators}

Each fine cell owns 28 accumulators of 32 bits: the piece count n; the covered area (pixels times w); two first moments of coverage (mx, my); three area-weighted normal components (nu, nv, and the viewer-facing nw); nine area-weighted material sums (tau per channel, eta, sigma, var, and emission per channel); the lens shift; the conic coverage amp; the six conic coefficients, meaningful while n = 1; and four independent-cover moments (lam per channel and kap). Each plate texel owns four: the shadow optical depth per channel tl_c and the focused flux F.

A deposit adds a contribution to every accumulator and a removal subtracts the same contribution. Addition wraps modulo 2^32, so the accumulator vector of a cell is an element of the abelian group (Z/2^32)^28:

- deposits compose in any order and any grouping to identical bits (associative and commutative);
- every deposit has an exact inverse;
- the contribution of an entity is a pure function of its state, so remove(state) after add(state) restores every accumulator bit.

The step of Section 6.1.1 removes an entity's contribution, advances the entity, and adds its new contribution, and the inverse step does the same with the inverse advance. Layer 1 as a whole is therefore a history-free bijection (proved from the group axioms; measured in Section 10.4). The reference core treats an area or kap accumulator above 2^30 as outside its validity range and counts the event in Ledger 1.

#### 6.1.5. Independent-Cover Moments {#independent-cover}

Let piece i cover a fraction f_i of a cell's footprint with transmittance t_i per channel, including its interface loss. If the pieces are placed independently, the expected transmittance T of the cell and its expected clear fraction are:

```ascii-art
  T          = prod_i (1 - f_i (1 - t_i))
  1 - alpha  = prod_i (1 - f_i)
```

Both products are sums in the log domain, so a deposit adds lam_c += -log2(1 - f_i (1 - t_i,c)) and kap += -log2(1 - f_i), in fixed point with 8,192 units per octave and the helper nlog2 of Appendix A.5. In integers, f_i = min(256, floor(area_i / b^2)) in Q8 and t_i,c = floor(EXP2[tau_c] (255 - F) / 255) in Q16, where F is the interface loss of the piece: F = 0 when eta = 0; F = 10 + fl(245 POW5[nz], 8) for a facet at its normal; and F = 22 for a sphere with a lens, the mean over its disc, because the grazing term (1 - cos)^5 integrates to 2 B(2, 6) = 1/21 and 10 + 245 / 21 rounds to 22. The two limits are the familiar ones: small pieces give the Poisson cover T = exp(-sum_i f_i (1 - t_i)), and pieces that each fill the cell give layered transmission T = prod_i t_i.

#### 6.1.6. Caustic Plate Deposits {#plate-deposits}

The key light is directional. An entity at height Y casts onto the reference surface at the point displaced by Y (k_x, k_z), where k_x and k_z in Q14 are the horizontal components of the light direction per unit descent; plate coordinates are the device-pixel coordinates of the surface point (Section 5.4). A deposit adds the entity's shadow optical depth, times w, to tl_c of every texel whose centre lies inside the cast ellipse. A droplet with a focus gain also adds 9 times its focus gain times w to F of the texels inside the inner third of the cast ellipse: the light it intercepts lands on one ninth of the shadow area. A cast footprint smaller than one texel deposits its area fraction into the texel at its centre, and a focus smaller than one texel deposits its whole flux there.

### 6.2. Layer 2: Associative Observation Field and Hilbert Hierarchy {#layer2}

#### 6.2.1. Lattice and Skilling Hilbert Addressing {#lattice}

Let b = 2^cell_shift, U = ceil(W / b), V = ceil(H / b), and Lu = max(4, ceil(log2(max(U, V)))), which MUST NOT exceed 12. The field has levels 0 through Lu, and level l holds

```ascii-art
  U_l = ((U - 1) >> (Lu - l)) + 1
  V_l = ((V - 1) >> (Lu - l)) + 1
  S_l = 8 for l >= 3,   S_l = 2^l for l < 3
```

cells, with LL_SLABS = 8 depth slabs (slab_bits = 3) at every level from 3 down to Lu. The parent of cell (l, u, v, s) is (l - 1, u >> 1, v >> 1, s') with s' = s when l >= 4 and s' = s >> 1 when l <= 3. Levels 0 through 3 form an octree; from level 3 down to the fine level Lu each parent has four lateral children in its own slab. The canonical storage index of a cell is off_l + (s V_l + v) U_l + u, where off_l counts the cells of all coarser levels, so the 8 slabs of one fine column lie U V cells apart.

Every cell has an identifier built from a Skilling 3D Hilbert key [SKILLING2004]:

```ascii-art
  id(l, u, v, s) = (l << 40) | H_l(u, v, w_l)
  w_l = s << (l - 3) for l >= 3,   w_l = s for l < 3
```

where H_l is the Skilling transform with l bits per axis. For l >= 3 the triple (u, v, w_l) is the corner of the cell nearest the observer in the octree of side 2^l, so the keys of this slab-quantized hierarchy are ordinary Hilbert keys, and key(parent) = key(child) >> 3 holds at every level (proved from the prefix property of the transform; measured on 44,000 coordinates). The slab-quantized key layout follows the sparse coordinate discipline of pbit and of the Hilbert backing lattice of [SOFTSPACE-04]. The dependency cell of an observer is the 12-bit key H_4(u4, v4, 2 s) of a level-4 cell.

An implementation MAY hold cells in any internal order. The seal positions (Section 8.4) and the dependency footprint MUST name a cell by its identifier, and an N2 tuple (Section 8.1) MUST name it by its canonical storage index.

#### 6.2.2. Associative Optical Transport Algebra {#algebra}

Three maps define the field.

- (1) The accumulator group A = (Z/2^32)^28 of Section 6.1.4 with componentwise addition. Composition over disjoint and overlapping matter is exactly associative, commutative, and invertible here, and optical depths add: Beer-Lambert multiplication of transmittance becomes exact integer addition of the fixed-point log moments lam_c and kap.
- (2) The projection pi from A to LiquidLightCell32, a fixed integer function with three closure rules:

  - n <= 0 or zero area gives VACUUM, the all-vacuum record.
  - n = 1 gives CONIC: the conic coefficients, amp, the lens shift, the material, and the normal of the single piece, with alpha = round(255 area / (256 b^2)). The edge of the entity is exact at pixel precision.
  - n >= 2 gives SOFT, or SOLID when alpha = 255 and the coverage gradient is zero: alpha = round(255 (1 - 2^(-kap / 8192))); mean transmittance T_c = 2^(-lam_c / 8192); tau_c chosen so that (1 - alpha / 255) + (alpha / 255) 2^(-tau_c / 32) equals T_c; and the coverage gradient q_d = 3 alpha mx / (2 area b), q_e = 3 alpha my / (2 area b), which reproduces a sloped edge inside the cell.

  In every non-VACUUM case the material fields are area-weighted means, the normal is the area-weighted mean normal, and var pools the spread of the normals into the mean intrinsic variance in the manner of [TOKSVIG2005]: var = min(127, var_mean + 127 (1 - |sum_i a_i n_i|^2 / (sum_i a_i)^2)), with normals in units of 127.

- (3) The fold phi from the children of a cell to the cell. Mean transmittance is linear under lateral union, so the parent keeps the arithmetic mean, over its four lateral child positions, of the mean transmittance at each position, where two slabs at one position (levels below 3) compose by product. Coverage folds the same way through the clear fraction. Material, emission, normal, and variance are coverage-weighted means with Toksvig pooling, the coverage gradient is the difference of the right and left (bottom and top) halves, and the regime is SOLID when alpha = 255 with zero gradient and SOFT otherwise.

Appendix A.5 gives the exact integer forms of pi and phi. The stored hierarchy is canonical: every stored fine cell equals pi of its accumulators, and every stored coarser cell equals phi of its stored children. A conforming implementation MUST fold the changed fine cells first and then each coarser level once per frame, so each cell changes at most once per frame, and a change propagates upward only while it changes bits. When the recomputed content of a parent equals its stored content, the parent keeps its epoch and every bit, propagation stops, and no reader of that parent wakes.

Along the observer ray, transport composes front to back by the over operator [PORTERDUFF1984]: radiance adds the product of accumulated transmittance and the cell's response, and transmittance multiplies. The operator is associative in exact arithmetic, and the query evaluates it in one canonical order, slab 0 to slab 7, so its fixed-point result is unique. The two closure regimes answer the two cases of matter: a shard that spans many pixels sits alone in the cells it crosses, each such cell is CONIC, and its refractive boundary stays sharp; sub-pixel droplets share cells, the cells are SOFT or SOLID, and their transmittance, deflection, and normal variance are integrated inside the operator.

#### 6.2.3. Caustic Plate Projection {#plate-projection}

A texel with shadow accumulators tl_c and flux accumulator F has the irradiance

```ascii-art
  E_c = min(4095, fl(E0_c * EXP2[min(255, fl(tl_c, 8))], 16)
                  + fl(E0_c * F, 12))
```

with EXP2 the table of Appendix A.2. A texel whose three new values equal its stored values keeps every bit. Otherwise the texel stores E_c XOR E0_c, the per-channel change clamped to -128..127, the frame epoch, and its delta class: SMOOTH when every unclamped change lies within -8..8, SHOCK otherwise.

### 6.3. Layer 3: Bounded K-Step Query, N3a Wake States, and Reverse-Projected Caustics {#layer3}

#### 6.3.1. Bounded K-Step Query {#query}

The query of pixel (x, y) is a pure integer function of the pixel address, the frame constants, the 8 fine cells of the pixel's own column, at most one level-4 cell, and at most three plate texels. It returns the 63 audited bits of Section 5.2 and a ledger word. An implementation MUST produce the bits that the reference text native/liquidlight_query.h produces; Appendix A summarizes that text and binds it by digest. The query reads records in three stages:

- (1) Column walk, 8 steps at most. For slab s = 0 to 7 the query reads the fine cell of its column, one step each, and skips the cell when its regime is VACUUM or its coverage at the pixel is zero. For a covered cell it derives the local normal (the mean normal, plus the conic gradient shifted by lens for a resolved droplet), adds the surface response times the accumulated transmittance times the coverage to the radiance (a Schlick interface term [SCHLICK1994] times the environment radiance, plus a key-light lobe whose width follows var, a scattering term weighted by sigma, and emission), multiplies the transmittance by (1 - coverage) + coverage * 2^(-tau / 32), and accumulates the refractive deflection fl(coverage * eta * (nu, nv), 13) in Q4 device pixels. A CONIC cell applies its interface loss at the pixel; consolidated cells carry it inside tau. The walk ends early when the transmittance of all three channels is zero.
- (2) Lobe tap, 1 step at most. When a covered cell had a nonzero sigma, the query reads the ancestor at level LL_LOBE_LEVEL = 4 of the first such cell and adds its consolidated scattering and emission, weighted by the transmittance and coverage at that cell. That cell becomes the observer's dependency cell.
- (3) Plate taps, 1 or 3 steps. When transmittance remains, the query reads the caustic plate. With zero accumulated deflection it reads the direct texel once. With nonzero deflection, clamped to the frame bound defl_max, it reads one texel per channel at the pixel displaced by the deflection times that channel's dispersion gain (three steps) and sets the sector bit of each texel it read. The radiance adds transmittance times surface albedo times irradiance, and the floor sensitivity of each channel is ceil(15 k / 65535) for k = transmittance times albedo.

The step count is at most 8 + 1 + 3 = 12 = K for every pixel and every field state (proved), and no loop of the query depends on the world entity count. A query MUST NOT read more than K records, and a frame header that reports max_steps greater than 12 is nonconforming.

#### 6.3.2. N3a Four-State Wake Transitions {#n3a}

During each frame an observer collects a set of wake causes:

- **CELL:** a fine cell of its own column changed, and the observer's coverage in that cell is nonzero in the old record or in the new record;
- **DEP:** its dependency cell is valid and changed;
- **PSMOOTH:** its direct plate texel changed with class SMOOTH;
- **PSHOCK:** its direct plate texel changed with class SHOCK, or a texel changed within refractive reach of its column in a sector of its caustic sector mask;
- **STALE:** it has never been observed, it was revealed by the visible rectangle, or a host named it for re-observation;
- **SETTLE:** it is in PHASE_TRACK and received no other cause.

| State before | Cause set | Work | State after |
|---|---|---|---|
| 0 SLEEP | empty | 0 reads, 0 writes | 0 SLEEP |
| 2 DELTA_OBSERVE or 3 DISCONTINUITY | empty | one write of the N3a field | 0 SLEEP |
| 1 PHASE_TRACK | empty, so {SETTLE} | one exact query | 2 or 3 |
| any observed state | exactly {PSMOOTH}, sector mask 0, age < 3, every channel < 1023 | track advance, 1 read | 1 PHASE_TRACK |
| any | any other nonempty set | one exact query, at most 12 reads | 2 or 3 |

*Table 8: N3a Transitions per Frame*

A track advance adds sign(dE) floor((4 k |dE| + 7) / 15) to each radiance channel, where dE is the change field of the observer's direct texel and k is its 4-bit floor sensitivity for that channel, clamps the result to 0..1023, increments age, and sets the optical entropy to 1. An exact query yields DISCONTINUITY when it crossed a CONIC cell, read the plate through refraction, changed any radiance channel by LL_SHOCK_DELTA = 96 quanta or more, or found the observer in the vacuum state; otherwise it yields DELTA_OBSERVE. An exact query resets age to zero and records the optical entropy of Section 5.2.

A SHOCK texel is a wake cause, not a state: it forces an exact query, and that query decides between DELTA_OBSERVE and DISCONTINUITY by the rule above. Because a PHASE_TRACK observer with no other cause receives SETTLE, a tracked value never remains in a sleeping observer.

The radiance of a PHASE_TRACK observer differs from the exact query by a bounded residual: radiance is linear in irradiance with coefficient k / 2^14 per quantum, the stored k lies within 1/15 of the true coefficient, a SMOOTH change is at most 8 quanta per channel, and an exact query runs no later than age LL_TRACK_REFRESH = 3. The stated residual bound is LL_TRACK_EPSILON = 16 radiance quanta of 1023. An implementation MUST run the exact query whenever the PHASE_TRACK condition of Table 8 does not hold.

#### 6.3.3. Wake Resolution and Reverse-Projected Caustic Footprints {#wake}

Wake resolution maps the changed Layer-2 records of a frame to the observers that read them. It runs once per frame after the fold and the plate projection, and it visits no observer outside a changed footprint.

- Primary. When a fine cell changes, the observers of its b x b block whose coverage is nonzero in the old record or in the new record receive CELL. An observer with zero coverage in both reads no other field of that cell, so it is not woken. A moving shard wakes the pixels of its old and new footprints and no others.
- Dependency. When a level-4 cell changes, its key enters the frame's changed-key set and the occupied columns under it are flagged. An observer in a flagged column receives DEP when its dependency cell is valid and its stored key is in the set.
- Caustic, direct. When texel (i, j) changes, the device pixels whose direct texel it is form the rectangle x in [x_lo(i), x_lo(i + 1)) and y in [y_lo(j), y_lo(j + 1)), clamped to the lattice, with x_lo(i) = ceil(i 2^16 / su) and y_lo(j) = ceil(j 2^16 / sv). That rectangle is the reverse projection of the texel, and its observers receive PSMOOTH or PSHOCK by the texel's class. An observer drops the cause when its sector mask is nonzero, because it reads displaced texels and not the direct one, or when its floor sensitivity is zero, because no light from the surface reaches it.
- Caustic, refracted. Deflection is bounded by defl_max and the dispersion gain by 280 in Q8, so a displaced tap lands within reach = fl(fl(defl_max * 280, 8), 4) + 2 device pixels of its observer. For each changed tile of 16 x 16 texels, the columns that hold refractive matter inside the tile's device rectangle dilated by that reach are flagged, and the sector of the changed texel enters the frame's dirty-sector mask. An observer in a flagged column receives PSHOCK when its sector mask intersects the dirty-sector mask.

The dependency and direct rules wake exactly the observers that read the changed record. The primary rule wakes exactly the observers whose coverage in the changed cell is nonzero before or after, which includes pixels behind a cell whose transmittance already reached zero; it is exact in the image plane and conservative in depth. The refracted rule is conservative within one sector. All four rules are sound: no observer whose query result would change is left asleep. The isolation audit (Section 6.3.4) checks soundness on every audited frame, and the fraction of exact queries whose audited bits changed measures tightness.

#### 6.3.4. Audited Fields and the Isolation Audit {#audit}

After any frame, for every observer outside a held region:

- in state SLEEP, DELTA_OBSERVE, or DISCONTINUITY, the 63 audited bits MUST equal the query of the current field, bit for bit;
- in state PHASE_TRACK, the dependency cell, its valid bit, the sector mask, and the floor sensitivity MUST equal the query, and each radiance channel MUST lie within LL_TRACK_EPSILON = 16 quanta of it;
- the observer MUST NOT be the vacuum record.

The isolation audit recomputes the query for every such pixel and counts the observers that violate these statements (state_mismatch). A conforming implementation has state_mismatch = 0 on every frame. The audit states that incremental observation equals full recomputation, and it is falsifiable: the suppressed-wake negative_control of Section 10.4 makes the count nonzero.

## 7. Display-Cadence Presentation Contract and Reactive Shell Binding {#presentation}

A liquidlight driver is the single owner of presentation for one display surface, on a native compositor (Metal 4, Vulkan, or Wayland) or in a web runtime (a 0-import WebAssembly core over WebGL2, WebGPU, or a 2D canvas). A driver MUST satisfy the following rules.

- (1) **One address per device pixel.** The surface is W x H device pixels and the lattice is W x H observers. Display memory pixel (x, y) receives the radiance of observer y * W + x and of no other observer. The driver MUST NOT scale, resample, or blend between the lattice and display memory, and the device pixel ratio applies natively. On the web the drawing-buffer size MUST equal the lattice size; the driver obtains it from the device-pixel content box [RESIZE-OBSERVER] and checks it against the size that the context reports.
- (2) **At most one present per display opportunity.** Every write to display memory MUST happen inside the frame callback of a display opportunity, after the IMP-9 envelope of that frame commits. Input handlers, timers, worker replies, network replies, and resize notifications MUST NOT write display memory; they record state and request a frame. The count of writes outside the callback is zero.
- (3) **One frame, one protocol run.** Inside the callback the driver runs, in order: the world step and field update for world_ticks >= 0 Layer-1 ticks, wake resolution, observation of the active list (by the core or by an external query backend whose samples the core commits), frame end with the seal commit, and one write of the frame's dirty rectangle. A frame with zero active observers writes nothing.
- (4) **Demand-driven cadence.** When no input is pending and the last frame had zero active observers, the driver stops requesting display opportunities. A static surface costs zero work per refresh, and its pixels persist in display memory.
- (5) **Decoupled world and display clocks.** The world clock advances by the world_ticks of each frame, independent of the panel refresh, so one lattice serves a 60 Hz, 120 Hz, 144 Hz, or 250 Hz panel. A driver that falls behind MAY run several ticks in one frame; one frame of k ticks and k frames of one tick give the same accumulators, entities, and audited observer bits in every trial of Section 10.10 (k in {2, 3, 4, 8}).
- (6) **Full camera plane, visible addresses.** The camera plane is the full edge-to-edge surface, including the area behind translucent or floating browser chrome, so the scene neither moves nor rescales when chrome appears or collapses. The driver tracks the rectangle of visible device-pixel addresses and passes it to the core. Observers outside the rectangle keep their addresses and are held; they are observed when the rectangle next covers them. The reference core holds whole b x b cells.
- (7) **Deferred resize.** A change of surface size applies at the next display opportunity: the driver creates a lattice of the new size, and every observer runs one exact query.
- (8) **Persistence.** The complete state of a surface is the core's linear memory, and a driver MAY store and restore it. A restored surface MUST pass the seal audit of Section 8.6 before its first present. The present buffer is a function of the observer lattice alone: pixel a shows (GAMMA[R], GAMMA[G], GAMMA[B], 255) for the radiance of observer a, and a vacuum observer shows (0, 0, 0, 0). A driver MUST derive the present buffer of a restored surface from the accepted observers and MUST NOT present stored display bytes.

A host that changes what an observer would read without changing a Layer-2 record (a camera change, a presentation change, or an external query backend that published new values) MUST hold the affected observers: it names the whole lattice or a device-pixel rectangle, and each held observer runs one exact query at the next frame. A held observer whose audited bits do not change is not presented.

On the web, the driver is one ESM module that binds the 0-import wasm32 core to one canvas. On a native display it binds the same core, or a GPU query backend, to the scanout surface. Under this model the driver presents, each application feeds Layer 1 through an adapter, and application code writes no pixel.

### 7.1. Reactive Shell and Web-Surface Binding {#shell-binding}

A declarative fixed-boundary interface shell such as softshell owns a component tree and its dirty set. It binds to liquidlight through three feeds, each of which leaves the presentation contract intact:

- **Layout feed.** Each component box is a device-pixel rectangle deposited as a slab of one material through the exchange form of Section 6.1.2. A rectangle that did not move emits zero deposits, so the observers under settled typography, margins, and page chrome stay in SLEEP at zero reads and zero writes, and a reflow of any size stays outside the boundary event log.
- **Cell feed.** A component that owns a reversible world of its own (an animation, a cursor, or an optical instrument) deposits one exchange per item at panel cadence. Items at rest emit zero traffic, every exchange is removed exactly as it was added, and a journaled feed applies its opposite exchanges before a rewind.
- **Held rectangles.** A component whose pixels change without a Layer-2 record change (a published image tile or a camera change) names its device-pixel rectangle, and only the columns under it are observed again.

A static site stores its sealed surface after the first load; a later load at the same device-pixel size restores it with one frame, one write, and zero observers woken, and an altered stored surface is refused and rebuilt from the layout. Revision -00 contains no softshell adapter. The site adapters for aquariuslab.org and colony.technology exercise the layout feed and persistence, and Section 10.8 reports their measured checks.

## 8. N2 Involutory Rewind and IMP-9 Incremental Vault Seal {#rewind-and-seal}

### 8.1. N2 Tuples and the Frame Record {#tuples}

Every mutation of a LiquidLightObserver16, LiquidLightCell32, or LiquidLightPlate16 is recorded as one N2 XOR tuple:

```ascii-art
  +-------------------------+-----------------------------------+
  | head (32 bits)          | x = old XOR new, lane by lane     |
  | slab [31:30]            | 4 lanes (observer, texel)         |
  | index [29:0]            | 8 lanes (cell)                    |
  +-------------------------+-----------------------------------+
    slab 0: observer lattice,  index = pixel address a
    slab 1: cell slab,         index = canonical storage index
    slab 2: caustic plate,     index = texel index t
```

An observer or texel tuple is 20 bytes and a cell tuple is 36 bytes. XOR on a record is its own inverse, so applying the tuples of a frame to the state after the frame gives the state before it, and applying them again gives the state after it. Within one frame each record changes at most once, because the accumulators absorb every deposit of the frame's world ticks and each dirty cell or texel is projected once; this is the coalescing step of boundary-cut fanout reduction [SOFTSPACE-04]. Because XOR is associative and commutative, the tuples of a frame undo it in any order.

The frame record of one display opportunity holds the tuples of that frame together with the frame header and the envelope that were current before it, the world tick before it, the tick count of the frame, and the boundary event log mark.

### 8.2. Step-Exact Ring and Per-Slot XOR Blocks {#ring}

History has two tiers under a fixed memory ceiling. The ring holds the frame records of the most recent frames within a byte budget chosen at initialization (32 MiB by default) and, in the reference core, at most 1,023 frame records. Undoing the newest ring frame applies its tuples, restores the previous header and envelope, and steps Layer 1 back with the inverse tick of Section 6.1.1; this is step-exact rewind, and every frame held in the ring carries STEP_EXACT.

When the ring is full, the oldest frame record is folded: each of its tuples is XORed into a per-slot XOR block. XOR deltas of one slot compose, (a XOR b) XOR (b XOR c) = a XOR c, so a block holds the delta from the anchor to the state at the fold boundary for every slot that it covers. A block covers 4,096 carriers (64 KiB), a cell counts as two carriers, and blocks are allocated on first touch from a pool managed by a coalescing interval free list. The pool holds one block for every 4,096 carriers of the three slabs, so the blocks never exceed the bytes of the slabs. A frame larger than the whole ring folds as it is written and is not step-exact.

Unfolding to the anchor undoes every ring frame, newest first, XORs every block into its slab, returns every block to the pool, restores the anchor's header and envelope, and steps Layer 1 back to the anchor tick, undoing every boundary event since the anchor. After a full unfold the pool has zero blocks in use and one free interval (free_list_fragments = 1). The two tiers give two separate guarantees:

- step-exact depth: the number of frames currently in the ring, each of which can be undone alone;
- full unwind: always available back to the anchor, whatever the number of frames, under the fixed ceiling.

A rewind keeps presentation consistent with the lattice. For each observer that it restores, the core rewrites that pixel of the present buffer from the restored record and reports the bounding rectangle of the pixels whose bytes changed, and the driver writes that rectangle at the next display opportunity under rule 2 of Section 7. A rewind that returns an observer to the vacuum record holds its column again, so the observer is observed when the visible rectangle next covers it.

### 8.3. Anchor and Exactness {#anchor}

An anchor MUST be declared only when no observer is awake (n3a_count[1] = n3a_count[2] = n3a_count[3] = 0) and no cell or texel is pending projection. Declaring it discards history, clears the boundary event log, sets ANCHOR, and reseals without advancing the chains. The state at initialization, with every record vacuum, is the first anchor.

After an unfold to an anchor, every observer, cell, and texel, the frame header, and the envelope MUST equal their values at the anchor bit for bit (restore_abs_err = 0.0), and every accumulator and every entity MUST equal its value at the anchor; replaying the same inputs then reproduces the same chain values. Two independent mechanisms meet at that state: Layers 2 and 3 arrive by XOR history, and Layer 1 arrives by inverse dynamics. The Layer-2 check (project every fine accumulator with pi, fold every coarser cell with phi, project every texel, and compare with the stored slab) tests one against the other.

### 8.4. Position-Bound Tags and Additive Sums {#seal-tags}

The core derives five subkeys from the 128-bit seal key K_seal with SipHash-2-4-128 [SIPHASH]: K_x = SipHash-2-4-128(K_seal, LE64(label_x) || LE64(0x3030514C4C)), where the second 8-byte block is the domain "LLQ00" followed by three zero bytes. Table 9 lists the labels; each label is its ASCII string read as a little-endian integer.

| Subkey | Label | LE64 value | Use |
|---|---|---|---|
| K_obs | "LLOBS" | 0x53424F4C4C | observer tags |
| K_cell | "LLCEL" | 0x4C45434C4C | cell tags |
| K_plate | "LLPLAT" | 0x54414C504C4C | texel tags |
| K_hdr | "LLHDR" | 0x5244484C4C | envelope header tag |
| K_frame | "LLFRM" | 0x4D52464C4C | envelope frame MAC |

*Table 9: IMP-9 Subkey Labels*

Each 16-byte carrier C at position i of a slab contributes the tag

```ascii-art
  T_i = SipHash-2-4-128(K_slab, LE64(i) || C)       (24-byte input)
```

The position of an observer is its pixel address a. The positions of the two carriers of a cell are 2 id and 2 id + 1 for the cell identifier id of Section 6.2.1, so a cell is bound to its level and Hilbert key; the position of a texel is its index t. Each slab keeps the sum of its tags modulo 2^128 (sum_obs, sum_cell, sum_plate). When a carrier changes from C to C', the core subtracts T_i(C) and adds T_i(C'), so a frame that changes k carriers moves the sums with 2 k tag evaluations. Addition modulo 2^128 is commutative and invertible, so forward updates and involutory rewinds both keep each sum equal to a full recomputation from every carrier.

Those per-slab sums instantiate the liquidlight profile of the IMP-9 position-bound accumulator of [SOFTSPACE-04], whose generic tag input is i || D || e || C_i. liquidlight binds the domain D through the per-slab subkeys and the epoch e through the envelope, so advancing the epoch touches no unchanged carrier and the commit stays O(changed). A seal key of all zero bytes selects a fixed public default key in the reference core (Section 12).

### 8.5. Envelope Construction {#envelope-construction}

At the end of each frame the core copies the three sums into the frame header, computes the chain field (Section 5.5), and then rebuilds the envelope of Section 5.6:

```ascii-art
  advance (once per committed frame):
    prev_hash = SHA-256(previous 160-byte frame)
    dk_chain  = SHA-256("DKCH" || previous dk_chain)
    (q, p)    = ((2 q + p) mod 65521, (q + p) mod 65521)

  total  = (sum_obs + sum_cell + sum_plate) mod 2^128
  sealed = 16 W H + 32 C + 16 * 4^Lp           C: cells, all levels
  tag    = SipHash-2-4-128(K_hdr, LE64(total mod 2^64)
             || LE64(total >> 64) || LE64(sealed)
             || LE64(frame_epoch) || LE64(0x30514C4C))
  carriers 0..3 = (sealed, 0x4C), (frame_epoch, 0x4C),
                  (tag bits [63:0], 0x51), (tag bits [127:64], 0x30)
  magic  = 0x4F4D5748;  epoch = frame_epoch
  world_root = SHA-256("liquidlight.world.v0" || 4 zero bytes
             || LE32(W) || LE32(H) || LE32(cell_shift) || LE32(Lp)
             || sum_obs || sum_cell || sum_plate)      (88 bytes)
  payload_merkle16 = Merkle16-SHA256(carriers 0..3 || frame header)
  siphash128 = SipHash-2-4-128(K_frame, envelope bytes [64, 208))

  initial state:
    dk_chain  = SHA-256("liquidlight.dk0" || 0x00 || K_frame)
    (q, p)    = (1234, 5678);   prev_hash = 32 zero bytes
```

The matrix [[2, 1], [1, 1]] has determinant 1, so the step state walks a reversible orbit in SL(2, F_65521). Merkle16-SHA256 over a message of len bytes splits it into 16 leaves of ceil(len / 16) bytes (when len is not a multiple of 16 the last leaves are short or empty, and an empty leaf hashes the empty string), hashes each leaf with SHA-256 [RFC6234], and hashes 64-byte pairs of digests upward to one root, the shape of the 16-shard Merkle root of the softspace reference substrate. Over the 192-byte payload each leaf is 12 bytes.

The rebuild runs 48 SHA-256 compressions (46 in the Merkle tree and 2 for world_root) and two SipHash-2-4-128 evaluations; an advancing commit adds 4 compressions (3 for prev_hash and 1 for dk_chain). The envelope depends on the three sums and the frame header only, so its cost does not depend on the lattice size or the entity count. An undo restores the previous envelope from the frame record bit for bit, and an anchor reseals without advancing.

### 8.6. Verification Levels {#verification-levels}

A relying party has four checks, from cheapest to strongest:

- (1) Record parity checks the shell and CRC-17 of one record in O(1). The fail-closed read of an observer clears its outputs to zero radiance and state 0 before it checks, and returns them cleared when the check fails.
- (2) Envelope checking recomputes the header carriers, world_root, payload_merkle16, and siphash128 from the running sums and the frame header, and compares them with the stored envelope in O(1).
- (3) Seal auditing recomputes the three sums from every carrier, compares them, and runs the envelope check in O(lattice).
- (4) Isolation auditing (Section 6.3.4) and the Layer-2 check (Section 8.3) verify observer isolation and canonical hierarchy consistency in O(lattice).

Record parity detects every alteration of weight 1 through 5 of a record without a key, and it does not detect a valid record moved to another address. The seal audit detects that move, because the tags are position-bound.

## 9. Wire Format and Verification Procedure {#wire-format}

The records of Section 5 and the N2 tuples of Section 8.1 are the wire format between a core and a replica of its three slabs. One frame message is the tuples of that frame followed by the new 128-byte frame header and the new 224-byte envelope:

```ascii-art
  +---------------------------+----------------+-----------------+
  | N2 tuples of the frame    | frame header   | IMP-9 envelope  |
  | 20 B (observer, texel)    | 128 B          | 224 B           |
  | or 36 B (cell) each       |                |                 |
  +---------------------------+----------------+-----------------+
```

The transport delivers each message with its length, so the receiver finds the frame header and the envelope in the last 352 bytes. The message length MUST equal 352 + 20 (patch_observers + patch_plate) + 36 patch_cells, read from that frame header, and a message of any other length is refused. The receiver holds the seal key, applies the tuples, moves its three sums by the old and new tags of each touched carrier, and accepts the frame only when the checks below hold. This is serialize-once boundary-cut fanout [SOFTSPACE-04] applied to observers: one frame message serves every replica of the surface.

A state descriptor accompanies receipts and checkpoints. It is deterministic CBOR [RFC8949] in the conventions of [SOFTSPACE-04], with schema identifier "aquarius.liquidlight.v0", and is specified in CDDL [RFC8610]:

```cddl
LiquidLightStateDescriptor = {
  1 => "aquarius.liquidlight.v0",
  2 => provenance,
  3 => 1..32768,          ; width W, device pixels
  4 => 1..32768,          ; height H, device pixels
  5 => 3..5,              ; cell_shift
  6 => 4..12,             ; lattice_bits Lu
  7 => 7..11,             ; plate_bits Lp
  8 => 12,                ; step_budget K
  9 => int,               ; frame_epoch, signed display clock
  10 => uint,             ; world_tick
  11 => [4*4 uint],       ; observers per N3a state
  12 => bstr .size 16,    ; sum_obs, low 64 bits first
  13 => bstr .size 16,    ; sum_cell
  14 => bstr .size 16,    ; sum_plate
  15 => bstr .size 8,     ; chain, LE64
  16 => bstr .size 224,   ; IMP-9 envelope
  ? 17 => LiquidLightLedgers,
  ? 18 => LiquidLightAuditReceipt
}

provenance = "proved" / "measured" / "simulated"

LiquidLightLedgers = {
  1 => uint,              ; L1: logical world entities N
  2 => uint,              ; L1: entities moving, last step
  3 => uint,              ; L2: resident bytes, observers
  4 => uint,              ; L2: resident bytes, cells
  5 => uint,              ; L2: resident bytes, caustic plate
  6 => uint,              ; L2: resident bytes, accumulators
  7 => uint,              ; L2: resident bytes, entities
  8 => uint,              ; L2: resident bytes, ring and blocks
  9 => uint,              ; L3: observers woken, last frame
  10 => uint,             ; L3: Layer-2 records read
  11 => 0..12,            ; L3: max_steps
  ? 12 => float64,        ; L4: ns per active observer, p50
  ? 13 => tstr            ; L4: hardware and timed region
}

LiquidLightAuditReceipt = {
  1 => uint,              ; state_mismatch observers
  2 => uint,              ; PHASE_TRACK residual violations
  3 => uint,              ; Layer-2 mismatches
  4 => uint,              ; shell or CRC-17 parity errors
  5 => bool,              ; seal audit holds
  6 => float64,           ; restore_abs_err after unfold
  7 => uint,              ; leaked XOR blocks after unfold
  8 => uint,              ; free-list fragments after unfold
  9 => [2*2 uint]         ; [single-bit detected, tested]
}
```

Before a runtime presents from a received frame, a restored surface, or a checkpoint, the relying party MUST execute the checks below in order and stop on the first state_mismatch:

- (1) Check the shell and CRC-17 of every record that it will read.
- (2) Check magic, version = 0, header_bytes = 128, slab_bits = 3, step_budget = 12, and max_steps <= 12, and check that width, height, cell_shift, lattice_bits, and plate_bits equal its own lattice.
- (3) Confirm that the frame continues the previous frame: frame_epoch is one greater, and the chain field equals the chain recomputed from the received header with bytes [120, 128) replaced by the previous chain value. A frame with ANCHOR set starts a new history instead.
- (4) Check the envelope against its own running sums and the received frame header (Section 8.6, level 2).
- (5) For a restored surface or a checkpoint, run the seal audit over every carrier (level 3).
- (6) When an audit receipt is present, confirm state_mismatch = 0, zero residual violations, zero Layer-2 mismatches, zero parity errors, a seal audit that holds, restore_abs_err = 0.0, zero leaked blocks, and one free-list fragment.

A refused frame changes no displayed pixel. A receiver that applied the tuples of a refused frame applies them a second time, which restores its previous slabs exactly, and restores its previous sums. A record that fails parity on read yields zero radiance, never stale or chosen radiance. The reference core implements the records, the tuples, the frame record, the envelope, and every check above; it contains no CBOR encoder, and the receipts of this document are JSON with the same field meanings.

## 10. Measured Evidence: Glass-Shatter Proof and plato Self-Exploration {#measured}

Every figure in this section carries provenance tag "measured" and comes from the receipts of certified Run 3 of the reference implementation unless a subsection names another receipt. The host is an Apple M6 (Mac18,5) with 12 logical CPUs and 16 GiB of unified memory on OS version 27.0. Run 3 ran from 2026-12-19T00:44:24Z to 2026-12-19T01:11:27Z and was declared final before it started. Two earlier runs on the same lattices were superseded because the core changed after them; every change lies outside the timed region (the epoch tag rule of Section 5.2, presentation under rewind, the re-holding of observers rewound to vacuum, the unfold of unabsorbed boundary events, the event-log refusal, the exchange form, and one post-rewind pass per unfold).

Other sessions ran on the host during the whole run and were left running; the 1-minute load average at the start of the four backend legs was 17.52, 17.42, 21.83, and 20.14. The native compiler is Apple LLVM 21.0.0 (clang-2100.5.3.3) with -O3 -std=c11 -Wall -Wextra -Werror -ffp-contract=off, and -O0 for the parity leg. The wasm32 module is built by clang 23.1.7 with --target=wasm32 -O3 -msimd128 -mbulk-memory -fno-builtin -nostdlib and runs under node v26.15.0 (V8 14.6.202.34-node.58). The GPU path is Metal 4 (MTL4CommandQueue, MTL4CommandBuffer, MTL4ArgumentTable, MTL4Compiler), which compiles the query text as MSL 4.0 at run time, reads the arena in place from one page-aligned shared buffer, and issues one compute dispatch per batch of up to 4,096 active observers; the commit runs in the C11 core. Counts, step totals, audits, and chain values are deterministic, and timings carry the noise of a shared host.

### 10.1. Experiment and Registered Criteria {#experiment}

The Glass-Shatter experiment is a fixed script with seed 0x51a7c0ffee. It builds a glass of water from N bonded fragments (60 percent shards, 40 percent droplets) on the reference surface under one directional light, observes the cold frame, holds 3 still frames, runs 8 frames of a calm ripple, declares the intact anchor, releases every bond with one impulse, and runs 16 shatter frames of 2 world ticks each. It then undoes one frame, unfolds to the intact anchor, verifies, and replays the shatter four more times from the same anchor; the negative controls run last. The entity counts are N = 100, 1,000, 10,000, 100,000, and 1,000,000 on the 1170x2532 lattice (2,962,440 observers) and the 3840x2160 lattice (8,294,400 observers), with cell_shift 4 (16 x 16 pixel cells), Lp = 10, and a 64 MiB ring. The -O0 leg runs N = 100 and 10,000 as the parity leg.

The timed region of Stage 2 is one batch of 4,096 active observers: query, observer commit, N2 tuple, and two seal tags. Each batch keeps the minimum of its five timings (first pass and four replays), and percentiles are over batches. The criteria were fixed in the benchmark source before any run on these lattices, and the thresholds and the statistic were not changed afterwards:

- C1: the largest step count of any query in any frame is at most 12.
- C2: the full-recompute audit of every audited frame finds 0 state_mismatch observers, 0 Layer-2 mismatches, and 0 PHASE_TRACK residuals above 16 quanta.
- C3: Stage 2 p50 per active observer has largest over smallest at most 1.60 across the five entity counts and absolute log-log slope against N at most 0.05.
- C4: Stage 2 p95 largest over smallest is at most 2.00 and p99 largest over smallest is at most 3.00.
- C5: the per-entity reference (a sum over entities per pixel) has log-log slope at least 0.80 on the same scenes.
- C6: the still scene has more than 95 percent of observers in SLEEP on every still frame.
- C7: unfold to the intact anchor gives 0 differing bytes, restore_abs_err 0, 0 parity errors, 0 leaked blocks, 1 free-list fragment, a seal audit that holds, and 128 of 128 single-bit observer changes refused.
- C8: each of the five negative controls reports a count above 0.

The criteria are evaluated per backend-lattice cell over 34 runs (5 entity counts on each of 2 lattices for C11 -O3, wasm32-simd128, and Metal 4, and 2 on each lattice for C11 -O0). C1, C2, C4, C5, C6, C7, and C8 are true on all eight cells. C3 is false on one cell, C11 -O3 at 3840x2160 (Section 10.3), so that leg exited with status 1.

### 10.2. Stage 1: Equilibrium {#stage1}

On every still frame of all 34 runs the sleep ratio was 1.000000: zero observers woke, zero Layer-2 records were read, and the frame cost the fixed bookkeeping of Table 10. The calm ripple changes the caustic plate under the water surface; the woken observers are those whose plate texels changed, and the lowest sleep ratio of any ripple frame in any run was 0.980990. Criterion C6 and the charter target (more than 95 percent of observers in SLEEP) apply to the still frames. The cold frame observes every observer once.

| Lattice | N | Cold frame ms | Cold ns per observer | Still frame us | Ripple sleep ratio (min) | Track advances / max residual |
|---|---|---|---|---|---|---|
| 1170x2532 | 10^2 | 153.6 | 44.4 | 8 | 0.9891 | 30 / 1 |
| 1170x2532 | 10^3 | 151.0 | 45.4 | 8 | 0.9857 | 413 / 2 |
| 1170x2532 | 10^4 | 189.9 | 62.5 | 9 | 0.9827 | 2523 / 3 |
| 1170x2532 | 10^5 | 177.7 | 49.8 | 10 | 0.9810 | 909 / 3 |
| 1170x2532 | 10^6 | 148.3 | 47.1 | 8 | 0.9851 | 29 / 3 |
| 3840x2160 | 10^2 | 408.1 | 43.0 | 8 | 0.9900 | 170 / 2 |
| 3840x2160 | 10^3 | 432.6 | 45.4 | 9 | 0.9861 | 1444 / 3 |
| 3840x2160 | 10^4 | 548.9 | 58.4 | 10 | 0.9833 | 9179 / 4 |
| 3840x2160 | 10^5 | 890.2 | 86.4 | 8 | 0.9815 | 7685 / 4 |
| 3840x2160 | 10^6 | 740.3 | 76.4 | 13 | 0.9852 | 20 / 2 |

*Table 10: Stage 1 Equilibrium on C11 -O3 (Run 3)*

### 10.3. Stage 2: Fracture Ramp {#stage2}

No query in any frame of any run read more than 12 records, and the full-recompute audit found 0 state_mismatch observers in every audited frame. Table 11 gives the median time per active observer across the ramp, and Table 12 gives the flatness statistics of criteria C3 and C4 together with the slope of the per-entity reference.

| Backend | Lattice | 10^2 | 10^3 | 10^4 | 10^5 | 10^6 |
|---|---|---|---|---|---|---|
| Metal 4 | 1170x2532 | 66.9 | 68.6 | 69.8 | 70.3 | 71.5 |
| Metal 4 | 3840x2160 | 64.0 | 68.1 | 70.3 | 74.2 | 71.5 |
| wasm32 | 1170x2532 | 90.8 | 97.5 | 99.8 | 112.9 | 115.3 |
| wasm32 | 3840x2160 | 74.2 | 80.9 | 92.5 | 102.9 | 112.0 |
| C11 -O3 | 1170x2532 | 63.7 | 72.0 | 87.4 | 91.8 | 93.5 |
| C11 -O3 | 3840x2160 | 59.8 | 64.9 | 75.2 | 87.9 | 95.9 |

*Table 11: Stage 2 p50 ns per Active Observer, N = 10^2 to 10^6 (Run 3)*

| Backend | Lattice | p50 max/min | p50 slope | p95 max/min | p99 max/min | Reference slope |
|---|---|---|---|---|---|---|
| Metal 4 | 1170x2532 | 1.069 | 0.0069 | 1.363 | 1.419 | 0.998 |
| Metal 4 | 3840x2160 | 1.160 | 0.0134 | 1.424 | 1.397 | 0.997 |
| wasm32 | 1170x2532 | 1.269 | 0.0270 | 1.130 | 1.141 | 0.959 |
| wasm32 | 3840x2160 | 1.510 | 0.0462 | 1.397 | 1.221 | 0.958 |
| C11 -O3 | 1170x2532 | 1.467 | 0.0439 | 1.667 | 1.632 | 1.046 |
| C11 -O3 | 3840x2160 | 1.604 | 0.0542 | 1.489 | 1.347 | 1.051 |

*Table 12: Stage 2 Flatness Statistics as Measured (Run 3)*

The per-entity reference on the same scenes grows with N at log-log slope 0.958 to 1.051 on the five-point ramps. The C11 -O0 parity leg (Table 13) meets every criterion on its two-point ramps.

| Backend | Lattice | p50 ns 10^2 | p50 ns 10^4 | p50 max/min | p50 slope | Reference slope |
|---|---|---|---|---|---|---|
| C11 -O0 | 1170x2532 | 439.2 | 512.5 | 1.167 | 0.0335 | 1.104 |
| C11 -O0 | 3840x2160 | 433.8 | 482.7 | 1.113 | 0.0232 | 1.157 |

*Table 13: Stage 2 Parity Leg on C11 -O0, N = 10^2 and 10^4 (Run 3)*

Three statements follow from these tables, and they are separate claims:

- Structure: the largest number of records read by any query in any frame of any run is 12, and the bound does not depend on N.
- Time per active observer: the measured p50 rises by the ratios of Table 12 across four decades of N. The charter target of a flat per-active-observer latency independent of N is recorded as not met. Criterion C3 holds on Metal 4 (1.069x and 1.160x) and wasm32-simd128 (1.269x and 1.510x) and on C11 -O3 at 1170x2532 (1.467x), and it is false on C11 -O3 at 3840x2160 (1.604x, slope 0.0542), which exceeds both the 1.60 ratio and the 0.05 slope limits.
- Cost outside the observer: the world step, the fold, and wake resolution scale with the number of moving entities and run on one core inside the frame (Table 14). At N = 1,000,000 they take 412.4 and 610.7 ms per frame on the two lattices, longer than one 60 Hz display interval (16.7 ms). That cost is Layer-1 and Layer-2 maintenance: its work is counted in Ledger 1, its time is a separate Ledger 4 region, and it is reported in its own column.

| Lattice | N | Active peak | Mean steps | Max steps | World, fold, wake ms | Reference us per pixel |
|---|---|---|---|---|---|---|
| 1170x2532 | 10^2 | 313,392 | 10.86 | 12 | 7.1 | 1.0 |
| 1170x2532 | 10^3 | 457,489 | 10.98 | 12 | 14.4 | 11.7 |
| 1170x2532 | 10^4 | 598,796 | 11.45 | 12 | 27.0 | 113.4 |
| 1170x2532 | 10^5 | 737,221 | 11.58 | 12 | 60.7 | 987.4 |
| 1170x2532 | 10^6 | 759,650 | 11.42 | 12 | 412.4 | 15394.5 |
| 3840x2160 | 10^2 | 1,018,901 | 10.83 | 12 | 16.2 | 1.0 |
| 3840x2160 | 10^3 | 1,505,817 | 10.84 | 12 | 30.6 | 8.8 |
| 3840x2160 | 10^4 | 1,914,456 | 11.25 | 12 | 58.5 | 93.0 |
| 3840x2160 | 10^5 | 2,336,274 | 11.53 | 12 | 124.6 | 1428.8 |
| 3840x2160 | 10^6 | 2,716,713 | 11.51 | 12 | 610.7 | 13146.0 |

*Table 14: Stage 2 Observer Work and Cost Outside the Observer on C11 -O3*

The Metal 4 backend runs the query on the GPU and commits with the same C11 code as the other backends, and its p50 ratios are 1.069 and 1.160 against 1.467 and 1.604 for C11 -O3. The commit, the N2 tuple, and the seal tags are therefore close to flat in N, and most of the rise of the C11 and wasm32 numbers lies in the CPU execution of the query inside a frame. The query alone in a repeated loop (Table 15) runs with warm caches, so it measures arithmetic; inside a frame each pixel is queried once.

| Lattice | N | Resolved-edge ns | Consolidated ns | Empty ns | Mean steps |
|---|---|---|---|---|---|
| 1170x2532 | 10^2 | 24.9 | 23.7 | 10.0 | 10.86 |
| 1170x2532 | 10^6 | 79.7 | 40.8 | 13.2 | 11.42 |
| 3840x2160 | 10^2 | 21.7 | 22.2 | 10.1 | 10.83 |
| 3840x2160 | 10^6 | 70.3 | 34.0 | 11.3 | 11.51 |

*Table 15: Query Alone in a Repeated Loop (Minimum over Batches) on C11 -O3*

The reference core stores fine cells slab-major, so the 8 depth slabs of one column lie U V cells apart. A diagnostic recorded before Run 3 alternated this order with a column-major build at 3840x2160 for N = 100 and 1,000,000, in three pairs under a rule fixed before measurement; the column-major order was lower in no pair by more than the spread between repeats, and the p50 at N = 1,000,000 was 92.5 to 95.7 ns under both orders. Cell storage order is therefore not the source of the rise on the C11 -O3 3840x2160 cell, and this revision does not identify the mechanism further.

| Backend | Lattice | Run 1 | Run 2 | Run 3 (certified) |
|---|---|---|---|---|
| C11 -O3 | 1170x2532 | 0.0493, 1.522, true | 0.0451, 1.462, true | 0.0439, 1.467, true |
| C11 -O3 | 3840x2160 | 0.0448, 1.500, true | 0.0532, 1.583, false | 0.0542, 1.604, false |

*Table 16: Criterion C3 on C11 -O3 Across Runs: p50 Slope, p50 max/min, C3*

The certified lattices were measured in three runs. C3 on C11 -O3 at 3840x2160 was false in 2 of 3 runs (slope 0.0448 to 0.0542), and between runs on this shared host the slope of one cell moved by up to 0.0215. The miss is a miss of the registered criterion, recorded as measured.

### 10.4. Stage 3: Rewind and Integrity {#stage3}

In all 34 runs the unfold returned 15 of 15 frames; the observers, cells, texels, accumulators, entities, frame header, and envelope equalled their values at the intact anchor byte for byte (0 differing bytes, restore_abs_err = 0); and the runs reported 0 leaked slots, 0 parity errors, 1 free-list fragment, and a seal audit that holds. The chain value after the unfold equalled the intact-anchor value in every run, and 64 of 64 replayed frames reproduced their chain values.

Every run altered single bits and counted refusals: 128 of 128 single-bit observer changes were detected by parity and refused by the fail-closed read; 256 of 256 single-bit cell changes and 1,792 of 1,792 single-bit envelope changes were detected; and single-bit observer changes written with a recomputed valid CRC-17, which parity cannot see, were detected by the seal audit (128 of 128 at N = 100 and 8 of 8 at every other N).

Each negative_control alters one mechanism on purpose: a suppressed wake, a skipped fold, a block kept allocated, and one flipped record bit observed by parity and by the restore comparison. Every control reported a count above zero in every run, so every check above can fail.

| Lattice | N | Frames unwound | Unfold ms | Suppressed-wake state_mismatch | Fold, leak, parity, restore |
|---|---|---|---|---|---|
| 1170x2532 | 10^2 | 15 of 15 | 39 | 54,759 | 1, 1, 1, 1 |
| 1170x2532 | 10^3 | 15 of 15 | 88 | 75,865 | 1, 1, 1, 1 |
| 1170x2532 | 10^4 | 15 of 15 | 286 | 67,166 | 1, 1, 1, 1 |
| 1170x2532 | 10^5 | 15 of 15 | 726 | 77,001 | 1, 1, 1, 1 |
| 1170x2532 | 10^6 | 15 of 15 | 6855 | 45,791 | 1, 1, 1, 1 |
| 3840x2160 | 10^2 | 15 of 15 | 71 | 235,303 | 1, 1, 1, 1 |
| 3840x2160 | 10^3 | 15 of 15 | 132 | 318,776 | 1, 1, 1, 1 |
| 3840x2160 | 10^4 | 15 of 15 | 378 | 268,225 | 1, 1, 1, 1 |
| 3840x2160 | 10^5 | 15 of 15 | 1180 | 239,724 | 1, 1, 1, 1 |
| 3840x2160 | 10^6 | 15 of 15 | 8190 | 303,156 | 1, 1, 1, 1 |

*Table 17: Stage 3 Unfold and Negative Controls on C11 -O3*

### 10.5. Cross-Backend Bit-Exact Parity {#parity}

A result slot is an integer that does not depend on timing: counts, step totals, audit results, rewind checks, and the SipHash chain over every frame header, which binds the three slab sums. Two backends are bit-exact on the experiment when every slot is equal for every (lattice, N) that both ran and C1, C2, C6, C7, and C8 are true in every compared document.

| Backend | Runs | Result slots | Slots that differ |
|---|---|---|---|
| C11 -O0 | 4 | 548 | 0 |
| wasm32 | 10 | 1,370 | 0 |
| Metal 4 | 10 | 1,370 | 0 |

*Table 18: Bit-Exact Parity Against C11 -O3 (Run 3)*

The Metal 4 backend ran 171,792 dispatches. Each of its 270 audited frames was audited on the GPU and on the CPU, and 0 frames gave a different verdict. Appendix B.2 lists the chain values, which are equal on every backend that ran each cell.

### 10.6. Four Ledgers at One Scale {#ledgers-measured}

| Ledger | Measured value |
|---|---|
| 1. World entities | 1,000,000 entities (600,000 shards, 400,000 droplets); 143,382,603 deposit updates in 16 shatter frames; 0 accumulator overflow events |
| 2. Resident bytes | observers 132,710,400, cells 11,082,784, plate 16,777,216 (19.359 bytes per observer); accumulators 45,807,616; entities 64,001,024; N2 ring 67,108,864; XOR blocks peak 139,460,608 |
| 3. Observer work | 8,294,400 observers; 24,503,056 active observers in 16 frames; 24,252,138 queries; 279,085,415 query steps; mean 11.51 and max 12 steps per query |
| 4. Timing | p50 95.9 ns per active observer; world, fold and wake 610.7 ms per frame; unfold 8190 ms; seal commit 9578.1 ns |

*Table 19: Four Ledgers at 3840x2160 with N = 10^6 on C11 -O3, Kept Separate*

### 10.7. Consolidation Accuracy {#accuracy}

The accuracy study compares the 8-bit transmittance toward the observer that the Layer-2 query reports with a reference that composes, in turn, every entity covering the pixel centre. It requests 4,096 uniform random pixels of the 1170x2532 lattice per entity count and keeps those where the query reports matter; at N = 1,000,000 the debris after 16 shatter frames yields 2,500 such pixels in 62 cells. Errors are fractions of full scale, and the full-recompute audit found 0 state_mismatch observers in every study run.

| N | Pixels | Pixel mean abs | Pixel signed | Pixel p95 | Cells | Cell-mean abs | Cell-mean signed |
|---|---|---|---|---|---|---|---|
| 10^2 | 4,096 | 0.0278 | +0.0116 | 0.1490 | 256 | 0.01302 | +0.01032 |
| 10^3 | 4,096 | 0.0541 | +0.0093 | 0.2000 | 256 | 0.01162 | +0.00713 |
| 10^4 | 4,096 | 0.0759 | -0.0002 | 0.2392 | 256 | 0.00673 | -0.00027 |
| 10^5 | 4,096 | 0.0949 | -0.0086 | 0.2784 | 256 | 0.00915 | -0.00524 |
| 10^6 | 2,500 | 0.1200 | +0.0381 | 0.3490 | 62 | 0.03324 | +0.03147 |

*Table 20: Consolidation Error after 16 Shatter Frames on 1170x2532 (Fraction of Full Scale)*

The per-pixel difference includes spatial detail that a prefiltered cell does not carry, and it is a fidelity limit of this revision: inside a cell that holds several entities the query does not resolve one entity's edge. The cell-mean difference is the quantity that the independent-cover closure estimates. A single entity in a cell keeps a pixel-exact edge through the CONIC regime.

### 10.8. Upstream Driver Verification {#driver-evidence}

The driver verification replaces the browser with a recording host and runs the zero-dependency ESM driver against the real wasm32 core (95,936 bytes, 0 imports, 64 exports) under node v26.15.0. It ran 132 checks with 0 failed. No browser and no physical display took part, and every statement below is one or more of those checks.

- Contract: across an event storm of 468 notifications (input, viewport, scroll, resize, timers, and worker replies), the count of writes to display memory outside a frame callback was 0, and the driver presented 34 times in 43 frames on 43 requests, at most once per display opportunity, with 9 idle frames. A cold frame on 1170x2532 woke every observer once, read at most 12 records per query, and took 277.8 ms in wasm32.
- Rewind: a rewind through the driver unwound 40 frames and returned display memory byte for byte, with the header chain equal to the anchor chain.
- Visible rectangle: with floating chrome over the lower rows, 280,800 held observers were written zero times while hidden, and after the reveal the surface equalled the unobstructed one with 0 held observers and an exact audit.
- Persistence: a stored surface of 780x1688 device pixels (133,890,048 bytes) restored with one write and zero observers woken, and 96 of 96 single-bit changes to a stored lattice (32 each in observers, cells, and plate) were refused.
- Sites: the aquariuslab.org and colony.technology surfaces sealed 126,287,872 bytes and stored 2,423,820 bytes; the second load restored with 1 frame, 1 write, and 0 observers woken; a scroll re-deposited only the moved slabs (5,064 deposits) and presented one bounded 608x1376 rectangle; and the layout feed used 53 deposits to build and 50 to move one slab.
- Adapters: nine targets (glass, water, beach, brot, fluid, denserender, jolt, aquariuslab.org, and colony.technology) registered 42 integration points checked against source copies and 5 host-bound site seams declared by interface; zero adapters write pixels directly.

### 10.9. Targets Not Met and Limits of the Evidence {#misses}

- Not met: bounded per-active-observer latency independent of N. The step count is at most 12 for every query at every N (structural), while the measured time per active observer rises by the ratios of Table 12; criterion C3 is false on C11 -O3 at 3840x2160.
- Not met: a 224-byte seal commit in 333 ns, the figure of the project charter. A full envelope commit measured 6,968.8 to 13,927.2 ns on the C11 -O3, wasm32, and Metal 4 runs (38,519.5 to 50,261.7 ns at -O0). The rebuild runs 48 SHA-256 compressions in portable C and two SipHash-2-4-128 evaluations once per frame (Section 8.5), and its cost does not depend on lattice size or entity count. The O(changed) part of the seal, two carrier tags per changed carrier, sits inside the Stage 2 timed region.
- One machine: timings come from a shared host and carry its noise; counts, steps, audits, and chain values do not.
- One scene family: the step bound is structural, and the timings are those of the glass-of-water scene.
- The driver was verified in a recording host under node; no browser and no physical display took part.
- Wall-plug power was not metered.

### 10.10. Checker-Verified Law Discovery (Phase 3 plato Self-Exploration) {#plato}

Phase 3 ran a plato law-discovery loop on the core (one run, seed 0x504C41544F4C4C31). Each candidate law comes from a full grid of a seeded family, including the false neighbours of each true law, and each trial runs inside one isolated N5 speculative cavity: the lattice is brought to rest, an anchor is declared, a snapshot of every slab is taken, the trial runs, and the cavity is unfolded. A cavity is accepted only when the observers, cells, plate, accumulators, entities, frame header, and envelope equal the snapshot byte for byte, the seal audit holds, and the parity scan finds zero errors. The checkers read raw state through the public interface and share no code with the proposer. A candidate survives when it held in every trial and at least one trial exercised it.

The run evaluated 357 candidates: 53 survived, 304 were rejected, and 0 were vacuous. The planted false claims were rejected 4 of 4 and the planted true claims survived 3 of 3. Trials entered 5,592 cavities and 5,592 were exact after the unfold, with 0 state_mismatch, 0 seal audit failures, and 0 parity errors, over 18,498 frames and 5,509 audits. The runner built at -O0 and at -O3 produced byte-identical transcripts and receipts, and the transcript has SHA-256

```ascii-art
  55b95be51c71223df7924cc9cb420069e3fdeed451c34e15dcbcb0feda194788
```

| Family | Candidates | Survivors | Rejected | Trials |
|---|---|---|---|---|
| Da'at equilibrium | 67 | 6 | 61 | 201 |
| Depth-slab exchange views | 85 | 9 | 76 | 5,384 |
| Horizon laws | 31 | 16 | 15 | 47 |
| Conserved lane sums | 168 | 18 | 150 | 1,008 |
| Commutation | 6 | 4 | 2 | 36 |
| Total | 357 | 53 | 304 | 6,676 |

*Table 21: Phase 3 Candidate Families (One Run, Seed 0x504C41544F4C4C31)*

Laws that survived include the following:

- Da'at equilibrium: for D_t, the set of observers whose record is unchanged by both the forward step t to t + 1 and the reverse step t to t - 1, D_t equals the set of observers in SLEEP at t - 1, t, and t + 1. A driver can skip D_t from the N3a fields alone, and the planted claim "D_t is the set of observers that sleep at t" is rejected.
- Horizon laws: one frame of k world ticks equals k frames of one tick for k in {2, 3, 4, 8}; under the calm ripple, p world ticks return every accumulator, entity, and audited observer bit exactly when p is a multiple of 8; and at rest h frames with zero ticks wake 0 observers and change 0 slab bytes for every h tested up to 32.
- Depth-slab exchange views: view T_m reads slab (s XOR m) at depth s, and the seven non-trivial views form the group (Z/2)^3 on the accumulators (a planted true claim). Exact view invariance of the observed radiance is rejected for every material class. For pure absorbers every view survives within 1 quantum of 1023 per channel in 64 of 64 trials, because the query truncates after each slab and truncated products do not commute in the last bit. One further view (m = 1) survives within 1 quantum for the glass class, and this revision has no explanation for it; it is the first candidate to test on more worlds.
- Conservation and commutation: a whole-pixel slide along u conserves 14 accumulator lane sums (covered area, the first moment across the slide, the three normal components, optical depth per channel, deflection, scattering, variance, and emission per channel), and a tumble with the centre fixed conserves the lens and emission lanes; two deposits commute, a deposit and its removal cancel, a deposit commutes with a world step of other matter, and the fracture impulse commutes with a deposit elsewhere.

The absorber law of the slab-exchange family is restated as the standalone capsule c95-liquidlight-slab-exchange (prefix llx): a column of 8 slabs composed in Q16 with truncation has the same transmittance in every exchange view within 7 units of 2^-16, at most 1 quantum of a 10-bit code, and an emissive column is refused through the invariant path. Its local contract check reported 0 contract errors for a 5,278-byte kernel and a 4,183-byte harness, and the harness printed "llx columns=20000 views=7 max_units_below_real=5.269 max_view_units=4 max_code_quanta=1 emissive_refused=1999/2000 PASS" in 0.204 s. The capsule was not applied to the aquariuslab/computer growth pipeline in this revision.

The runner exposed one defect of the core: an unfold with no frame since the anchor left boundary events in the accumulators. The correction preceded Run 3, and every number in this document comes from the corrected core. Survivors are empirical results with zero counterexamples in the recorded trials on small worlds (256 x 256 and 512 x 512 observers); none is a proof. The U(32) monad views named in the project charter were not ported; the view family studied here is the integer group (Z/2)^3.

## 11. Implementation Status {#implementation-status}

This section records the status of known implementations of the architecture and wire format defined by this specification at the time of posting, in accordance with [RFC7942]. The reference implementation is liquidlight revision 00:

- Reference core (native/liquidlight_core.h, native/liquidlight_core.c, native/liquidlight_query.h, native/liquidlight_tables.h): strict ISO C11 with zero external dependencies and zero floating-point operations. It implements every layout, the three layers, the wake transitions, the rewind, the seal, and every verification level of this document, compiles with zero warnings under -O3 -std=c11 -Wall -Wextra -Werror -ffp-contract=off, and passes 105 of 105 core checks with byte-identical -O0 and -O3 transcripts. Its SHA-256 and SipHash-2-4-128 answers agree with independent oracles on 25 of 25 vectors (Appendix B.1).
- wasm32 core (wasm/liquidlight_core.wasm): the same source compiled with --target=wasm32 -O3 -msimd128 -mbulk-memory -fno-builtin -nostdlib; 95,936 bytes, 0 imports, 64 exports.
- Metal 4 backend (native/liquidlight_metal.mm): compiles the query text at run time and runs it on the GPU through the Metal 4 command model, with the classic command queue as a recorded fallback; the core commits and audits the samples.
- Verification suite and benchmark hosts (tests/test_core.c, tests/bench_glass_shatter.c, tests/bench_glass_shatter_wasm.mjs) and the accuracy study (tests/accuracy_study.c): produce the evidence of Section 10.
- Browser driver (driver/liquidlight-driver.mjs): one zero-dependency ESM module that implements the presentation contract of Section 7 over the wasm32 core, verified in a recording host (Section 10.8).
- Adapters (driver/adapters/): integration code for glass, water, beach, brot, fluid, denserender, jolt, aquariuslab.org, and colony.technology. No target repository was changed, built, or deployed, with host-bound site seams declared against the live site interface. No softshell adapter exists in this revision.
- Exploration runner (tests/plato_liquidlight_explore.c): the law-discovery loop of Section 10.10; its results lie outside the normative text.

Limits of this revision, stated so that no reader has to infer them:

- The camera is orthographic and fixed during a run; a camera change holds every observer for one exact query.
- Depth has 8 slabs, and matter inside one slab of one column composes without order.
- The reference surface is one plane under one directional key light; the caustic plate carries shadow and one focusing term, and light that reaches matter is not shadowed by other matter.
- Refraction displaces the reference surface behind matter and does not displace other matter.
- A cell that holds several entities stores their mean optical effect, so a pixel inside it reads a value prefiltered at the cell pitch (Section 10.7).
- The world step, the fold, and wake resolution run on one core inside the frame, and their cost scales with the number of moving entities (Section 10.3).
- One anchor exists at a time, so speculative cavities do not nest.
- The boundary event log holds 4,096 events between anchors; a client that needs more uses the exchange form and keeps its own history.
- The driver writes one bounding rectangle per frame, which can cover addresses that did not change.
- The frame message of Section 9 was not exercised between two processes; the frame record and the checks that it relies on were.

## 12. Security Considerations {#security}

Integrity has two tiers with different reach. The unkeyed CRC-17 and the shell test detect every alteration of weight 1 through 5 of a record without a key, so any reader refuses an altered record before using it. The parity is linear and public, so it does not stop a deliberate substitution of one valid record for another. The keyed, position-bound additive sums do: replacing, moving, or swapping carriers changes a sum unless tags collide under a key the altering party does not hold, which rests on SipHash-2-4-128 behaving as a pseudorandom function under the secret key [SIPHASH].

An additive sum is only as strong as the secrecy of its key. When the configured seal key is all zero bytes, the reference core selects a fixed public default key, and the sums then detect accidental alteration only. A deployment that needs keyed integrity MUST configure a secret 128-bit seal key and MUST keep that key, and the seal audit, on the verifying side of the boundary when the producer is not trusted. A surface that runs inside a web page shares its memory with that page, so there the seal protects against alteration at rest and in transit and against a nonconforming peer that sends frames, and it does not protect against code that runs with the surface's own authority. The frame header chain uses a public key and binds order and content for comparison; authentication comes from the envelope MAC.

A replayed or reordered frame fails the epoch and chain checks of Section 9. A frame that claims more than 12 steps fails the header check, which bounds the work that a nonconforming peer can force on the observer loop. A restored surface that fails the seal audit MUST NOT be presented. The fail-closed read clears its outputs before it checks, so a caller that ignores the return value presents black, never stale or chosen radiance.

Wake activity follows what changes on the display: the N3a states and the dirty rectangle of a frame reveal which pixels changed and when, as the physical display panel does. A deployment that treats the timing of visual changes as sensitive SHOULD hold a constant presentation cadence at the driver.

Resource limits are fixed at initialization: the arena, the entity capacity, the ring budget, and the event-log capacity. An input that exceeds one of them is refused with an error code and changes no state, and the visible rectangle bounds observation work to visible addresses. The presentation contract of Section 7 is also a safety property: because only the frame callback writes display memory, after the envelope commits, no input handler, timer, or network reply can show a frame that the seal has not committed.

## 13. IANA Considerations {#iana}

This document has no IANA actions. Registration of a CBOR tag and a media type for "aquarius.liquidlight.v0" descriptors is deferred to a future revision, in coordination with the "aquarius.softspace.v2" schema of [SOFTSPACE-04].

## 14. References {#references}

### 14.1. Normative References

- [RFC2119] Bradner, S., "Key words for use in RFCs to Indicate Requirement Levels", BCP 14, RFC 2119, DOI 10.17487/RFC2119, March 1997, <https://www.rfc-editor.org/info/rfc2119>.

- [RFC6234] Eastlake 3rd, D. and Hansen, T., "US Secure Hash Algorithms (SHA and SHA-based HMAC and HKDF)", RFC 6234, DOI 10.17487/RFC6234, May 2011, <https://www.rfc-editor.org/info/rfc6234>.

- [RFC8174] Leiba, B., "Ambiguity of Uppercase vs Lowercase in RFC 2119 Key Words", BCP 14, RFC 8174, DOI 10.17487/RFC8174, May 2017, <https://www.rfc-editor.org/info/rfc8174>.

- [RFC8610] Birkholz, H., Vigano, C., and Bormann, C., "Concise Data Definition Language (CDDL): A Notational Convention to Express Concise Binary Object Representation (CBOR) and JSON Data Structures", RFC 8610, DOI 10.17487/RFC8610, June 2019, <https://www.rfc-editor.org/info/rfc8610>.

- [RFC8949] Bormann, C. and Hoffman, P., "Concise Binary Object Representation (CBOR)", STD 94, RFC 8949, DOI 10.17487/RFC8949, December 2020, <https://www.rfc-editor.org/info/rfc8949>.

- [SIPHASH] Aumasson, J.-P. and Bernstein, D. J., "SipHash: a fast short-input PRF", Progress in Cryptology, INDOCRYPT 2012 Lecture Notes in Computer Science Vol. 7668, pp. 489-508, 2012.

- [SOFTSPACE-04] lmtlssss, "softspace and softerspace: Boundary-Locked and Nested Reversible State Spaces, Nested softspace Thinking, Pure-softspace Training, Boundary-Cut Fanout, and Verifiable Cavity Memory", Internet-Draft draft-lmtlssss-softspace-04, 17 December 2026, <https://datatracker.ietf.org/doc/html/draft-lmtlssss-softspace-04>.

### 14.2. Informative References

- [AQUARIUS-220] lmtlssss, "aquarius: Exact Reading and Writing in a Closed Circulation (Version 2.2.0)", DOI 10.5281/zenodo.24958314, December 2026, <https://doi.org/10.5281/zenodo.24958314>.

- [BENNETT1973] Bennett, C. H., "Logical Reversibility of Computation", IBM Journal of Research and Development Vol. 17, No. 6, pp. 525-532, November 1973.

- [HTML] WHATWG, "HTML Living Standard", <https://html.spec.whatwg.org/>.

- [IEEE754] IEEE, "IEEE Standard for Floating-Point Arithmetic", IEEE Std 754-2019, July 2019.

- [ISO11898] ISO, "Road vehicles - Controller area network (CAN) - Part 1: Data link layer and physical signalling", ISO 11898-1:2015, December 2015.

- [PORTERDUFF1984] Porter, T. and Duff, T., "Compositing Digital Images", Computer Graphics (SIGGRAPH 84 Proceedings) Vol. 18, No. 3, pp. 253-259, July 1984.

- [RESIZE-OBSERVER] W3C, "Resize Observer", W3C Working Draft, <https://www.w3.org/TR/resize-observer/>.

- [RFC7942] Sheffer, Y. and Farrel, A., "Improving Awareness of Running Code: The Implementation Status Section", BCP 205, RFC 7942, DOI 10.17487/RFC7942, July 2016, <https://www.rfc-editor.org/info/rfc7942>.

- [SCHLICK1994] Schlick, C., "An Inexpensive BRDF Model for Physically-based Rendering", Computer Graphics Forum Vol. 13, No. 3, pp. 233-246, 1994.

- [SKILLING2004] Skilling, J., "Programming the Hilbert Curve", AIP Conference Proceedings Vol. 707, pp. 381-387, 2004.

- [TOKSVIG2005] Toksvig, M., "Mipmapping Normal Maps", Journal of Graphics Tools Vol. 10, No. 3, pp. 65-71, 2005.

## Appendix A. Reference Query and Fixed-Point Arithmetic {#appendix-query}

This appendix is normative. It summarizes the reference query and the integer arithmetic of the Layer-2 projection and fold, so that an implementation can reproduce the audited bits and the cell records of Section 6 bit for bit.

### A.1. Normative Text {#appendix-text}

The normative text of the query is native/liquidlight_query.h together with its tables native/liquidlight_tables.h, written once in the common subset of ISO C11 and the Metal Shading Language with 32-bit integers only. The C11 core includes the text directly, and the Metal backend compiles the identical text at run time, so parity is a property of the text. The texts of revision -00 have these SHA-256 digests:

```ascii-art
  native/liquidlight_query.h
  5a4c7fec2744aa169a9aa344618c7b6539fa68451163f914b776de1ac50d9426
  native/liquidlight_tables.h
  689c9674173dca62934125a5000a589559f2db2faba1b97e1b6f9da9baebf9e7
  native/liquidlight_core.h
  bd768720cc332ece2fb1094a3d8b831dbbc7e99e38c3f8ef002453f2c19fc9a7
```

Where this appendix and the text differ, the text governs.

### A.2. Lookup Tables {#appendix-tables}

The tables are normative as the integer literals of native/liquidlight_tables.h. The formulas below reproduce every literal with rounding to the nearest integer. Exactly one entry lies on a rounding tie, EXP2[32] = 65535 / 2, and both common tie rules (half up and half to even) round it to 32768, so either rule reproduces every literal.

```ascii-art
  EXP2[i]    = round(65535 2^(-i/32)), i = 1..254;
               EXP2[0] = 65536, EXP2[255] = 0              (Q16)
  NZ[k]      = round(sqrt(max(0, 127^2 - (128 k + 64)))), k = 0..255
  POW5[i]    = round(255 (1 - i/127)^5), i = 0..127
  SPEC[128 j + i] = round(255 (i/127)^(2^(9 - j))),
               j = 0..7 (variance level), i = 0..127
  GAIN[j]    = round(256 2^(-j/2)) = 256 181 128 91 64 45 32 23
  GAMMA[i]   = round(255 (i/1023)^(1/2.2)), i = 0..1023
  NLOG2[i]   = round(8192 (-log2((256 + i) / 512))), i = 0..256
  EXP2F[i]   = round(65536 2^(-i/256)), i = 0..256
  SIN1024[k] = round(16384 sin(2 pi k / 1024)), k = 0..1023
```

EXP2, NZ, POW5, SPEC, and GAIN serve the query. GAMMA serves the present buffer, NLOG2 and EXP2F serve the projection and fold, and SIN1024 serves Layer 1 only.

### A.3. Query Outline {#appendix-outline}

The query reads the frame constants of the display opportunity: the lattice shape, the level offsets, the plate scales su and sv, the base irradiance E0 (Q4.8), the key-light direction and half vector (Q7), the key-light radiance and the lower and upper environment radiance (65535 = display full scale), the checker and grid albedo of the reference surface, the per-channel dispersion gain (Q8, at most 280), and the deflection bound defl_max (Q4 device pixels, at most 1,024). In the outline, c ranges over the three channels and every operation is unsigned 32-bit or signed 32-bit integer arithmetic.

```pseudocode
observe(x, y):
  b = 1 << cs;  cu = x >> cs;  cv = y >> cs
  xq = 2 (x mod b) - (b - 1);  yq = 2 (y mod b) - (b - 1)
  T[c] = 65535;  L[c] = 0;  du = dv = 0;  steps = 0
  for s = 0 .. 7:                                 # at most 8 steps
    C = fine cell (cu, cv, s);  steps += 1
    if C.regime = VACUUM: continue
    cov = coverage(C, xq, yq)                     # 0..255
    if cov = 0: continue
    n = (C.nu, C.nv); if CONIC and lens != 0, add the conic
        gradient shifted right by lens - 1, clamp to -127..127
    nz = NZ[(nu^2 + nv^2) >> 7]
    F  = C.eta != 0 ? 10 + ((245 POW5[nz]) >> 8) : 0
    lobe = (SPEC[128 (C.var >> 4) + ndh] GAIN[C.var >> 4]) >> 8
    for each c:
      sh = (F (env_c + ((key_c lobe) >> 8))) >> 8
         + (C.sigma (((key_c >> 2) ndl) >> 7)) >> 8
         + 2048 C.Le_c
      L[c] += (T[c] ((cov min(sh, 65535)) / 255)) >> 16
      t = EXP2[C.tau_c]
      if C.regime = CONIC: t = (t (255 - F)) / 255
      T[c] = (T[c] (((255 - cov) 65535 + cov t) / 255)) >> 16
    if C.eta != 0:
      du += fl(cov C.eta nu, 13);  dv += fl(cov C.eta nv, 13)
    if T[c] = 0 for every c: break
  if a covered cell had sigma != 0:               # 1 step
    A = level-4 ancestor of the first such cell;  steps += 1
    for each c:
      amb = (A.alpha (((A.sigma (key_c >> 4)) >> 8)
            + 2048 A.Le_c)) >> 8
      L[c] += (w_c min(amb, 65535)) >> 16
    dep = hil4[(slab << 8) | (v4 << 4) | u4] AND 0xFFF;  valid = 1
  if T[c] != 0 for some c:
    (du, dv) = clamp((du, dv), -defl_max, defl_max)
    if du = 0 and dv = 0:                         # 1 step
      E[c] = (plate[texel(x, y)].lane[c] AND 0xFFF) XOR E0_c
      steps += 1
    else:                                         # 3 steps
      for each c:
        p = clamp((x, y) + fl(fl((du, dv) disp_c, 8), 4))
        E[c] = (plate[texel(p)].lane[c] AND 0xFFF) XOR E0_c
        mask |= 1 << sector(texel(p));  steps += 1
    k[c] = (T[c] albedo_c) / 255;  L[c] += (k[c] E[c]) >> 8
    khat[c] = (15 k[c] + 65534) / 65535
  return min(L[c] >> 6, 1023), dep, valid, mask, khat, steps
```

Here ndh and ndl are the clamped dot products, divided by 2^7, of the local normal (nu, nv, nz) with the half vector and with the key-light direction; env_c interpolates the lower and upper environment radiance by clamp(127 - nv, 0, 254); the albedo is sampled at the pixel, or at the green tap under refraction; the lobe weight w_c of the first scattering cell is (T[c] >> 8) ((cov sigma) >> 8) with T[c] taken in front of that cell; and the conic gradient of a resolved droplet is (2 q_a xq + q_b yq + b q_d, q_b xq + 2 q_c yq + b q_e), added to (nu, nv) unshifted when lens = 1.

### A.4. Sample Format {#appendix-sample}

A query returns three words. An external query backend delivers the same three words per active observer, in active-list order, and the core commits them:

| Word | Bits | Field |
|---|---|---|
| w0 | [9:0], [19:10], [29:20] | radiance R, G, B |
| w0 | [30] | SHARP: the walk crossed a covered CONIC cell |
| w0 | [31] | MULTI: the plate was read through refraction |
| w1 | [11:0] | dependency cell key |
| w1 | [19:12] | caustic sector mask |
| w1 | [31:20] | floor sensitivity: R [23:20], G [27:24], B [31:28] |
| w2 | [0] | dependency cell valid |
| w2 | [4:1] | steps |
| w2 | [5] | matter: some covered cell was found |
| w2 | [15:8], [23:16], [31:24] | column transmittance T >> 8 per channel |

*Table 22: Query Sample Words*

The audited payload of the observer is P[29:0] = w0[29:0], P[41:30] = w1[11:0], P[42] = w2[0], P[50:43] = w1[19:12], and P[62:51] = w1[31:20]. SHARP and MULTI select DISCONTINUITY (Section 6.3.2), and the steps field feeds max_steps.

### A.5. Projection and Fold Arithmetic {#appendix-arith}

The projection pi and the fold phi of Section 6.2.2 use the helpers below. Division truncates toward zero, rnd(s, d) = (s + d / 2) / d for unsigned s and d, and clamp limits a signed field to -127..127.

```pseudocode
nlog2(x):                     # -log2(x / 65536) 8192, x in 1..65536
  if x >= 65536: return 0
  n = bit length of x;  m = x << (16 - n)        # 32768..65535
  i = (m - 32768) >> 7;  f = (m - 32768) AND 127
  a = NLOG2[i];  d = a - NLOG2[i + 1]
  return (16 - n) 8192 + a - ((d f + 64) >> 7)

exp2n(lam):                   # 65536 2^(-lam / 8192)
  o = lam >> 13;  r = lam AND 8191
  if o >= 17: return 0
  i = r >> 5;  f = r AND 31
  a = EXP2F[i];  d = a - EXP2F[i + 1]
  return (a - ((d f + 16) >> 5)) >> o

tau_from_mean(T, alpha):      # T in Q16, alpha in 0..255
  if alpha = 0: return 0
  t = clamp to 1..65536 of (255 T - (255 - alpha) 65536) / alpha
  return min(255, (nlog2(t) + 128) >> 8)

toksvig(v, nu, nv, nw, wt):
  if wt > 0:
    rr = min(256, 256 (nu^2 + nv^2 + nw^2) / (16129 wt^2))
    v = v + (((256 - rr) 127) >> 8)
  return min(127, v)

count_class(n): 0 if n = 0; 1 if n = 1; 2 if n < 4; 3 if n < 16;
  4 if n < 256; 5 if n < 4096; 6 if n < 65536; 7 otherwise

pi(A):                        # A: fine accumulators, CA = 256 b^2
  if A.n <= 0 or A.area = 0: return VACUUM
  alpha = min(255, (255 A.area + CA / 2) / CA)
  tau_c = min(255, rnd(A.tau_c, A.area))
  Le_c  = min(31, rnd(A.le_c, A.area))
  eta   = min(255, rnd(A.eta, A.area))
  sigma = min(255, rnd(A.sigma, A.area))
  nu = clamp(A.nu / A.area);  nv = clamp(A.nv / A.area)
  var = toksvig(rnd(A.var, A.area), A.nu / 256, A.nv / 256,
                A.nw >> 8, A.area >> 8)
  cc = count_class(A.n)
  if A.n = 1:
    regime = CONIC;  q = clamp(A.q)
    amp = min(127, A.amp);  lens = min(15, A.lens)
  else:
    alpha = min(255, ((65536 - exp2n(A.kap)) 255 + 32768) >> 16)
    tau_c = tau_from_mean(exp2n(A.lam_c), alpha)
    q_d = clamp(3 alpha A.mx / (2 A.area b))
    q_e = clamp(3 alpha A.my / (2 A.area b))
    regime = SOLID if alpha = 255 and q_d = q_e = 0, else SOFT

meanT_c(C):                   # Q16 mean transmittance of a cell
  t = EXP2[C.tau_c]
  if C.regime = CONIC: t = (t (255 - F(C))) / 255
  return ((255 - C.alpha) 65536 + C.alpha t) / 255

phi(l, u, v, s):              # parent; ns = 1 for l >= 3, else 2
  for each lateral child position (i, j) in {0, 1} x {0, 1}:
    Tp_c = 65536;  clear = 255
    for each non-VACUUM child C at (2u + i, 2v + j), ns slabs:
      W += C.alpha;  sums += C.alpha x (Le, eta, sigma, var,
           nu, nv, NZ[(C.nu^2 + C.nv^2) >> 7]);  cnt += CNT[C.cc]
      Tp_c  = (Tp_c meanT_c(C)) >> 16
      clear = (clear (255 - C.alpha) + 127) / 255
    apos = 255 - clear;  asum += apos;  Ts_c += Tp_c
    add apos to left or right (by i) and top or bottom (by j)
  if every child is VACUUM or W = 0: return VACUUM
  alpha = min(255, (asum + 2) >> 2);  if alpha = 0: return VACUUM
  tau_c = tau_from_mean((Ts_c + 2) >> 2, alpha)
  Le_c, eta, sigma = rnd(sum, W);  nu, nv = clamp(sum / W)
  var = toksvig(rnd(sum var, W), sum nu, sum nv, sum nz, W)
  q_d = clamp((right - left) / 4);  q_e = clamp((bottom - top) / 4)
  regime = SOLID if alpha = 255 and q_d = q_e = 0, else SOFT
  cc = count_class(cnt)
CNT = 0, 1, 2, 4, 16, 256, 4096, 65536
```

F(C) is the interface loss of Appendix A.3 evaluated at the cell's own normal. Children outside the level bounds and VACUUM children contribute nothing. A recomputed cell keeps its stored epoch when its content is unchanged (Section 5.3).

## Appendix B. Reference Values {#appendix-values}

### B.1. Primitive Vectors {#appendix-vectors}

The message m is the 200 bytes m[i] = (7 i + 3) mod 256, and the SipHash key is the 16 bytes 00 01 02 ... 0f. For each length n the lines below give SipHash-2-4-128(key, m[0..n)) and, on the next line, SHA-256(m[0..n)). The last pair gives the Merkle16-SHA256 root of m[0..192), the shape of payload_merkle16. The reference core produced these values, and independent oracles (Python hashlib for SHA-256 and the Merkle root, and OpenSSL for SipHash-2-4-128) agreed on 25 of 25.

```ascii-art
  n    SipHash-2-4-128, then SHA-256 on the next line
  0    a3817f04ba25a8e66df67214c7550293
    e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855
  1    152ed8801e71b0369036fdf752c9822e
    084fed08b978af4d7d196a7446a86b58009e636b611db16211b65a9aadff29c5
  7    4dc8ec25a19cab4636d44872e4e8d6ff
    ab764db46a4b504f034619a51475e900366a04738693b13a742845930daf74e4
  8    c38b6777a9d63d87a62e1582170fce58
    0865c1be255b33b69c4c1b7df3646cd2b7feab36f595044ab191176f1668d9ad
  15   a7a5d0ed3edc27c112b49a5213dcf5ee
    98b03249d75e642ef41f16fc71486ea85b551fc8c90324be773d3967852f790c
  24   df3a613c85c227567b7bdcd0eb7f1847
    73281455a5e6186744d4ddbb1d5a10958c9d8e34f150c9f8912eaa4b8f3996ad
  55   f181ab1f639d2579c277f6a415253725
    e7313d333c272e639f790978283f9eb392e843d0f29b7016828bb1daa4aac70b
  56   bd0566ee17d36b47a7a71188d3769e49
    4324d65f3c103567f5589c710bc08f8523f929a9272e3af36fc968e52abc6c27
  64   4c1e0601fbd7edb654065027d246e47e
    39e3d7b6b5d075d37d053ad89b24b41bef4f3c29760c84447cab3f3be1882241
  144  868d1c465486b8a449f2fddfb4bdf647
    01a4b7965629e3a2ec0a5abb04e129c54b384c6388666e5c0608a45579a59e18
  192  b0c6fe46ff12c1f7c802f0dc94eec18a
    ec6732214091fa8455ee2251fb756475b04ec62610fbceaa64218a11faf571cd
  200  511a87309c0e5105d3e7a542c00efd4e
    2c7e18c942ef065b526a2d4e5546283749cd3ddfb51d8fc71f42717363685f46

  Merkle16-SHA256(m[0..192))
    3bd659135c470286019c1dd46385ece10c91bf12e8844e702d0602ce2d5e3f82
```

### B.2. Frame Header Chain Values {#appendix-chains}

Every backend that ran a cell of the Glass-Shatter experiment (Section 10.1) produced the chain values below: after the cold frame, at the intact anchor, and after 16 shatter frames. The value after the unfold and the value at the end of the run equal the intact-anchor value in every cell. Each value prints the 64-bit chain integer in hexadecimal, most significant digit first; the header stores it as LE64. Reproducing these values requires the reference Layer 1 and the reference scene as well as the layouts of this document.

| N | Cold frame | Intact anchor | After 16 shatter frames |
|---|---|---|---|
| 100 | a3cf844fd03eb199 | f4d8eda79c108ed4 | d3c4271c847fa30e |
| 1,000 | 6d45faf4b24ad9c0 | 2a7131acdc05b1e7 | 6c34e7dbcd7991b0 |
| 10,000 | d0520a8a24606dc5 | b67588963e20691c | 43725cfdfce171ce |
| 100,000 | 58e507b91b4d6055 | f4f1e47640ac4124 | 54bf0235a974d832 |
| 1,000,000 | 1fb1c4d5ccbc0192 | 031b438960de0432 | 26f742b66c5e1bfc |

*Table 23: Frame Header Chain Values on 1170x2532 (Hexadecimal)*

| N | Cold frame | Intact anchor | After 16 shatter frames |
|---|---|---|---|
| 100 | ede080b3b1490dd3 | 83430c1a636819c0 | 556ea53a872c6306 |
| 1,000 | 0f5cd33772b9f936 | 21a9f17ca7b69aa5 | f83566ddb8fcdc5b |
| 10,000 | 9e839369781141a4 | 55e1f96c34863493 | e18dcb0b0c6272cd |
| 100,000 | 205a451f9541bbc0 | 307dc4cb36ff0033 | f3c887b5f7813785 |
| 1,000,000 | 488fafb8b630ee71 | b533efcf7a804a15 | 570dc26ba25f5e8e |

*Table 24: Frame Header Chain Values on 3840x2160 (Hexadecimal)*

## Author's Address {#authors-addresses}

lmtlssss
colony.technology
Email: lmtlssss@colony.technology
