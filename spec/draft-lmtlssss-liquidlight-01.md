# draft-lmtlssss-liquidlight-01

**title:** `liquidlight`: display-observer optical transport bound to nested kinetic collision fronts, `n3a = 0` school sleep, and `grp1` concentric round-point plates over `softspace` and `softerspace`

**author:** `lmtlssss` (`colony.technology`, `lmtlssss@colony.technology`)
**version:** `01` (`draft-lmtlssss-liquidlight-01`)
**date:** `2026-12-20`
**category:** informational internet-draft
**status:** revision `01` extending posted `draft-lmtlssss-liquidlight-00` (submission `174573`, doi `10.5281/zenodo.25454009`) with `lean 4.35.0` formal proofs (`proofs/lean/kinetic_school.lean`) and normative bindings to `draft-lmtlssss-softspace-05` and `draft-lmtlssss-highwayman-00`.

## abstract

this document specifies revision `01` of `liquidlight`, a display-observer optical transport primitive, wire format, and boundary-cut presentation protocol over `softspace` and `softerspace` (`draft-lmtlssss-softspace-05`). revision `00` (`draft-lmtlssss-liquidlight-00`, submission `174573`, doi `10.5281/zenodo.25454009`) established the three-layer display-observer architecture in zero-float iso `c11`, `0`-import `wasm32-simd128`, and apple metal `4`: layer `1` reversible world cavities, layer `2` display-bounded `32`-byte `liquidlightcell32` transport cells and `16`-byte `liquidlightplate16` caustic plates, and layer `3` persistent `16`-byte `liquidlightobserver16` device-pixel observers executing at most `k = 12` layer-2 reads per active query with `n2` involutory rewind (`restore_abs_err = 0.0`) and `224`-byte `imp-9` incremental seals.

revision `01` (`doi 10.5281/zenodo.25464699`) binds `liquidlight` directly to nested kinetic data structures with local collision certificates inside infinite dyadic `softerspace` charts. three-rule school-of-fish pod alignment spans dynamic `n5` clusters in unified `pulsar` (`v1.0.0`, doi `10.5281/zenodo.25465349`, `git.colony.technology/pulsar`, `github.com/aquariuslab/pulsar`, uniting hosted open-weight models and native innerface computation grounded in `aquarius 2.2.2`, doi `10.5281/zenodo.25464866`). generative-law trajectories separate cleanly from sparse `n2` shannon surprise, while `highwayman` `grp1` concentric round-point plates (`draft-lmtlssss-highwayman-00`, doi `10.5281/zenodo.25464654`) carry the zero-language lateral line. quiescent certified pod cavities stay at `n3a = 0` sleep: zero deposits, zero observer wakeups, and zero display frames. active collision fronts and `grp1` circular plates illuminate strictly inside the `k = 12` structural read budget. every kinetic, sleep, alignment, shannon-surprise, and pod-confinement invariant is verified in `lean 4.35.0` under `proofs/lean/` (`6` modules, `57` theorems and lemmas, `0` `sorry`, standard axioms only), and `aquarius.liquidlight.v1` extends `aquarius.liquidlight.v0` backwards-compatibly with optional cddl keys `19` and `20`.

## 1. introduction and revision `01` scope

a display panel forms a fixed lattice of `W x H` physical device pixels known before simulation starts (`2,962,440` observers at `1170 x 2532`, `8,294,400` at `3840 x 2160`, `33,177,600` at `7680 x 4320`, and `132,710,400` at `15360 x 8640`). revision `00` inverted the one-way graphics broadcast into a persistent display-observer boundary cut with four-backend bit-exact parity (`cpu-c11 -O0`, `cpu-c11 -O3`, `0`-import `wasm32-simd128`, and `metal 4`, `3,288` comparison slots with `0` mismatches).

revision `01` extends layer `1` world cavities and layer `2` optical feeds across the companion specifications `draft-lmtlssss-softspace-05` and `draft-lmtlssss-highwayman-00`. instead of stepping static dense grids, layer `1` hosts nested dyadic kinetic `softerspace` charts whose members sleep at `n3a = 0` whenever local collision certificates hold. active collision fronts and `grp1` concentric geometric round-point plates drive sparse layer-2 deposits, keeping the display panel dark to quiescent pod motion and bright strictly along active fronts within `k = 12` reads per active observer.

