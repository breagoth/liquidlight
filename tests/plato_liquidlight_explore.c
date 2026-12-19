/* plato_liquidlight_explore.c: self-exploration of liquidlight x plato equilibrium laws.
 *
 * Method (the law-discovery loop of the plato line, stated for this substrate):
 *
 *   1. PROPOSE. A proposer enumerates candidate laws from seeded families. A candidate is a claim about the
 *      liquidlight state machine with explicit parameters. The proposer does not know which candidates are true,
 *      and each family is enumerated as a full grid, so false neighbours of every true law are proposed too.
 *   2. ISOLATE. Every trial runs inside one speculative cavity: the lattice is brought to rest, an anchor is
 *      declared, a snapshot is taken, the trial runs, and the cavity is unfolded. The cavity is accepted only
 *      when the state after the unfold equals the snapshot byte for byte (observers, cells, plate, accumulators,
 *      entities, frame header, seal envelope). A trial therefore leaves zero state behind.
 *   3. VERIFY. Checkers that share no code with the proposer decide each claim from raw state:
 *        conservation   exact equality of integer sums (mod 2^32) and of record bytes
 *        reversibility  the cavity unfold, plus the seal audit and the parity scan after it
 *        commutation    two orders of the same operations, compared on accumulators, entities and audited bits
 *      A claim is evaluated only on states whose full-recompute audit reports 0 state_mismatch.
 *   4. CONTROL. Each family carries claims that are false by construction and must be rejected, and the
 *      checkers are run against planted faults (a suppressed wake, a skipped fold, a cavity that is not unfolded)
 *      which they must report.
 *   5. RETAIN. A candidate survives when it held in every trial and at least one trial exercised it. Everything
 *      else is rejected and recorded with its first counterexample. The survivors are sealed in a SHA-256 chain.
 *
 * What a survivor is: a law with zero counterexamples in the recorded trials on the recorded worlds. It is an
 * empirical result of this runner, not a proof.
 *
 * Strict ISO C11. Uses only the public API of native/liquidlight_core.h. The transcript and the receipt carry no
 * timing, so -O0 and -O3 must produce identical bytes.
 *
 *   build/plato_liquidlight_explore_o3 [--seed S] [--out receipt.json]
 */
#include "../native/liquidlight_core.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ── small utilities ─────────────────────────────────────────────────────────────────────────── */

static uint64_t g_seed = UINT64_C(0x504C41544F4C4C31);   /* "PLATOLL1" */

static uint64_t rnd(uint64_t *s) {
    uint64_t z = (*s += UINT64_C(0x9E3779B97F4A7C15));
    z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);
    return z ^ (z >> 31);
}
static uint32_t rnd_range(uint64_t *s, uint32_t lo, uint32_t hi) { return lo + (uint32_t)(rnd(s) % (uint64_t)(hi - lo + 1u)); }

#define ACC_LANES 28u
static const char *const LANE_NAME[ACC_LANES] = {
    "n", "area", "mx", "my", "nu", "nv", "nw", "tau_r", "tau_g", "tau_b", "eta", "sigma", "var", "lens",
    "le_r", "le_g", "le_b", "amp", "q0", "q1", "q2", "q3", "q4", "q5", "lam_r", "lam_g", "lam_b", "kap" };

/* ── candidates ──────────────────────────────────────────────────────────────────────────────── */

enum { V_REJECTED = 0, V_SURVIVOR = 1, V_VACUOUS = 2 };
enum { E_OPEN = 0, E_MUST_REJECT = 1, E_MUST_SURVIVE = 2 };

typedef struct {
    char family[20], id[64], claim[200], counter[160];
    uint32_t trials, held, exercised;
    int verdict, expect;
} Cand;

#define MAX_CAND 512
static Cand g_cand[MAX_CAND];
static uint32_t g_ncand = 0;

static Cand *propose(const char *family, const char *id, const char *claim, int expect) {
    if (g_ncand >= MAX_CAND) { fprintf(stderr, "candidate table is full\n"); exit(2); }
    Cand *c = &g_cand[g_ncand++];
    memset(c, 0, sizeof *c);
    snprintf(c->family, sizeof c->family, "%s", family);
    snprintf(c->id, sizeof c->id, "%s", id);
    snprintf(c->claim, sizeof c->claim, "%s", claim);
    c->expect = expect;
    return c;
}

/* One trial outcome. `exercised` is false when the trial could not distinguish the claim from its negation. */
static void record(Cand *c, int held, int exercised, const char *counter) {
    c->trials++;
    if (held) c->held++;
    else if (!c->counter[0]) snprintf(c->counter, sizeof c->counter, "%s", counter);
    if (exercised) c->exercised++;
}

/* ── world and cavity ────────────────────────────────────────────────────────────────────────── */

static void *g_arena = NULL;
static uint32_t g_w, g_h;
static size_t g_px, g_ncells, g_ntex, g_nfine;

typedef struct { uint8_t *obs, *cells, *plate, *acc, *pacc, *ent; LiquidLightFrameHeader hdr; LiquidLightSeal224 seal; } Snap;

static struct {
    uint32_t cavities, cavities_exact, cavity_state_mismatch, frames, audits, audit_mismatch_total, seal_failures, parity_errors;
} g_meter;

static int world_init(uint32_t w, uint32_t h, uint32_t max_ent, int gravity /* <0 keeps the default */) {
    LlConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.width = w; cfg.height = h; cfg.cell_shift = 4; cfg.plate_bits = 8; cfg.max_entities = max_ent; cfg.ring_bytes = 1u << 22;
    const uint64_t bytes = ll_arena_bytes(&cfg);
    free(g_arena);
    g_arena = malloc((size_t)bytes);
    if (!g_arena || ll_init(g_arena, bytes, &cfg) != 0) return 0;
    if (gravity >= 0 && ll_optics_set(LL_OPT_GRAVITY, 0, gravity) != 0) return 0;
    g_w = w; g_h = h; g_px = (size_t)w * h;
    g_ncells = ll_lattice_info(4); g_ntex = ll_lattice_info(5); g_nfine = ll_lattice_info(7);
    return 1;
}

static uint32_t frame(uint32_t ticks) {
    const uint32_t n = ll_frame_begin(ticks);
    for (uint32_t i = 0; i < n; i += 4096u) ll_observe_batch(i, 4096u);
    ll_frame_end();
    g_meter.frames++;
    return n;
}

/* Frames with zero ticks until no observer is active. Tracked values settle exactly, then every observer sleeps. */
static uint32_t settle(void) {
    uint32_t used = 0;
    while (used < 16u) { used++; if (frame(0) == 0u) break; }
    return used;
}

static uint32_t audit(void) {
    ll_audit_reset();
    const uint32_t bad = ll_audit_rows(0, g_h) + ll_verify_layer2();
    g_meter.audits++; g_meter.audit_mismatch_total += bad;
    return bad;
}