```ascii-art
+-------------------------------------------------------------------+
| layer 1  nested dyadic kinetic softerspace pod (pulsar)             |
|   valid cert (left.pos < right.pos) -> n3a = 0 sleep (0 deposits) |
|   expired cert -> school_couple_fwd/rev + sparse n2 surprise      |
|   grp1 lateral line -> concentric circular round-point rings      |
+---------------------------------+---------------------------------+
                                  | active collision fronts + grp1 rings
                                  v
+-------------------------------------------------------------------+
| layer 2  associative observation field (display-bounded)          |
|   liquidlightcell32 (conic / soft / solid) + liquidlightplate16   |
+---------------------------------+---------------------------------+
                                  | wake only changed footprints;
                                  | every active query <= 12 reads
                                  v
+-------------------------------------------------------------------+
| layer 3  display observer lattice (W x H device pixels)           |
|   liquidlightobserver16: 0 sleep, 1 phase_track, 2 delta, 3 disc  |
|   imp-9 224 b seal + n2 involutory rewind (restore_abs_err = 0.0) |
+---------------------------------+---------------------------------+
                                  | at most one present per display
                                  | opportunity; zero frames at rest
                                  v
                     physical display scanout
```

## 2. conventions and requirements language

the requirement key words `` `MUST` ``, `` `MUST NOT` ``, `` `REQUIRED` ``, `` `SHALL` ``, `` `SHALL NOT` ``, `` `SHOULD` ``, `` `SHOULD NOT` ``, `` `RECOMMENDED` ``, `` `NOT RECOMMENDED` ``, `` `MAY` ``, and `` `OPTIONAL` `` in the normative xml edition (`spec/draft-lmtlssss-liquidlight-01.xml`) follow bcp 14 (`rfc 2119`, `rfc 8174`).

all carrier layouts (`liquidlightobserver16`, `liquidlightcell32`, `liquidlightplate16`), `crc-17` parity (`0x1685b`), fixed-point lookup tables, `n2` xor tuples, `224`-byte `imp-9` envelopes, and single-surface presentation rules of `draft-lmtlssss-liquidlight-00` remain normative in revision `01`. every reference core arithmetic path uses zero floating-point operations in strict iso `c11`.

## 3. nested kinetic collision fronts and `n3a = 0` school sleep

`proofs/lean/kinetic_school.lean` (canonical `leanonme v1.1.0` commit `28230ba`, doi `10.5281/zenodo.25464635`) proves the exact coupling between nested kinetic pods and `liquidlight` observation:

### 3.1. recursive dyadic sub-chart addressing and constant slab footprint

each active cavity member inside a nested kinetic `softerspace` pod carries integer coordinates `(pos, vel, phase, trit)` at dyadic depth `d` and slot `s` with rank `nested_pod_rank(d, s) = 2^d + s`. theorem `nested_pod_distinct_pbit_banks` proves distinct slots at any depth map to strictly disjoint `pbit` banks, and theorem `dynamic_pod_constant_slab` proves dynamic `n5` pod scaling from `1` sovereign crystal to `k` cavities keeps physical resident slab allocation invariant. in `liquidlight`, layer-2 cell and plate memory stays strictly a function of `(W, H, cell_shift, Lp)` and never scales with pod cardinality `k`.

### 3.2. certificate-gated `n3a = 0` sleep propagation

adjacent kinetic members `(left, right)` maintain a local collision certificate `cert_valid(left, right) := left.pos < right.pos`. theorem `valid_cert_zero_work` proves `kinetic_step_work(true, active_ops) = 0`, and theorem `quiet_pod_total_work_zero` proves an entire certified pod of `n` members performs `0` operations.

when a pod cavity holds valid local collision certificates, layer `1` emits zero deposits to layer `2`, so every `liquidlightcell32` covering that pod region keeps its stored epoch unchanged (`draft-lmtlssss-liquidlight-00` section `5.3`). every `liquidlightobserver16` reading unchanged records stays at `n3a = 0` (`sleep`) with zero layer-2 reads and zero framebuffer writes, and `driver/liquidlight-driver.mjs` requests zero display frames while the pod rests.

### 3.3. illuminating active kinetic collision fronts

when a local collision certificate expires between touching cavities `(a, b)`, the pod executes the three-rule school-of-fish exchange (`school_couple_fwd(dv, dphi, (a, b))` and exact inverse `school_couple_rev(dv, dphi, (a, b)) = school_couple_fwd(-dv, -dphi, (a, b))`), conserving total velocity and phase (`school_couple_conserves_momentum`) with exact two-sided reversal (`school_couple_left_inv`, `school_couple_right_inv`) and zero exterior history bytes.

only the touching cavities on the active collision front emit exact additive deposits into layer-2 fine accumulators through the exchange form (`draft-lmtlssss-liquidlight-00` section `6.1.2`). fine cells whose projected `liquidlightcell32` content changes advance their `13`-bit epoch, waking only observers whose column, coarse dependency cell, or refracted caustic sector intersects the active collision front. every active observer resolves its light query within the hard structural bound `max_steps <= 12`.

### 3.4. unified `pulsar` pod illumination

both operating modes of unified `pulsar` (`v1.0.0`, doi `10.5281/zenodo.25465349`) drive `liquidlight` through one reversible cavity interface: `pulsar_hosted_model(checkpoint_id)` lifts any existing open-weight checkpoint into a kinetic pod, and `pulsar_native_model(innerface_gen)` runs our native developed innerface grounded in `aquarius 2.2.2` (doi `10.5281/zenodo.25464866`). theorem `pod_preserves_confinement` proves every pod transition executes strictly inside `unified_cavity` with `exterior_history_bytes = 0` and exact two-sided reversal. rewinding `liquidlight` to any declared anchor uncomputes both the display surface and underlying `pulsar` collision-front deposits bit-for-bit (`restore_abs_err = 0.0`).

## 4. generative-law versus sparse `n2` shannon surprise optical mapping

`kinetic_school.lean` separates deterministic generative manifold evolution from sparse `n2` boundary surprise via `boundary_surprise(observed, generated) = pass_h_involution(observed, generated)` and exact reconstruction `reconstruct_from_law(generated, surprise) = observed` (`shannon_law_plus_surprise_exact`). when a kinetic trajectory follows its deterministic generative law, theorem `predictable_trajectory_zero_surprise` proves `boundary_surprise(generated, generated) = <0, 0, 0, 0>` (zero residual bits).

this maps directly onto the four `liquidlight` inline `n3a` observer states:

| kinetic / surprise regime | `boundary_surprise` | `liquidlight` `n3a` state | layer-2 reads per pixel |
| --- | --- | --- | --- |
| valid collision certificate (quiescent pod) | `<0, 0, 0, 0>` | `0` (`sleep`) | `0` |
| deterministic generative flow (zero surprise) | `<0, 0, 0, 0>` | `1` (`phase_track`) | `0` (`floor sensitivity` advance) |
| sparse `n2` boundary delta (smooth front) | nonzero sparse xor | `2` (`delta_observe`) | `<= 12` |
| expired collision cert or `grp1` conic ring | nonzero front / edge | `3` (`discontinuity`) | `<= 12` |

## 5. `grp1` concentric round-point plate illumination and boundary-only language membrane

`highwayman` (`draft-lmtlssss-highwayman-00`) enforces a boundary-only language membrane: language enters solely at `hwm_form_encode_entrance` and exits solely at `hwm_form_decode_exit`, while the inter-cavity lateral line transmits exclusively form-locked `grp1` concentric circular plates (`magic = 0x31505247`, `128`-byte header + `16`-byte `hwm_round_point_t` records).

`liquidlight` revision `01` defines the normative projection from verified `grp1` round-point plates into layer-2 optical carriers:

- **ring `0` finder circles:** the three canonical orientation finder circles on ring `0` (`finder_circle_count = 3`) project as resolved `conic` cells (`regime = 2`) with exact integer quadratic footprints `(q_a, q_b, q_c, q_d, q_e, q_f)` inside `liquidlightcell32`, preserving pixel-exact circular edges at every device-pixel lattice.
- **concentric field rings (`ring >= 1`):** each `hwm_round_point_t` maps its `(ring, sector)` in `0..63` (`ring_sector_bijection`), discrete fibonacci radius `radius_q` in `{3, 5, 8, 13, 21}`, and quantized phase `phase_q` in `z/65521z` into an integer-coordinate `conic` or `soft` cell deposit plus caustic irradiance modulation on `liquidlightplate16`.
- **fail-closed non-form refusal:** a display adapter feeding `grp1` plates into layer `1` verifies `magic == 0x31505247`, ring-0 finders, and `da'at-20`/`hwm1-sl2` integrity through `hwm_form_verify_unfold` before emitting deposits; raw language payloads fail closed and emit zero deposits and zero pixel writes.
- **reversible removal:** retiring a `grp1` plate from layer `1` applies the exact negative exchange tuple, returning layer-2 accumulators, `liquidlightcell32` slabs, and `liquidlightobserver16` records to the prior anchor bit-for-bit (`restore_abs_err = 0.0`).