static void snap_take(Snap *s) {
    s->obs = malloc(g_px * 16); s->cells = malloc(g_ncells * 32); s->plate = malloc(g_ntex * 16);
    s->acc = malloc((size_t)ll_debug_bytes(0)); s->pacc = malloc((size_t)ll_debug_bytes(1)); s->ent = malloc((size_t)ll_debug_bytes(2) + 1u);
    memcpy(s->obs, ll_observer_words(), g_px * 16);
    memcpy(s->cells, ll_cell_words(), g_ncells * 32);
    memcpy(s->plate, ll_plate_words(), g_ntex * 16);
    memcpy(s->acc, ll_debug_ptr(0), (size_t)ll_debug_bytes(0));
    memcpy(s->pacc, ll_debug_ptr(1), (size_t)ll_debug_bytes(1));
    memcpy(s->ent, ll_debug_ptr(2), (size_t)ll_debug_bytes(2));
    s->hdr = *ll_frame_header();
    s->seal = *ll_seal_envelope();
}

static int snap_equal(const Snap *s) {
    return memcmp(s->obs, ll_observer_words(), g_px * 16) == 0 && memcmp(s->cells, ll_cell_words(), g_ncells * 32) == 0
        && memcmp(s->plate, ll_plate_words(), g_ntex * 16) == 0 && memcmp(s->acc, ll_debug_ptr(0), (size_t)ll_debug_bytes(0)) == 0
        && memcmp(s->pacc, ll_debug_ptr(1), (size_t)ll_debug_bytes(1)) == 0 && memcmp(s->ent, ll_debug_ptr(2), (size_t)ll_debug_bytes(2)) == 0
        && memcmp(&s->hdr, ll_frame_header(), sizeof s->hdr) == 0 && memcmp(&s->seal, ll_seal_envelope(), sizeof s->seal) == 0;
}

static void snap_free(Snap *s) { free(s->obs); free(s->cells); free(s->plate); free(s->acc); free(s->pacc); free(s->ent); memset(s, 0, sizeof *s); }

/* Enters a speculative cavity: rest, anchor, snapshot. Returns 0 when the lattice does not come to rest. */
static int cavity_enter(Snap *s) {
    settle();
    if (ll_anchor() != 0) return 0;
    snap_take(s);
    g_meter.cavities++;
    return 1;
}

/* Leaves the cavity: unfold, then the three reversibility and conservation checks. Returns 1 when exact. */
static int cavity_leave(Snap *s) {
    const int32_t n = ll_unfold_to_anchor();
    const int exact = n >= 0 && snap_equal(s);
    const int sealed = ll_seal_audit() == 1;
    const uint32_t parity = ll_parity_scan();
    if (exact) g_meter.cavities_exact++; else g_meter.cavity_state_mismatch++;
    if (!sealed) g_meter.seal_failures++;
    g_meter.parity_errors += parity;
    snap_free(s);
    return exact && sealed && parity == 0u;
}

/* raw field readers (the layouts are those of the specification; the proposer never touches them) */
static inline uint32_t obs_trit(const uint8_t *obs, size_t a) { uint32_t l3; memcpy(&l3, obs + a * 16 + 12, 4); return (l3 >> 4) & 3u; }
static inline uint32_t obs_radiance(const uint8_t *obs, size_t a) {
    uint32_t l0, l1; memcpy(&l0, obs + a * 16, 4); memcpy(&l1, obs + a * 16 + 4, 4);
    return (l0 & 0x7FFFFFu) | ((l1 & 0x7Fu) << 23);
}
/* the 63 audited payload bits: lanes 0, 1 and the low 17 bits of lane 2 */
static inline int obs_audited_equal(const uint8_t *a, const uint8_t *b, size_t i) {
    uint32_t x[3], y[3];
    memcpy(x, a + i * 16, 12); memcpy(y, b + i * 16, 12);
    return ((x[0] ^ y[0]) & 0x7FFFFFu) == 0u && ((x[1] ^ y[1]) & 0x7FFFFFu) == 0u && ((x[2] ^ y[2]) & 0x1FFFFu) == 0u;
}
static void lane_sums(uint32_t out[ACC_LANES]) {
    const uint32_t *a = (const uint32_t *)ll_debug_ptr(0);
    for (uint32_t j = 0; j < ACC_LANES; j++) out[j] = 0u;
    for (size_t i = 0; i < g_nfine; i++) for (uint32_t j = 0; j < ACC_LANES; j++) out[j] += a[i * ACC_LANES + j];
}

/* ── family 1: Da'at equilibrium on pixel cavities ───────────────────────────────────────────── */
/* D_t = F_t intersect R_t. F_t: observers whose record is unchanged by the forward step t -> t+1. R_t: observers
 * whose record is unchanged by the reverse step t -> t-1. Both are decided here from record bytes alone.
 * Candidates: D_t = { a : trit(a, t-1) in S0 and trit(a, t) in S1 and trit(a, t+1) in S2 } for a grid of sets. */

static const uint32_t DAAT_SETS[4] = { 0x1u /* {SLEEP} */, 0x3u /* {SLEEP, TRACK} */, 0xDu /* {SLEEP, DELTA, DISC} */, 0xFu /* any */ };
static const char *const DAAT_SET_NAME[4] = { "{0}", "{0,1}", "{0,2,3}", "any" };

static void family_daat(void) {
    Cand *grid[64];
    char id[64], claim[200];
    for (uint32_t k = 0; k < 64u; k++) {
        const uint32_t a = k & 3u, b = (k >> 2) & 3u, c = k >> 4;
        snprintf(id, sizeof id, "daat.sets.%u%u%u", a, b, c);
        snprintf(claim, sizeof claim, "D_t = F_t & R_t equals { a : n3a(a,t-1) in %s, n3a(a,t) in %s, n3a(a,t+1) in %s }",
                 DAAT_SET_NAME[a], DAAT_SET_NAME[b], DAAT_SET_NAME[c]);
        grid[k] = propose("daat", id, claim, E_OPEN);
    }
    Cand *mono = propose("daat", "daat.relaxation.monotone", "after the last world change, |D_t| never decreases from one frame to the next", E_OPEN);
    Cand *full = propose("daat", "daat.rest.is.whole.lattice", "three consecutive frames with zero active observers imply D_t is the whole lattice", E_OPEN);
    Cand *bad  = propose("daat", "daat.control.sleep.now.suffices", "D_t equals the set of observers that sleep at t (planted false claim)", E_MUST_REJECT);

    static const uint32_t N[3] = { 120u, 260u, 600u };
    for (uint32_t world = 0; world < 3u; world++) {
        if (!world_init(256, 256, N[world] + 64u, -1)) { fprintf(stderr, "daat: world init failed\n"); exit(2); }
        if (ll_scene_glass_build(N[world], g_seed ^ (0xDA00u + world)) < 0) { fprintf(stderr, "daat: scene failed\n"); exit(2); }
        Snap cav;
        if (!cavity_enter(&cav)) { fprintf(stderr, "daat: no rest\n"); exit(2); }
        enum { T = 56 };
        uint8_t *hist = malloc((size_t)(T + 1) * g_px * 16);
        uint32_t moving[T + 1], active[T + 1], dcount[T + 1];
        memcpy(hist, ll_observer_words(), g_px * 16);
        moving[0] = 1u; active[0] = 0u;
        ll_scene_fracture();
        uint32_t bad_audit = 0;
        for (uint32_t t = 1; t <= T; t++) {
            active[t] = frame(2);
            moving[t] = (uint32_t)ll_stats()->entities_moving;
            if (t % 8u == 0u) bad_audit += audit();
            memcpy(hist + (size_t)t * g_px * 16, ll_observer_words(), g_px * 16);
        }
        uint64_t fp[64], fn[64], dsize = 0, outside = 0;
        memset(fp, 0, sizeof fp); memset(fn, 0, sizeof fn);
        uint64_t sleep_not_d = 0;
        for (uint32_t t = 1; t < T; t++) {
            const uint8_t *p = hist + (size_t)(t - 1) * g_px * 16, *q = hist + (size_t)t * g_px * 16, *r = hist + (size_t)(t + 1) * g_px * 16;
            uint32_t dc = 0;
            for (size_t a = 0; a < g_px; a++) {
                const int in_d = memcmp(p + a * 16, q + a * 16, 16) == 0 && memcmp(q + a * 16, r + a * 16, 16) == 0;
                const uint32_t t0 = obs_trit(p, a), t1 = obs_trit(q, a), t2 = obs_trit(r, a);
                if (in_d) { dc++; dsize++; } else outside++;
                if (!in_d && t1 == 0u) sleep_not_d++;
                for (uint32_t k = 0; k < 64u; k++) {
                    const int pred = ((DAAT_SETS[k & 3u] >> t0) & 1u) && ((DAAT_SETS[(k >> 2) & 3u] >> t1) & 1u) && ((DAAT_SETS[k >> 4] >> t2) & 1u);
                    if (pred && !in_d) fp[k]++;
                    if (!pred && in_d) fn[k]++;
                }
            }
            dcount[t] = dc;
        }
        const int exercised = dsize > 0 && outside > 0 && bad_audit == 0u;
        char why[160];
        for (uint32_t k = 0; k < 64u; k++) {
            snprintf(why, sizeof why, "world N=%u: %llu observers predicted in D_t and outside it, %llu inside it and not predicted",
                     N[world], (unsigned long long)fp[k], (unsigned long long)fn[k]);
            record(grid[k], fp[k] == 0 && fn[k] == 0, exercised, why);
        }
        snprintf(why, sizeof why, "world N=%u: %llu observers sleep at t and are outside D_t", N[world], (unsigned long long)sleep_not_d);
        record(bad, sleep_not_d == 0, exercised, why);
        /* relaxation: from the first frame after which no entity moves */
        uint32_t t_rest = 0;
        for (uint32_t t = 1; t <= T; t++) if (moving[t] != 0u) t_rest = t;
        int monotone = 1, seen = 0; uint32_t first_drop = 0;
        for (uint32_t t = t_rest + 2u; t < T; t++) { seen = 1; if (dcount[t] < dcount[t - 1]) { monotone = 0; if (!first_drop) first_drop = t; } }
        snprintf(why, sizeof why, "world N=%u: |D_t| decreases at frame %u (world at rest from frame %u)", N[world], first_drop, t_rest);
        record(mono, monotone, seen && t_rest > 0u && bad_audit == 0u, why);
        int whole = 1, seen2 = 0; uint32_t at = 0;
        for (uint32_t t = 2; t < T; t++) if (active[t] == 0u && active[t + 1] == 0u && active[t - 1] == 0u) { seen2 = 1; if (dcount[t] != g_px) { whole = 0; at = t; } }
        snprintf(why, sizeof why, "world N=%u: frame %u is at rest and D_t is smaller than the lattice", N[world], at);
        record(full, whole, seen2, why);
        free(hist);
        if (!cavity_leave(&cav)) { fprintf(stderr, "daat: cavity state_mismatch\n"); }
    }
}

/* ── family 2: depth-slab exchange views ─────────────────────────────────────────────────────── */
/* The 8 depth slabs of a column carry a (Z/2)^3 index. View T_m exchanges slab s with slab s xor m. The seven
 * exchanges commute with each other and each is an involution. Candidate: observation is invariant under T_m
 * for matter of one material class. */

typedef struct { uint32_t cu, cv, slab, mat, area; int32_t nu, nv; } Dep;

static uint32_t build_deposits(uint64_t *s, Dep *d, uint32_t columns, uint32_t mat_class) {
    const uint32_t U = ll_lattice_info(0), V = ll_lattice_info(1);
    uint32_t n = 0;
    for (uint32_t c = 0; c < columns; c++) {
        const uint32_t cu = rnd_range(s, 2, U - 3u), cv = rnd_range(s, 2, V - 3u);
        const uint32_t k = rnd_range(s, 2, 3);
        uint32_t used = 0;
        for (uint32_t j = 0; j < k; j++) {
            uint32_t slab;
            do { slab = rnd_range(s, 0, 7); } while ((used >> slab) & 1u);
            used |= 1u << slab;
            d[n].cu = cu; d[n].cv = cv; d[n].slab = slab;
            d[n].mat = mat_class < 5u ? mat_class : rnd_range(s, 0, 2);
            d[n].area = rnd_range(s, 8192, 65536);
            d[n].nu = (int32_t)rnd_range(s, 0, 120) - 60; d[n].nv = (int32_t)rnd_range(s, 0, 120) - 60;
            n++;
        }
    }
    return n;
}