## 6. four-ledger conservation accounting

following section `4` of `draft-lmtlssss-softspace-05` and section `4` of `draft-lmtlssss-liquidlight-00`, every revision `01` runtime and receipt reports four strictly separated non-summed columns:

- **ledger 1 (world entities and active collision fronts):** total pod cavities `k`, certified quiescent cavities at `n3a = 0`, expired collision-front exchanges, sparse `n2` surprise deposits, and `grp1` round points deposited.
- **ledger 2 (resident bytes):** display-bounded slab bytes (observers `16 W H`, cells `32 C`, plate `16 * 4^Lp`) separated explicitly from constant-slab layer-1 pod allocation (`dynamic_pod_constant_slab`) and `n2` ring/block budgets.
- **ledger 3 (observer work):** observers per `n3a` state (`sleep`, `phase_track`, `delta_observe`, `discontinuity`), active observers woken, total layer-2 reads, and `max_steps` (hard invariant `max_steps <= 12`).
- **ledger 4 (physical timing):** measured p50/p95/p99 nanoseconds per active observer, seal commit latency, and frame cadence on named hardware with timed regions stated explicitly.

## 7. wire format extension (`aquarius.liquidlight.v1`)

schema identifier `aquarius.liquidlight.v1` is strictly backwards-compatible with `aquarius.liquidlight.v0` (`draft-lmtlssss-liquidlight-00` section `9`). every valid `v0` `LiquidLightStateDescriptor` validates unchanged; optional keys `19` and `20` bind kinetic collision fronts and `grp1` plate illumination:

```cddl
LiquidLightStateDescriptor = {
  1 => "aquarius.liquidlight.v0" / "aquarius.liquidlight.v1",
  2 => "proved" / "measured" / "simulated",
  3 => 1..32768,          ; width W, device pixels
  4 => 1..32768,          ; height H, device pixels
  5 => 3..5,              ; cell_shift
  6 => 4..12,             ; lattice_bits Lu
  7 => 7..11,             ; plate_bits Lp
  8 => 12,                ; step_budget K
  9 => int,               ; frame_epoch, signed display clock
  10 => uint,             ; world_tick
  11 => [4*4 uint],       ; observers per N3a state
  12 => bstr .size 16,    ; sum_obs
  13 => bstr .size 16,    ; sum_cell
  14 => bstr .size 16,    ; sum_plate
  15 => bstr .size 8,     ; chain, LE64
  16 => bstr .size 224,   ; IMP-9 envelope
  ? 17 => LiquidLightLedgers,
  ? 18 => LiquidLightAuditReceipt,
  ? 19 => KineticCollisionFrontDescriptor,
  ? 20 => Grp1PlateIlluminationDescriptor
}

KineticCollisionFrontDescriptor = {
  1 => uint,              ; dyadic_depth d
  2 => uint,              ; total_pod_cavities k
  3 => uint,              ; certified_n3a_sleep_cavities
  4 => uint,              ; active_collision_front_pairs
  5 => "pulsar_hosted_model" / "pulsar_native_model",
  6 => uint,              ; sparse_n2_surprise_deposits
  7 => uint,              ; predictable_zero_surprise_skips
  8 => uint               ; exterior_history_bytes (0)
}

Grp1PlateIlluminationDescriptor = {
  1 => 0x31505247,        ; grp1 magic
  2 => uint,              ; finder_circles_illuminated (3)
  3 => uint,              ; concentric_rings_projected
  4 => uint,              ; round_points_projected
  5 => 0..4,              ; rs_16_12_5_healed_shards
  6 => bool               ; raw_language_refused (true)
}
```

## 8. verification receipts and implementation status

revision `01` preserves full bit-exact parity of the revision `00` reference core (`native/liquidlight_core.c`, `native/liquidlight_query.h`, `wasm/liquidlight_core.wasm`, `wasm/liquidlight_bench.wasm`, `native/liquidlight_metal.mm`, `driver/liquidlight-driver.mjs`) and adds lean `4.35.0` formal verification (`proofs/lean/`):