static void family_slab_views(void) {
    /* classes 0..2 are the materials of the reference scene; 3 and 4 are set here; 5 mixes 0..2 */
    static const char *const CLASS[6] = { "glass", "water", "emitter", "absorber", "scatterer", "mixed" };
    static const LlMaterial absorber  = { { 20u, 12u, 6u }, 0u, 0u, 0u, 0u, { 0u, 0u, 0u }, { 0u, 0u, 0u }, 0u, { 0u, 0u } };
    static const LlMaterial scatterer = { { 10u, 10u, 10u }, 0u, 96u, 80u, 0u, { 0u, 0u, 0u }, { 0u, 0u, 0u }, 0u, { 0u, 0u } };
    if (!world_init(256, 256, 64, -1)) exit(2);
    ll_material_set(3, &absorber);
    ll_material_set(4, &scatterer);
    frame(0);                                                /* the empty reference surface is observed once */
    Snap cav;
    uint32_t *empty = malloc(g_px * 4), *img_a = malloc(g_px * 4), *img_b = malloc(g_px * 4);
    settle();
    for (size_t a = 0; a < g_px; a++) empty[a] = obs_radiance((const uint8_t *)ll_observer_words(), a);
    Dep dep[128];
    char id[64], claim[200], why[160];
    for (uint32_t cls = 0; cls < 6u; cls++) {
        for (uint32_t m = 1; m < 8u; m++) {
            snprintf(id, sizeof id, "views.slab.xor%u.%s", m, CLASS[cls]);
            snprintf(claim, sizeof claim, "observed radiance is invariant when every depth slab s of %s matter moves to s xor %u", CLASS[cls], m);
            Cand *c = propose("views", id, claim, E_OPEN);
            snprintf(id, sizeof id, "views.slab.xor%u.%s.q1", m, CLASS[cls]);
            snprintf(claim, sizeof claim, "observed radiance changes by at most 1 quantum of 1023 per channel when every depth slab s of %s matter moves to s xor %u", CLASS[cls], m);
            Cand *c1 = propose("views", id, claim, E_OPEN);
            for (uint32_t trial = 0; trial < 64u; trial++) {
                uint64_t s = g_seed ^ ((uint64_t)(0x5100u + cls) << 20) ^ ((uint64_t)m << 8) ^ trial;
                const uint32_t n = build_deposits(&s, dep, 24, cls);
                uint32_t bad = 0;
                for (int pass = 0; pass < 2; pass++) {
                    if (!cavity_enter(&cav)) exit(2);
                    for (uint32_t i = 0; i < n; i++)
                        ll_deposit_cell(dep[i].cu, dep[i].cv, pass ? dep[i].slab ^ m : dep[i].slab, dep[i].mat, dep[i].area, dep[i].nu, dep[i].nv, 1);
                    frame(0); settle();
                    bad += audit();
                    uint32_t *img = pass ? img_b : img_a;
                    for (size_t a = 0; a < g_px; a++) img[a] = obs_radiance((const uint8_t *)ll_observer_words(), a);
                    if (!cavity_leave(&cav)) bad++;
                }
                uint32_t differ = 0, changed = 0, worst = 0, over1 = 0; size_t first = 0;
                for (size_t a = 0; a < g_px; a++) {
                    if (img_a[a] != empty[a]) changed++;
                    if (img_a[a] != img_b[a]) {
                        if (!differ) first = a;
                        differ++;
                        uint32_t dmax = 0;
                        for (int ch = 0; ch < 3; ch++) {
                            const int32_t x = (int32_t)((img_a[a] >> (10 * ch)) & 1023u), y = (int32_t)((img_b[a] >> (10 * ch)) & 1023u);
                            const uint32_t d = (uint32_t)(x > y ? x - y : y - x);
                            if (d > dmax) dmax = d;
                        }
                        if (dmax > worst) worst = dmax;
                        if (dmax > 1u) over1++;
                    }
                }
                snprintf(why, sizeof why, "trial %u: %u observers differ (first at x=%u y=%u), largest difference %u quanta", trial, differ,
                         (uint32_t)(first % g_w), (uint32_t)(first / g_w), worst);
                record(c, differ == 0u && bad == 0u, changed > 0u && bad == 0u, why);
                snprintf(why, sizeof why, "trial %u: %u observers differ by more than 1 quantum, largest difference %u quanta", trial, over1, worst);
                record(c1, over1 == 0u && bad == 0u, changed > 0u && bad == 0u, why);
            }
        }
    }
    /* group structure of the views themselves: T_a T_b = T_b T_a = T_(a xor b), T_m T_m = identity */
    Cand *grp = propose("views", "views.slab.group", "the slab exchanges form the group (Z/2)^3: T_a T_b = T_b T_a = T_(a xor b) and T_m T_m is the identity, on accumulators", E_MUST_SURVIVE);
    for (uint32_t trial = 0; trial < 8u; trial++) {
        uint64_t s = g_seed ^ 0x6200u ^ trial;
        const uint32_t n = build_deposits(&s, dep, 16, 5);
        const uint32_t a = rnd_range(&s, 1, 7), b = rnd_range(&s, 1, 7);
        uint8_t *acc[5];
        int ok = 1;
        for (uint32_t v = 0; v < 5u; v++) {   /* (s^a)^b, (s^b)^a, s^(a^b), (s^a)^a, s */
            if (!cavity_enter(&cav)) exit(2);
            for (uint32_t i = 0; i < n; i++) {
                const uint32_t s0 = dep[i].slab;
                const uint32_t slab = v == 0u ? (s0 ^ a) ^ b : v == 1u ? (s0 ^ b) ^ a : v == 2u ? s0 ^ (a ^ b) : v == 3u ? (s0 ^ a) ^ a : s0;
                ll_deposit_cell(dep[i].cu, dep[i].cv, slab, dep[i].mat, dep[i].area, dep[i].nu, dep[i].nv, 1);
            }
            acc[v] = malloc((size_t)ll_debug_bytes(0));
            memcpy(acc[v], ll_debug_ptr(0), (size_t)ll_debug_bytes(0));
            if (!cavity_leave(&cav)) ok = 0;
        }
        const size_t nb = (size_t)ll_debug_bytes(0);
        if (memcmp(acc[0], acc[1], nb) != 0 || memcmp(acc[0], acc[2], nb) != 0 || memcmp(acc[3], acc[4], nb) != 0) ok = 0;
        const int distinct = memcmp(acc[0], acc[4], nb) != 0 || a == b;
        for (uint32_t v = 0; v < 5u; v++) free(acc[v]);
        snprintf(why, sizeof why, "trial %u: a=%u b=%u accumulators differ between the composed exchanges", trial, a, b);
        record(grp, ok, distinct, why);
    }
    free(empty); free(img_a); free(img_b);
}

/* ── family 3: tick composition, period, and calm-skip horizon ───────────────────────────────── */

/* A view keeps the byte counts of the moment it was taken: the entity table grows and shrinks inside a cavity. */
typedef struct { uint8_t *acc, *ent, *obs; size_t n_acc, n_ent; } View;
static void view_take(View *v) {
    v->n_acc = (size_t)ll_debug_bytes(0); v->n_ent = (size_t)ll_debug_bytes(2);
    v->acc = malloc(v->n_acc); v->ent = malloc(v->n_ent + 1u); v->obs = malloc(g_px * 16);
    memcpy(v->acc, ll_debug_ptr(0), v->n_acc); memcpy(v->ent, ll_debug_ptr(2), v->n_ent);
    memcpy(v->obs, ll_observer_words(), g_px * 16);
}
static void view_free(View *v) { free(v->acc); free(v->ent); free(v->obs); }
static int view_ent_equal(const View *a, const View *b) { return a->n_ent == b->n_ent && memcmp(a->ent, b->ent, a->n_ent) == 0; }
static int view_acc_equal(const View *a, const View *b) { return a->n_acc == b->n_acc && memcmp(a->acc, b->acc, a->n_acc) == 0; }
/* 0 equal; bit 0 accumulators differ, bit 1 entities differ, bit 2 audited observer bits differ */
static uint32_t view_diff(const View *a, const View *b, uint32_t *n_obs) {
    uint32_t d = 0, n = 0;
    if (!view_acc_equal(a, b)) d |= 1u;
    if (!view_ent_equal(a, b)) d |= 2u;
    for (size_t i = 0; i < g_px; i++) if (!obs_audited_equal(a->obs, b->obs, i)) n++;
    if (n) d |= 4u;
    if (n_obs) *n_obs = n;
    return d;
}

static void family_horizon(void) {
    char id[64], claim[200], why[160];
    Snap cav;
    /* tick composition: one frame of k ticks against k frames of one tick, in two kinds of motion */
    static const uint32_t K[4] = { 2u, 3u, 4u, 8u };
    for (int mode = 0; mode < 2; mode++) {
        for (uint32_t ki = 0; ki < 4u; ki++) {
            const uint32_t k = K[ki];
            snprintf(id, sizeof id, "horizon.compose.%s.k%u", mode ? "fracture" : "ripple", k);
            snprintf(claim, sizeof claim, "one frame of %u world ticks and %u frames of one tick give the same accumulators, entities and audited observer bits (%s)",
                     k, k, mode ? "debris in flight" : "calm ripple");
            Cand *c = propose("horizon", id, claim, E_OPEN);
            for (uint32_t trial = 0; trial < 3u; trial++) {
                if (!world_init(256, 256, 400, -1)) exit(2);
                ll_scene_glass_build(200u + 60u * trial, g_seed ^ (0x4800u + trial));
                frame(0);
                if (!mode) ll_scene_ripple(1);
                View va, vb; uint32_t bad = 0, ticks_a = 0, ticks_b = 0;
                for (int branch = 0; branch < 2; branch++) {
                    if (!cavity_enter(&cav)) exit(2);
                    if (mode) ll_scene_fracture();
                    if (mode) { frame(2); frame(2); }       /* reach flight with both branches on the same path */
                    if (branch == 0) frame(k); else for (uint32_t j = 0; j < k; j++) frame(1);
                    frame(0); frame(0);                      /* tracked values settle exactly, then sleep */
                    bad += audit();
                    if (branch == 0) { view_take(&va); ticks_a = ll_scene_info(4); } else { view_take(&vb); ticks_b = ll_scene_info(4); }
                    if (!cavity_leave(&cav)) bad++;
                }
                uint32_t n_obs = 0;
                const uint32_t d = view_diff(&va, &vb, &n_obs);
                snprintf(why, sizeof why, "trial %u: difference mask %u (1 accumulators, 2 entities, 4 audited bits), %u observers", trial, d, n_obs);
                record(c, d == 0u && bad == 0u && ticks_a == ticks_b, bad == 0u, why);
                view_free(&va); view_free(&vb);
            }
        }
    }
    /* period of the calm ripple: after p ticks the world, the field and the audited image return */
    if (!world_init(256, 256, 400, -1)) exit(2);
    ll_scene_glass_build(240, g_seed ^ 0x4900u);
    frame(0);
    ll_scene_ripple(1);
    for (uint32_t p = 1; p <= 16u; p++) {
        snprintf(id, sizeof id, "horizon.period.p%u", p);
        snprintf(claim, sizeof claim, "under the calm ripple, %u world ticks return the accumulators, the entities and every audited observer bit", p);
        Cand *c = propose("horizon", id, claim, E_OPEN);
        if (!cavity_enter(&cav)) exit(2);
        View v0, v1; uint32_t n_obs = 0;
        view_take(&v0);
        for (uint32_t j = 0; j < p; j++) frame(1);
        frame(0); frame(0);
        const uint32_t bad = audit();
        view_take(&v1);
        /* a claim of return is exercised only when the state left its start on the way */
        View mid; uint32_t moved = 0;
        ll_unfold_to_anchor(); frame(1); frame(0); frame(0); view_take(&mid);
        moved = view_diff(&v0, &mid, NULL);
        const uint32_t d = view_diff(&v0, &v1, &n_obs);
        snprintf(why, sizeof why, "difference mask %u (1 accumulators, 2 entities, 4 audited bits), %u observers", d, n_obs);
        record(c, d == 0u && bad == 0u, moved != 0u && bad == 0u, why);
        view_free(&v0); view_free(&v1); view_free(&mid);
        if (!cavity_leave(&cav)) fprintf(stderr, "horizon: cavity state_mismatch\n");
    }
    /* calm-skip horizon: at rest, h frames with zero ticks leave every record of the three slabs unchanged */
    ll_scene_ripple(0);
    frame(0); settle();
    static const uint32_t Hh[6] = { 1u, 2u, 4u, 8u, 16u, 32u };
    for (uint32_t hi = 0; hi < 6u; hi++) {
        snprintf(id, sizeof id, "horizon.calm.skip.h%u", Hh[hi]);
        snprintf(claim, sizeof claim, "at rest, %u frames with zero world ticks wake 0 observers and change 0 bytes of the observer, cell and plate slabs", Hh[hi]);
        Cand *c = propose("horizon", id, claim, E_OPEN);
        if (!cavity_enter(&cav)) exit(2);
        uint32_t woke = 0;
        for (uint32_t j = 0; j < Hh[hi]; j++) woke += frame(0);
        const int same = memcmp(cav.obs, ll_observer_words(), g_px * 16) == 0 && memcmp(cav.cells, ll_cell_words(), g_ncells * 32) == 0
                      && memcmp(cav.plate, ll_plate_words(), g_ntex * 16) == 0;
        const int chain_moved = cav.hdr.chain != ll_frame_header()->chain;
        snprintf(why, sizeof why, "%u observers woke; slabs %s", woke, same ? "unchanged" : "changed");
        record(c, same && woke == 0u, chain_moved, why);
        if (!cavity_leave(&cav)) fprintf(stderr, "horizon: cavity state_mismatch\n");
    }
    Cand *ctl = propose("horizon", "horizon.control.ripple.tick.is.calm", "under the calm ripple, one world tick changes 0 bytes of the observer slab (planted false claim)", E_MUST_REJECT);
    ll_scene_ripple(1);
    if (!cavity_enter(&cav)) exit(2);
    frame(1);
    {
        const int same = memcmp(cav.obs, ll_observer_words(), g_px * 16) == 0;
        record(ctl, same, 1, "the observer slab changed after one ripple tick");
    }
    if (!cavity_leave(&cav)) fprintf(stderr, "horizon: cavity state_mismatch\n");
}

/* ── family 4: conserved lane sums of the accumulator field ──────────────────────────────────── */
/* The fine-cell accumulator is 28 lanes of Z/2^32. Candidate: the sum of lane j over every fine cell is the same
 * before and after a motion of class c. The proposer enumerates every (lane, class) pair. */

enum { M_SLIDE = 0, M_SLIDE_FRACTION, M_TUMBLE, M_DEPTH, M_FALL, M_EXIT, M_CLASSES };
static const char *const MOTION[M_CLASSES] = { "slide", "slidefrac", "tumble", "depth", "fall", "exit" };
static const char *const MOTION_TEXT[M_CLASSES] = {
    "a slide of 10 device pixels along the screen u axis", "a slide of 1500/256 device pixels (not a whole pixel count) along the screen u axis",
    "a tumble of the facet normal with the centre fixed",
    "a drift of 5 device pixels along the depth axis", "a fall under gravity to rest on the reference surface",
    "a flight that carries the matter off the lattice" };