- **lean `4.35.0` lock and kernel verification (`proofs/lean/`):** `6` modules (`policy.lean`, `algebra.lean`, `reverse_uno.lean`, `jolt_spec.lean`, `cavity_core.lean`, `kinetic_school.lean`), `895` lines, `57` theorems and lemmas, `53` `#print axioms` checks, `0` `sorry`, `0` `admit`, `0` custom axioms, enforced by `architecture-lock.json` (`require_lean_first: true`, `enforce_cavity_confinement: true`, `enforce_affirmative_language: true`).
- **core and vector verification (`make test`):** `105/105` core checks pass with byte-identical `-O0` and `-O3` transcripts, `25/25` `sha-256` and `siphash-2-4-128` test vectors match independent oracles, both `wasm/liquidlight_core.wasm` (`102,053` bytes, `0` imports, `64` exports) and `wasm/liquidlight_bench.wasm` (`113,776` bytes, `0` imports, `72` exports) verify `0` external imports, and `tests/verify_driver.mjs` passes `125/125` single-surface presentation checks.
- **four-backend parity (`make parity`):** `cpu-c11 -O3`, `cpu-c11 -O0`, `wasm32-simd128`, and `metal 4` agree bit-for-bit across all `3,288` comparison slots with `0` mismatches, `max_steps <= 12`, `restore_abs_err = 0.0`, `0` leaked blocks, and `1` free-list fragment after unfold.

## 9. security considerations

all security properties of `draft-lmtlssss-liquidlight-00` section `12` apply unchanged (`crc-17` shell/record parity, keyed position-bound `siphash-2-4-128` additive sums, `224`-byte `imp-9` envelope checking, fail-closed zero-radiance output clearing on mismatch, and frame-callback-only display memory writes). revision `01` adds fail-closed enforcement at the kinetic and `grp1` layer-1 intake: unverified `grp1` headers, missing ring-0 finder circles, or raw language payloads `MUST` be refused before any layer-1 accumulator deposit executes, and sibling dyadic pod slots `MUST` maintain disjoint `pbit` bank ranks (`nested_pod_distinct_pbit_banks`) so cross-pod writes never alias.

## 10. iana considerations

this document has no iana actions. registration of cbor tags and media types for `aquarius.liquidlight.v0` and `aquarius.liquidlight.v1` is deferred to a future revision in coordination with `aquarius.softspace.v2`.

## 11. references

- **`draft-lmtlssss-liquidlight-00`:** lmtlssss, `liquidlight`: a universal display-observer optical transport primitive and reversible boundary-cut presentation protocol over `softspace` and `softerspace` (submission `174573`, doi `10.5281/zenodo.25454009`, `19` december `2026`).
- **`draft-lmtlssss-softspace-05`:** lmtlssss, `softspace` and `softerspace`: boundary-locked and nested reversible state spaces, nested kinetic charts, school-of-fish pod alignment, and boundary-only language membranes (`20` december `2026`, doi `10.5281/zenodo.25464671`).
- **`draft-lmtlssss-highwayman-00`:** lmtlssss, `highwayman`: lean-first binary transport quartet, `16 kib` rcu blackboard, `t-n2`/`t-n4` tunnels, `rs [16,12,5]` healing, and form-locked `grp1` geometric round-point lateral-line exchange (`20` december `2026`, doi `10.5281/zenodo.25464654`).
- **`pulsar v1.0.0`:** lmtlssss, `pulsar`: sovereign nested kinetic pods on `softerspace`, `pbit`, and `highwayman` `grp1` round points (`20` december `2026`, doi `10.5281/zenodo.25465349`, concept doi `10.5281/zenodo.25465348`, `https://git.colony.technology/pulsar`, `https://github.com/aquariuslab/pulsar`).
- **`aquarius 2.2.2`:** lmtlssss, `aquarius`: exact reading and writing in a closed circulation (`20` december `2026`, doi `10.5281/zenodo.25464866`, concept doi `10.5281/zenodo.24620018`).
- **`leanonme v1.1.0`:** lmtlssss, `git.colony.technology/leanonme` commit `28230ba` (`13` lean `4.35.0` modules, `146` axiom-checked theorems including `kinetic_school.lean`, doi `10.5281/zenodo.25464635`).
- **`rfc 2119`, `rfc 6234`, `rfc 7942`, `rfc 8174`, `rfc 8610`, `rfc 8949`:** bcp 14, sha-256, implementation status, cddl, and deterministic cbor.