static void family_lanes(void) {
    Cand *c[M_CLASSES][ACC_LANES];
    char id[64], claim[200], why[160];
    for (int m = 0; m < M_CLASSES; m++)
        for (uint32_t j = 0; j < ACC_LANES; j++) {
            snprintf(id, sizeof id, "lanes.%s.%s", MOTION[m], LANE_NAME[j]);
            snprintf(claim, sizeof claim, "the sum of accumulator lane %s over all fine cells (mod 2^32) is unchanged by %s", LANE_NAME[j], MOTION_TEXT[m]);
            c[m][j] = propose("lanes", id, claim, E_OPEN);
        }
    Snap cav;
    for (int m = 0; m < M_CLASSES; m++) {
        if (!world_init(512, 512, 64, m == M_FALL ? -1 : 0)) exit(2);
        frame(0);
        for (uint32_t trial = 0; trial < 6u; trial++) {
            uint64_t s = g_seed ^ ((uint64_t)(0x1A00u + (uint32_t)m) << 12) ^ trial;
            if (!cavity_enter(&cav)) exit(2);
            int32_t ids[16]; uint32_t n = 0;
            for (uint32_t e = 0; e < 14u; e++) {
                const uint32_t kind = rnd_range(&s, 0, 2);
                const uint32_t mat = kind == LL_KIND_EMITTER ? 2u : rnd_range(&s, 0, 1);
                const uint32_t rq4 = kind == LL_KIND_SHARD ? rnd_range(&s, 96, 352) : rnd_range(&s, 8, 160);
                const int32_t x = (int32_t)rnd_range(&s, 120, 392) << 8, y = (int32_t)rnd_range(&s, 60, 180) << 8, z = ((int32_t)rnd_range(&s, 0, 80) - 40) << 8;
                const int32_t eid = ll_entity_add(kind, mat, x, y, z, rq4, (uint32_t)(rnd(&s) % LL_PHASE_M), (uint32_t)(rnd(&s) % LL_PHASE_M));
                if (eid >= 0) ids[n++] = eid;
            }
            frame(0); settle();
            uint32_t s0[ACC_LANES], s1[ACC_LANES];
            lane_sums(s0);
            uint8_t *ent0 = malloc((size_t)ll_debug_bytes(2));
            memcpy(ent0, ll_debug_ptr(2), (size_t)ll_debug_bytes(2));
            uint32_t ticks = 5;
            for (uint32_t e = 0; e < n; e++) {
                if (m == M_SLIDE) ll_entity_launch((uint32_t)ids[e], 512, 0, 0, 0);
                else if (m == M_SLIDE_FRACTION) ll_entity_launch((uint32_t)ids[e], 300, 0, 0, 0);
                else if (m == M_TUMBLE) ll_entity_launch((uint32_t)ids[e], 0, 0, 0, LL_PHASE_M / 64u);
                else if (m == M_DEPTH) ll_entity_launch((uint32_t)ids[e], 0, 0, 256, 0);
                else if (m == M_FALL) ll_entity_launch((uint32_t)ids[e], 0, 0, 0, 0);
                else ll_entity_launch((uint32_t)ids[e], 256 * 96, 0, 0, 0);
            }
            if (m == M_FALL) ticks = 160;
            if (m == M_EXIT) ticks = 8;
            for (uint32_t t = 0; t < ticks; t++) frame(1);
            const int landed = m != M_FALL || ll_stats()->entities_moving == 0u;   /* read before the zero-tick frames reset it */
            frame(0); settle();
            const uint32_t bad = audit();
            lane_sums(s1);
            const int moved = memcmp(ent0, ll_debug_ptr(2), (size_t)ll_debug_bytes(2)) != 0;
            free(ent0);
            for (uint32_t j = 0; j < ACC_LANES; j++) {
                snprintf(why, sizeof why, "trial %u: sum %u before, %u after", trial, s0[j], s1[j]);
                record(c[m][j], s0[j] == s1[j] && bad == 0u, moved && landed && (s0[j] != 0u || s1[j] != 0u) && bad == 0u, why);
            }
            if (!cavity_leave(&cav)) fprintf(stderr, "lanes: cavity state_mismatch\n");
        }
    }
}

/* ── family 5: commutation of boundary operations ────────────────────────────────────────────── */

static void family_commute(void) {
    char why[160];
    Snap cav;
    Cand *c_dd = propose("commute", "commute.deposit.deposit", "two cell deposits give the same accumulators in either order", E_MUST_SURVIVE);
    Cand *c_inv = propose("commute", "commute.deposit.inverse", "a cell deposit followed by its removal leaves the accumulators unchanged", E_MUST_SURVIVE);
    Cand *c_ds = propose("commute", "commute.deposit.step", "a cell deposit and a world step of other matter give the same accumulators and audited bits in either order", E_OPEN);
    Cand *c_fd = propose("commute", "commute.fracture.deposit", "the fracture impulse and a cell deposit elsewhere give the same accumulators and entities in either order", E_OPEN);
    Cand *c_ls = propose("commute", "commute.control.launch.step", "an entity launch and a world step give the same entities in either order (planted false claim)", E_MUST_REJECT);
    Cand *c_fs = propose("commute", "commute.control.fracture.step", "the fracture impulse and two world ticks give the same entities in either order (planted false claim)", E_MUST_REJECT);
    for (uint32_t trial = 0; trial < 6u; trial++) {
        uint64_t s = g_seed ^ 0xC000u ^ trial;
        if (!world_init(256, 256, 400, -1)) exit(2);
        ll_scene_glass_build(180u + 40u * trial, g_seed ^ (0xC100u + trial));
        frame(0);
        const uint32_t U = ll_lattice_info(0), V = ll_lattice_info(1);
        Dep a = { rnd_range(&s, 1, U - 2u), rnd_range(&s, 1, 3), rnd_range(&s, 0, 7), rnd_range(&s, 0, 2), rnd_range(&s, 4096, 65536), 20, -30 };
        Dep b = { rnd_range(&s, 1, U - 2u), rnd_range(&s, 1, 3), rnd_range(&s, 0, 7), rnd_range(&s, 0, 2), rnd_range(&s, 4096, 65536), -40, 10 };
        (void)V;
        View v[2]; uint32_t bad;
        /* deposit, deposit */
        for (int o = 0; o < 2; o++) {
            if (!cavity_enter(&cav)) exit(2);
            const Dep *x = o ? &b : &a, *y = o ? &a : &b;
            ll_deposit_cell(x->cu, x->cv, x->slab, x->mat, x->area, x->nu, x->nv, 1);
            ll_deposit_cell(y->cu, y->cv, y->slab, y->mat, y->area, y->nu, y->nv, 1);
            view_take(&v[o]);
            if (!cavity_leave(&cav)) fprintf(stderr, "commute: cavity state_mismatch\n");
        }
        snprintf(why, sizeof why, "trial %u: accumulators differ", trial);
        record(c_dd, view_acc_equal(&v[0], &v[1]), a.cu != b.cu || a.slab != b.slab, why);
        view_free(&v[0]); view_free(&v[1]);
        /* deposit, inverse */
        if (!cavity_enter(&cav)) exit(2);
        ll_deposit_cell(a.cu, a.cv, a.slab, a.mat, a.area, a.nu, a.nv, 1);
        const int changed = memcmp(cav.acc, ll_debug_ptr(0), (size_t)ll_debug_bytes(0)) != 0;
        ll_deposit_cell(a.cu, a.cv, a.slab, a.mat, a.area, a.nu, a.nv, -1);
        record(c_inv, memcmp(cav.acc, ll_debug_ptr(0), (size_t)ll_debug_bytes(0)) == 0, changed, why);
        if (!cavity_leave(&cav)) fprintf(stderr, "commute: cavity state_mismatch\n");
        /* deposit, world step (ripple) */
        ll_scene_ripple(1);
        bad = 0;
        for (int o = 0; o < 2; o++) {
            if (!cavity_enter(&cav)) exit(2);
            if (o == 0) { ll_deposit_cell(a.cu, a.cv, a.slab, a.mat, a.area, a.nu, a.nv, 1); frame(3); }
            else { frame(3); ll_deposit_cell(a.cu, a.cv, a.slab, a.mat, a.area, a.nu, a.nv, 1); }
            frame(0); frame(0); settle();
            bad += audit();
            view_take(&v[o]);
            if (!cavity_leave(&cav)) bad++;
        }
        { uint32_t n = 0; const uint32_t d = view_diff(&v[0], &v[1], &n);
          snprintf(why, sizeof why, "trial %u: difference mask %u, %u observers", trial, d, n);
          record(c_ds, d == 0u && bad == 0u, bad == 0u, why); }
        view_free(&v[0]); view_free(&v[1]);
        ll_scene_ripple(0);
        frame(0); settle();
        /* planted false: the fracture impulse against two world ticks */
        { int released = 1;
          for (int o = 0; o < 2; o++) {
              if (!cavity_enter(&cav)) exit(2);
              if (o == 0) { if (ll_scene_fracture() <= 0) released = 0; frame(2); } else { frame(2); if (ll_scene_fracture() <= 0) released = 0; }
              view_take(&v[o]);
              if (!cavity_leave(&cav)) fprintf(stderr, "commute: cavity state_mismatch\n");
          }
          record(c_fs, view_ent_equal(&v[0], &v[1]), released, "the entities differ between the two orders");
          view_free(&v[0]); view_free(&v[1]); }
        /* fracture, deposit elsewhere */
        for (int o = 0; o < 2; o++) {
            if (!cavity_enter(&cav)) exit(2);
            if (o == 0) { ll_scene_fracture(); ll_deposit_cell(a.cu, a.cv, a.slab, a.mat, a.area, a.nu, a.nv, 1); }
            else { ll_deposit_cell(a.cu, a.cv, a.slab, a.mat, a.area, a.nu, a.nv, 1); ll_scene_fracture(); }
            frame(2); frame(2);
            view_take(&v[o]);
            if (!cavity_leave(&cav)) fprintf(stderr, "commute: cavity state_mismatch\n");
        }
        { const uint32_t d = view_diff(&v[0], &v[1], NULL);
          snprintf(why, sizeof why, "trial %u: difference mask %u", trial, d);
          record(c_fd, (d & 3u) == 0u, 1, why); }
        view_free(&v[0]); view_free(&v[1]);
        /* planted false: launch against step */
        for (int o = 0; o < 2; o++) {
            if (!cavity_enter(&cav)) exit(2);
            const int32_t eid = ll_entity_add(LL_KIND_DROPLET, 1, 128 << 8, 120 << 8, 0, 64, 0, 0);
            if (o == 0) { ll_entity_launch((uint32_t)eid, 256, 0, 0, 0); frame(2); } else { frame(2); ll_entity_launch((uint32_t)eid, 256, 0, 0, 0); }
            view_take(&v[o]);
            if (!cavity_leave(&cav)) fprintf(stderr, "commute: cavity state_mismatch\n");
        }
        record(c_ls, view_ent_equal(&v[0], &v[1]), 1, "the entities differ between the two orders");
        view_free(&v[0]); view_free(&v[1]);
    }
}

/* ── checker controls: the checkers must report planted faults ───────────────────────────────── */

typedef struct { const char *name; uint32_t reported; int ok; } Control;
static Control g_ctl[4];

static void checker_controls(void) {
    Snap cav;
    if (!world_init(256, 256, 400, -1)) exit(2);
    ll_scene_glass_build(200, g_seed ^ 0xCC00u);
    frame(0);
    /* 1. a suppressed wake must appear in the audit */
    if (!cavity_enter(&cav)) exit(2);
    ll_scene_fracture();
    frame(2);
    ll_negative_control(LL_NC_SUPPRESS_WAKE);
    frame(2);
    ll_audit_reset();
    g_ctl[0].name = "suppressed wake is reported by the audit"; g_ctl[0].reported = ll_audit_rows(0, g_h); g_ctl[0].ok = g_ctl[0].reported > 0u;
    ll_unfold_to_anchor(); snap_free(&cav);
    /* 2. a skipped fold must appear in the Layer 2 verification */
    if (!world_init(256, 256, 400, -1)) exit(2);
    ll_scene_glass_build(200, g_seed ^ 0xCC00u);
    frame(0);
    if (!cavity_enter(&cav)) exit(2);
    ll_scene_fracture();
    frame(2);
    ll_negative_control(LL_NC_SKIP_FOLD);
    frame(2);
    g_ctl[1].name = "skipped fold is reported by the Layer 2 verification"; g_ctl[1].reported = ll_verify_layer2(); g_ctl[1].ok = g_ctl[1].reported > 0u;
    ll_unfold_to_anchor(); snap_free(&cav);
    /* 3. a cavity that is not unfolded must fail the isolation comparison */
    if (!world_init(256, 256, 400, -1)) exit(2);
    ll_scene_glass_build(200, g_seed ^ 0xCC00u);
    frame(0);
    if (!cavity_enter(&cav)) exit(2);
    ll_scene_fracture();
    frame(2);
    g_ctl[2].name = "a cavity left open fails the byte comparison"; g_ctl[2].reported = snap_equal(&cav) ? 0u : 1u; g_ctl[2].ok = g_ctl[2].reported == 1u;
    ll_unfold_to_anchor();
    g_ctl[3].name = "the same cavity is exact after its unfold"; g_ctl[3].reported = snap_equal(&cav) ? 1u : 0u; g_ctl[3].ok = g_ctl[3].reported == 1u;
    snap_free(&cav);
    g_meter.cavities -= 3u;   /* the three control cavities are not candidate trials */
}

/* ── verdicts, seal, receipt ─────────────────────────────────────────────────────────────────── */

static void hex32(const uint8_t *h, char *out) { static const char *d = "0123456789abcdef"; for (int i = 0; i < 32; i++) { out[2 * i] = d[h[i] >> 4]; out[2 * i + 1] = d[h[i] & 15]; } out[64] = 0; }

static void json_str(FILE *f, const char *s) {
    fputc('"', f);
    for (; *s; s++) { if (*s == '"' || *s == '\\') fputc('\\', f); fputc(*s, f); }
    fputc('"', f);
}

int main(int argc, char **argv) {
    const char *out = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--seed") && i + 1 < argc) g_seed = strtoull(argv[++i], NULL, 0);
        else if (!strcmp(argv[i], "--out") && i + 1 < argc) out = argv[++i];
        else { fprintf(stderr, "usage: %s [--seed S] [--out receipt.json]\n", argv[0]); return 2; }
    }
    family_daat();
    family_slab_views();
    family_horizon();
    family_lanes();
    family_commute();
    checker_controls();

    uint32_t survivors = 0, rejected = 0, vacuous = 0, plant_reject_ok = 0, plant_reject = 0, plant_survive_ok = 0, plant_survive = 0;
    uint8_t chain[32];
    memset(chain, 0, sizeof chain);
    char hx[65];
    for (uint32_t i = 0; i < g_ncand; i++) {
        Cand *c = &g_cand[i];
        c->verdict = c->held == c->trials && c->trials > 0u ? (c->exercised > 0u ? V_SURVIVOR : V_VACUOUS) : V_REJECTED;
        if (c->verdict == V_SURVIVOR) survivors++; else if (c->verdict == V_VACUOUS) vacuous++; else rejected++;
        if (c->expect == E_MUST_REJECT) { plant_reject++; if (c->verdict == V_REJECTED) plant_reject_ok++; }
        if (c->expect == E_MUST_SURVIVE) { plant_survive++; if (c->verdict == V_SURVIVOR) plant_survive_ok++; }
        if (c->verdict == V_SURVIVOR) {   /* seal: chain = SHA-256(chain || id || 0 || claim || 0 || trials) */
            uint8_t msg[32 + 64 + 200 + 8];
            uint32_t n = 0;
            memcpy(msg, chain, 32); n = 32;
            memcpy(msg + n, c->id, strlen(c->id) + 1u); n += (uint32_t)strlen(c->id) + 1u;
            memcpy(msg + n, c->claim, strlen(c->claim) + 1u); n += (uint32_t)strlen(c->claim) + 1u;
            msg[n++] = (uint8_t)(c->trials & 255u); msg[n++] = (uint8_t)(c->trials >> 8);
            ll_sha256(msg, n, chain);
        }
    }
    int controls_ok = 1;
    for (int k = 0; k < 4; k++) controls_ok &= g_ctl[k].ok;
    const int cavities_ok = g_meter.cavity_state_mismatch == 0u && g_meter.seal_failures == 0u && g_meter.parity_errors == 0u;
    const int pass = controls_ok && cavities_ok && plant_reject_ok == plant_reject && plant_survive_ok == plant_survive;
    hex32(chain, hx);

    static const char *const VNAME[3] = { "rejected", "survivor", "vacuous" };
    for (uint32_t i = 0; i < g_ncand; i++) {
        const Cand *c = &g_cand[i];
        printf("%-9s %-40s held %u/%u exercised %u%s%s\n", VNAME[c->verdict], c->id, c->held, c->trials, c->exercised,
               c->verdict == V_REJECTED ? "  | " : "", c->verdict == V_REJECTED ? c->counter : "");
    }
    for (int k = 0; k < 4; k++) printf("control   %-52s reported %u %s\n", g_ctl[k].name, g_ctl[k].reported, g_ctl[k].ok ? "PASS" : "FAIL");
    printf("PLATO_EXPLORE candidates=%u survivors=%u rejected=%u vacuous=%u planted_false_rejected=%u/%u planted_true_survived=%u/%u "
           "cavities=%u cavities_exact=%u cavity_state_mismatch=%u frames=%u audits=%u seal=%s %s\n",
           g_ncand, survivors, rejected, vacuous, plant_reject_ok, plant_reject, plant_survive_ok, plant_survive,
           g_meter.cavities, g_meter.cavities_exact, g_meter.cavity_state_mismatch, g_meter.frames, g_meter.audits, hx, pass ? "PASS" : "FAIL");

    if (out) {
        FILE *f = fopen(out, "w");
        if (!f) return 2;
        fprintf(f, "{\n \"schema\": \"liquidlight.plato-exploration.v0\",\n \"provenance_tag\": \"measured\",\n \"seed\": \"0x%llx\",\n", (unsigned long long)g_seed);
        fprintf(f, " \"method\": \"candidates are enumerated as full grids from seeded families; each trial runs in one speculative cavity "
                   "(rest, anchor, snapshot, trial, unfold, byte comparison); a candidate survives when it held in every trial and at least one "
                   "trial exercised it\",\n");
        fprintf(f, " \"summary\": {\"candidates\": %u, \"survivors\": %u, \"rejected\": %u, \"vacuous\": %u, \"planted_false_rejected\": \"%u of %u\", "
                   "\"planted_true_survived\": \"%u of %u\", \"pass\": %s},\n", g_ncand, survivors, rejected, vacuous, plant_reject_ok, plant_reject,
                plant_survive_ok, plant_survive, pass ? "true" : "false");
        fprintf(f, " \"cavities\": {\"entered\": %u, \"exact_after_unfold\": %u, \"state_mismatch\": %u, \"seal_audit_failures\": %u, \"parity_errors\": %u, "
                   "\"frames\": %u, \"audits\": %u, \"audit_and_layer2_mismatch_total_inside_trials\": %u},\n", g_meter.cavities, g_meter.cavities_exact,
                g_meter.cavity_state_mismatch, g_meter.seal_failures, g_meter.parity_errors, g_meter.frames, g_meter.audits, g_meter.audit_mismatch_total);
        fprintf(f, " \"checker_controls\": [");
        for (int k = 0; k < 4; k++) { fprintf(f, "%s{\"control\": ", k ? ", " : ""); json_str(f, g_ctl[k].name); fprintf(f, ", \"reported\": %u, \"pass\": %s}", g_ctl[k].reported, g_ctl[k].ok ? "true" : "false"); }
        fprintf(f, "],\n \"survivor_seal_sha256\": \"%s\",\n \"candidates\": [\n", hx);
        for (uint32_t i = 0; i < g_ncand; i++) {
            const Cand *c = &g_cand[i];
            fprintf(f, "  {\"family\": \"%s\", \"id\": \"%s\", \"verdict\": \"%s\", \"trials\": %u, \"held\": %u, \"exercised\": %u, \"planted\": \"%s\", \"claim\": ",
                    c->family, c->id, VNAME[c->verdict], c->trials, c->held, c->exercised,
                    c->expect == E_MUST_REJECT ? "false claim" : (c->expect == E_MUST_SURVIVE ? "true claim" : "no"));
            json_str(f, c->claim);
            if (c->verdict == V_REJECTED) { fprintf(f, ", \"first_counterexample\": "); json_str(f, c->counter); }
            fprintf(f, "}%s\n", i + 1u < g_ncand ? "," : "");
        }
        fprintf(f, " ]\n}\n");
        fclose(f);
    }
    free(g_arena);
    return pass ? 0 : 1;
}
