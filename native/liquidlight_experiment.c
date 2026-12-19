/*
 * liquidlight_experiment.c: the Glass-Shatter Proof schedule (see liquidlight_experiment.h).
 * Freestanding ISO C11, integer only; compiled into the native hosts and into wasm/liquidlight_bench.wasm.
 */
#include "liquidlight_experiment.h"

#define LL_EXP_RESULTS(X) \
    X(observers) X(entities) X(shards) X(droplets) X(ripple_entities) X(glass_bbox_px) \
    X(cold_active) X(cold_audit_mismatch) X(cold_query_count) X(cold_query_steps) X(cold_sharp_queries) X(cold_soft_queries) \
    X(still_frames) X(still_active_total) X(still_sleeping_min) X(still_patch_total) \
    X(anchor_rc_first) X(anchor_rc_intact) \
    X(ripple_frames) X(ripple_active_total) X(ripple_active_peak) X(ripple_sleeping_min) X(ripple_track_advances) \
    X(ripple_query_count) X(ripple_audit_mismatch) X(ripple_track_seen) X(ripple_track_max_residual) \
    X(ripple_track_violations) X(ripple_peak_phase_track) X(ripple_peak_delta_observe) X(ripple_peak_discontinuity) \
    X(ripple_phase_after) X(settle_active_total) \
    X(shatter_frames) X(shatter_ticks_per_frame) X(shatter_active_total) X(shatter_active_peak) X(shatter_active_min) \
    X(shatter_query_count) X(shatter_query_steps) X(shatter_sharp_queries) X(shatter_soft_queries) \
    X(shatter_changed_queries) X(shatter_track_advances) X(shatter_wake_candidates) X(shatter_cells_changed) \
    X(shatter_plate_changed) X(shatter_deposit_updates) X(shatter_entities_moving_peak) X(shatter_audit_mismatch) \
    X(shatter_layer2_mismatch) X(shatter_patch_observers) X(shatter_sleeping_min) X(shatter_peak_discontinuity) \
    X(shatter_peak_delta_observe) X(max_steps) X(accumulator_overflow) \
    X(ring_frames) X(folded_frames) X(ring_bytes_used) X(xor_blocks_peak) X(seal_commits) \
    X(branch_sharp_px) X(branch_soft_px) X(branch_empty_px) \
    X(naive_px) X(naive_matter_px) X(naive_abs_err_sum) X(naive_abs_err_max) X(naive_pos_err_sum) X(naive_neg_err_sum) \
    X(undo_step_status) X(unfold_frames) X(unfold_expected) X(restore_bytes_differing) X(restore_abs_err) \
    X(header_envelope_equal) X(parity_errors) X(leaked_slots) X(freelist_fragments) X(seal_audit_ok) \
    X(layer2_mismatch_after) X(audit_mismatch_after) X(sleeping_after) \
    X(mutation_tested) X(mutation_parity_detected) X(mutation_read_refused) X(mutation_seal_tested) \
    X(mutation_seal_detected) X(cell_mutation_tested) X(cell_mutation_detected) X(envelope_tested) X(envelope_detected) \
    X(replay_frames) X(replay_chain_match) X(replay_unfold_frames) \
    X(nc_wake_mismatch) X(nc_fold_mismatch) X(nc_leak_slots) X(nc_parity_errors) X(nc_restore_differing) \
    X(t00) X(t01) X(t02) X(t03) X(t10) X(t11) X(t12) X(t13) X(t20) X(t21) X(t22) X(t23) X(t30) X(t31) X(t32) X(t33) \
    X(bytes_observers) X(bytes_cells) X(bytes_plate) X(bytes_accumulators) X(bytes_entities) X(bytes_ring) \
    X(bytes_xor_blocks_peak) X(bytes_work) X(bytes_arena) X(lattice_columns_u) X(lattice_columns_v) \
    X(lattice_bits) X(plate_bits) X(cell_count) X(plate_texels) \
    X(chain_cold) X(chain_intact) X(chain_shatter) X(chain_unfolded) X(chain_final)

enum {
#define X(name) R_##name,
    LL_EXP_RESULTS(X)
#undef X
    R_COUNT
};

static const char *const g_names[R_COUNT] = {
#define X(name) #name,
    LL_EXP_RESULTS(X)
#undef X
};

enum { ST_COLD, ST_STILL, ST_RIPPLE, ST_SETTLE, ST_SHATTER, ST_REPLAY, ST_CONTROL, ST_COUNT };
static const uint8_t g_lbl_begin[ST_COUNT] = { LL_XL_COLD_BEGIN, LL_XL_STILL_BEGIN, LL_XL_RIPPLE_BEGIN, LL_XL_SETTLE_BEGIN,
                                               LL_XL_SHATTER_BEGIN, LL_XL_REPLAY_BEGIN, LL_XL_CONTROL_BEGIN };
static const uint8_t g_lbl_end[ST_COUNT] = { LL_XL_COLD_END, LL_XL_STILL_END, LL_XL_RIPPLE_END, LL_XL_SETTLE_END,
                                             LL_XL_SHATTER_END, LL_XL_REPLAY_END, LL_XL_CONTROL_END };
static const uint8_t g_lbl_obs[ST_COUNT] = { LL_XL_OBS_COLD, LL_XL_OBS_STILL, LL_XL_OBS_RIPPLE, LL_XL_OBS_SETTLE,
                                             LL_XL_OBS_SHATTER, LL_XL_OBS_REPLAY, LL_XL_OBS_CONTROL };

enum { K_BUILD, K_FRAME, K_ANCHOR, K_SNAPSHOT, K_RIPPLE, K_FRACTURE, K_SEALBENCH, K_TAGBENCH, K_BRANCH, K_NAIVE, K_UNDO, K_UNFOLD,
       K_COMPARE, K_VERIFY, K_AUDIT, K_MUTATION, K_NC_WAKE, K_NC_FOLD, K_NC_LEAK, K_NC_PARITY, K_NC_RESTORE, K_END };

typedef struct { uint8_t kind, stage, ticks, audit; uint16_t rep, arg; } LlXi;

static const LlXi g_script[] = {
    { K_BUILD, 0, 0, 0, 1, 0 },
    { K_FRAME, ST_COLD, 0, 1, 1, 0 },
    { K_FRAME, ST_STILL, 0, 0, LL_EXP_STILL_FRAMES, 0 },
    { K_ANCHOR, 0, 0, 0, 1, 0 },
    { K_RIPPLE, 0, 0, 0, 1, 1 },
    { K_FRAME, ST_RIPPLE, 1, 1, LL_EXP_RIPPLE_FRAMES, 0 },
    { K_RIPPLE, 0, 0, 0, 1, 0 },
    { K_FRAME, ST_SETTLE, 0, 0, LL_EXP_SETTLE_FRAMES, 0 },
    { K_ANCHOR, 0, 0, 0, 1, 1 },
    { K_SNAPSHOT, 0, 0, 0, 1, 0 },
    { K_SEALBENCH, 0, 0, 0, 8, 0 },
    { K_TAGBENCH, 0, 0, 0, 8, 0 },
    { K_FRACTURE, 0, 0, 0, 1, 0 },
    { K_FRAME, ST_SHATTER, LL_EXP_SHATTER_TICKS, 1, LL_EXP_SHATTER_FRAMES, 0 },
    { K_BRANCH, 0, 0, 0, 1, 0 },
    { K_NAIVE, 0, 0, 0, 8, 0 },
    { K_UNDO, 0, 0, 0, 1, 0 },
    { K_UNFOLD, 0, 0, 0, 1, 0 },
    { K_COMPARE, 0, 0, 0, 1, 0 },
    { K_VERIFY, 0, 0, 0, 1, 0 },
    { K_AUDIT, 0, 0, 0, 1, 0 },
    { K_MUTATION, 0, 0, 0, 1, 0 },
    { K_NC_RESTORE, 0, 0, 0, 1, 0 },
    { K_NC_PARITY, 0, 0, 0, 1, 0 },
    { K_FRACTURE, 0, 0, 0, 1, 1 },
    { K_FRAME, ST_REPLAY, LL_EXP_SHATTER_TICKS, 0, LL_EXP_SHATTER_FRAMES, 1 },
    { K_UNFOLD, 0, 0, 0, 1, 1 },
    { K_FRACTURE, 0, 0, 0, 1, 1 },
    { K_FRAME, ST_REPLAY, LL_EXP_SHATTER_TICKS, 0, LL_EXP_SHATTER_FRAMES, 2 },
    { K_UNFOLD, 0, 0, 0, 1, 1 },
    { K_FRACTURE, 0, 0, 0, 1, 1 },
    { K_FRAME, ST_REPLAY, LL_EXP_SHATTER_TICKS, 0, LL_EXP_SHATTER_FRAMES, 3 },
    { K_UNFOLD, 0, 0, 0, 1, 1 },
    { K_FRACTURE, 0, 0, 0, 1, 1 },
    { K_FRAME, ST_REPLAY, LL_EXP_SHATTER_TICKS, 0, LL_EXP_SHATTER_FRAMES, 4 },
    { K_NC_WAKE, 0, 0, 0, 1, 0 },
    { K_FRAME, ST_CONTROL, LL_EXP_SHATTER_TICKS, 1, 1, 1 },
    { K_NC_FOLD, 0, 0, 0, 1, 0 },
    { K_FRAME, ST_CONTROL, LL_EXP_SHATTER_TICKS, 0, 1, 2 },
    { K_NC_LEAK, 0, 0, 0, 1, 0 },
    { K_END, 0, 0, 0, 1, 0 },
};

#define LL_EXP_CLASS_CAP 16384u
#define LL_EXP_BRANCH_BATCHES 24u

static struct {
    uint32_t n, flags;
    uint64_t seed;
    uint32_t pc, sub, rep;
    uint32_t n_active, obs_pos;
    uint32_t v[4];
    uint64_t rep_a, rep_b;
    uint64_t r[R_COUNT];
    uint64_t chain[LL_EXP_SHATTER_FRAMES];
    LiquidLightFrameHeader anchor_hdr;
    LiquidLightSeal224 anchor_seal;
    uint32_t cls[3][LL_EXP_CLASS_CAP];
    uint32_t cls_n[3];
    uint32_t sink;
    uint32_t mut_addr;
    uint32_t replay_ok;
    uint32_t undone;
} X;

static uint64_t x_mix(uint64_t x) {
    x += UINT64_C(0x9E3779B97F4A7C15);
    x = (x ^ (x >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    x = (x ^ (x >> 27)) * UINT64_C(0x94D049BB133111EB);
    return x ^ (x >> 31);
}

static uint32_t x_unit(uint32_t label, uint32_t count) { X.v[0] = label; X.v[1] = count; X.v[2] = 0u; X.v[3] = 0u; return LL_XOP_UNIT; }
static void x_min(uint64_t *slot, uint64_t v) { if (v < *slot) *slot = v; }
static void x_max(uint64_t *slot, uint64_t v) { if (v > *slot) *slot = v; }

static void x_region(uint32_t *x0, uint32_t *x1, uint32_t *y0, uint32_t *y1) {
    const LiquidLightFrameHeader *h = ll_frame_header();
    const uint32_t mn = h->width < h->height ? h->width : h->height;
    uint32_t rg = (85u * mn) / 1000u;
    if (rg < 8u) rg = 8u;
    const uint32_t xc = h->width / 2u, v0 = (66u * h->height) / 100u;
    *x0 = xc > 5u * rg ? xc - 5u * rg : 0u;
    *x1 = xc + 5u * rg < h->width ? xc + 5u * rg : h->width;
    *y0 = v0 > 6u * rg ? v0 - 6u * rg : 0u;
    *y1 = v0 + 3u * rg < h->height ? v0 + 3u * rg : h->height;
}

static void x_stage_end(uint32_t stage, uint32_t arg) {
    const LlStats *st = ll_stats();
    const LiquidLightFrameHeader *h = ll_frame_header();
    if (stage == ST_COLD) {
        X.r[R_cold_active] = st->woken; X.r[R_cold_query_count] = st->query_count; X.r[R_cold_query_steps] = st->query_steps;
        X.r[R_cold_sharp_queries] = st->sharp_queries; X.r[R_cold_soft_queries] = st->soft_queries;
        X.r[R_chain_cold] = h->chain;
    } else if (stage == ST_STILL) {
        X.r[R_still_frames]++; X.r[R_still_active_total] += st->woken;
        X.r[R_still_patch_total] += h->patch_observers + h->patch_cells + h->patch_plate;
        x_min(&X.r[R_still_sleeping_min], h->n3a_count[0]);
    } else if (stage == ST_RIPPLE) {
        X.r[R_ripple_frames]++; X.r[R_ripple_active_total] += st->woken; x_max(&X.r[R_ripple_active_peak], st->woken);
        x_min(&X.r[R_ripple_sleeping_min], h->n3a_count[0]);
        X.r[R_ripple_track_advances] += st->track_advances; X.r[R_ripple_query_count] += st->query_count;
        x_max(&X.r[R_ripple_peak_phase_track], h->n3a_count[1]);
        x_max(&X.r[R_ripple_peak_delta_observe], h->n3a_count[2]);
        x_max(&X.r[R_ripple_peak_discontinuity], h->n3a_count[3]);
    } else if (stage == ST_SETTLE) {
        X.r[R_settle_active_total] += st->woken;
    } else if (stage == ST_SHATTER) {
        X.chain[X.r[R_shatter_frames] % LL_EXP_SHATTER_FRAMES] = h->chain;
        X.r[R_shatter_frames]++; X.r[R_shatter_active_total] += st->woken;
        x_max(&X.r[R_shatter_active_peak], st->woken); x_min(&X.r[R_shatter_active_min], st->woken);
        X.r[R_shatter_query_count] += st->query_count; X.r[R_shatter_query_steps] += st->query_steps;
        X.r[R_shatter_sharp_queries] += st->sharp_queries; X.r[R_shatter_soft_queries] += st->soft_queries;
        X.r[R_shatter_changed_queries] += st->changed_queries; X.r[R_shatter_track_advances] += st->track_advances;
        X.r[R_shatter_wake_candidates] += st->wake_candidates; X.r[R_shatter_cells_changed] += st->cells_changed;
        X.r[R_shatter_plate_changed] += st->plate_changed; X.r[R_shatter_deposit_updates] += st->deposit_updates;
        x_max(&X.r[R_shatter_entities_moving_peak], st->entities_moving);
        X.r[R_shatter_patch_observers] += h->patch_observers;
        x_min(&X.r[R_shatter_sleeping_min], h->n3a_count[0]);
        x_max(&X.r[R_shatter_peak_discontinuity], h->n3a_count[3]);
        x_max(&X.r[R_shatter_peak_delta_observe], h->n3a_count[2]);
        X.r[R_chain_shatter] = h->chain;
    } else if (stage == ST_REPLAY) {
        if (h->chain == X.chain[X.r[R_replay_frames] % LL_EXP_SHATTER_FRAMES]) X.r[R_replay_chain_match]++;
        X.r[R_replay_frames]++;
    } else if (stage == ST_CONTROL && arg == 2u) {
        X.r[R_nc_fold_mismatch] = ll_verify_layer2();
    }
    X.r[R_max_steps] = st->max_steps;
}

static void x_stage_audit(uint32_t stage, uint32_t arg, uint64_t mismatch) {
    if (stage == ST_COLD) X.r[R_cold_audit_mismatch] = mismatch;
    else if (stage == ST_RIPPLE) {
        X.r[R_ripple_audit_mismatch] += mismatch;
        X.r[R_ripple_track_seen] += ll_audit_info(0);
        x_max(&X.r[R_ripple_track_max_residual], ll_audit_info(1));
        X.r[R_ripple_track_violations] += ll_audit_info(2);
    } else if (stage == ST_SHATTER) X.r[R_shatter_audit_mismatch] += mismatch;
    else if (stage == ST_CONTROL && arg == 1u) X.r[R_nc_wake_mismatch] = mismatch;
}

static void x_classify(void) {
    uint32_t x0, x1, y0, y1, s[3];
    x_region(&x0, &x1, &y0, &y1);
    const uint32_t w = ll_frame_header()->width;
    X.cls_n[0] = 0u; X.cls_n[1] = 0u; X.cls_n[2] = 0u;
    for (uint32_t y = y0; y < y1; y++) {
        for (uint32_t x = x0; x < x1; x++) {
            ll_query_pixel(x, y, s);
            const uint32_t c = (s[0] & 0x40000000u) ? 0u : ((s[2] & 32u) ? 1u : 2u);
            if (X.cls_n[c] < LL_EXP_CLASS_CAP) X.cls[c][X.cls_n[c]++] = y * w + x;
        }
        if (X.cls_n[0] == LL_EXP_CLASS_CAP && X.cls_n[1] == LL_EXP_CLASS_CAP && X.cls_n[2] == LL_EXP_CLASS_CAP) break;
    }
    X.r[R_branch_sharp_px] = X.cls_n[0]; X.r[R_branch_soft_px] = X.cls_n[1]; X.r[R_branch_empty_px] = X.cls_n[2];
}

static void x_branch_batch(uint32_t c) {
    uint32_t s[3];
    const uint32_t w = ll_frame_header()->width, n = X.cls_n[c];
    for (uint32_t i = 0; i < LL_EXP_CLASS_CAP; i++) {
        const uint32_t a = X.cls[c][i % n];
        ll_query_pixel(a % w, a / w, s);
        X.sink ^= s[0] + s[1];
    }
}

static uint32_t x_naive_batch(uint32_t batch) {
    uint32_t x0, x1, y0, y1, s[3], t[3];
    x_region(&x0, &x1, &y0, &y1);
    uint64_t per = UINT64_C(2500000) / (X.n ? X.n : 1u);   /* about 2.5e6 entity tests per batch */
    if (per < 2u) per = 2u;
    if (per > 128u) per = 128u;
    for (uint32_t i = 0; i < (uint32_t)per; i++) {
        const uint64_t h = x_mix(X.seed ^ ((uint64_t)batch << 32) ^ i);
        const uint32_t x = x0 + (uint32_t)(h % (x1 - x0)), y = y0 + (uint32_t)((h >> 32) % (y1 - y0));
        ll_naive_transmittance(x, y, t);
        ll_query_pixel(x, y, s);
        X.r[R_naive_px]++;
        if (s[2] & 32u) X.r[R_naive_matter_px]++;
        for (int c = 0; c < 3; c++) {
            const uint32_t a = t[c] >> 8, b = (s[2] >> (8 + 8 * c)) & 255u;
            const uint32_t d = a > b ? a - b : b - a;
            X.r[R_naive_abs_err_sum] += d;
            if (b > a) X.r[R_naive_pos_err_sum] += d; else X.r[R_naive_neg_err_sum] += d;
            x_max(&X.r[R_naive_abs_err_max], d);
        }
    }
    return (uint32_t)per;
}

static void x_mutation(void) {
    static const uint8_t few[8] = { 0, 17, 40, 63, 64, 91, 100, 127 };
    const LiquidLightFrameHeader *h = ll_frame_header();
    uint32_t *o = ll_observer_words() + (uint64_t)X.mut_addr * 4u;
    for (uint32_t bit = 0; bit < 128u; bit++) {
        uint32_t rgb = 1u, n3a = 1u;
        o[bit >> 5] ^= 1u << (bit & 31u);
        X.r[R_mutation_tested]++;
        if (!ll_carrier16_check(o)) X.r[R_mutation_parity_detected]++;
        if (!ll_observer_read(X.mut_addr, &rgb, &n3a) && rgb == 0u && n3a == 0u) X.r[R_mutation_read_refused]++;
        int do_seal = (X.flags & LL_XF_FULL_SEAL_SWEEP) != 0u;
        for (int k = 0; k < 8 && !do_seal; k++) if (few[k] == bit) do_seal = 1;
        if (do_seal) { X.r[R_mutation_seal_tested]++; if (!ll_seal_audit()) X.r[R_mutation_seal_detected]++; }
        o[bit >> 5] ^= 1u << (bit & 31u);
    }
    uint32_t *c = ll_cell_words();
    const uint32_t n_cells = ll_lattice_info(4);
    uint32_t ci = 0;
    for (uint32_t i = 0; i < n_cells; i++) if ((c[(uint64_t)i * 8u + 7u] >> 4) & 3u) { ci = i; break; }
    for (uint32_t bit = 0; bit < 256u; bit++) {
        c[(uint64_t)ci * 8u + (bit >> 5)] ^= 1u << (bit & 31u);
        X.r[R_cell_mutation_tested]++;
        if (!ll_cell32_check(c + (uint64_t)ci * 8u)) X.r[R_cell_mutation_detected]++;
        c[(uint64_t)ci * 8u + (bit >> 5)] ^= 1u << (bit & 31u);
    }
    uint32_t *e = ll_seal_words();
    for (uint32_t bit = 0; bit < 224u * 8u; bit++) {
        e[bit >> 5] ^= 1u << (bit & 31u);
        X.r[R_envelope_tested]++;
        if (!ll_seal_verify_envelope()) X.r[R_envelope_detected]++;
        e[bit >> 5] ^= 1u << (bit & 31u);
    }
    (void)h;
}

static int x_equal(const void *a, const void *b, uint32_t n) {
    const uint8_t *p = (const uint8_t *)a, *q = (const uint8_t *)b;
    uint32_t d = 0;
    for (uint32_t i = 0; i < n; i++) d |= (uint32_t)(p[i] ^ q[i]);
    return d == 0u;
}

LL_API void ll_exp_begin(uint32_t n_entities, uint64_t seed, uint32_t flags) {
    uint8_t *p = (uint8_t *)&X;
    for (uint32_t i = 0; i < sizeof X; i++) p[i] = 0u;
    X.n = n_entities; X.seed = seed; X.flags = flags;
    X.r[R_still_sleeping_min] = ~UINT64_C(0); X.r[R_ripple_sleeping_min] = ~UINT64_C(0);
    X.r[R_shatter_sleeping_min] = ~UINT64_C(0); X.r[R_shatter_active_min] = ~UINT64_C(0);
    X.r[R_shatter_ticks_per_frame] = LL_EXP_SHATTER_TICKS;
}

LL_API uint32_t ll_exp_value(uint32_t k) { return k < 4u ? X.v[k] : 0u; }
LL_API void ll_exp_report(uint64_t a, uint64_t b) { X.rep_a = a; X.rep_b = b; }
LL_API uint32_t ll_exp_result_count(void) { return R_COUNT; }
LL_API const char *ll_exp_result_name(uint32_t i) { return i < R_COUNT ? g_names[i] : ""; }
LL_API uint64_t ll_exp_result(uint32_t i) { return i < R_COUNT ? X.r[i] : 0u; }

LL_API const char *ll_exp_label_name(uint32_t label) {
    static const char *const names[LL_XL_COUNT] = {
        "", "build", "cold_begin", "cold_end", "still_begin", "still_end", "ripple_begin", "ripple_end", "settle_begin",
        "settle_end", "shatter_begin", "shatter_end", "replay_begin", "replay_end", "control_begin", "control_end",
        "anchor", "fracture", "branch_sharp", "branch_soft", "branch_empty", "naive", "undo", "unfold", "verify",
        "mutation", "seal_commit", "control", "carrier_tag", "", "observe_cold", "observe_still", "observe_ripple",
        "observe_settle", "observe_shatter", "observe_replay", "observe_control", "", "", ""
    };
    return label < LL_XL_COUNT ? names[label] : "";
}

static void x_finish(void) {
    const LlStats *st = ll_stats();
    const LiquidLightFrameHeader *h = ll_frame_header();
    X.r[R_accumulator_overflow] = st->accumulator_overflow;
    X.r[R_seal_commits] = st->seal_commits;
    X.r[R_xor_blocks_peak] = st->xor_blocks_peak;
    for (int a = 0; a < 4; a++) for (int b = 0; b < 4; b++) X.r[R_t00 + a * 4 + b] = st->transitions[a][b];
    X.r[R_bytes_observers] = st->bytes_observers; X.r[R_bytes_cells] = st->bytes_cells; X.r[R_bytes_plate] = st->bytes_plate;
    X.r[R_bytes_accumulators] = st->bytes_accumulators; X.r[R_bytes_entities] = st->bytes_entities;
    X.r[R_bytes_ring] = st->bytes_ring; X.r[R_bytes_xor_blocks_peak] = st->bytes_xor_blocks_peak;
    X.r[R_bytes_work] = st->bytes_work; X.r[R_bytes_arena] = st->bytes_arena;
    X.r[R_lattice_columns_u] = ll_lattice_info(0); X.r[R_lattice_columns_v] = ll_lattice_info(1);
    X.r[R_lattice_bits] = ll_lattice_info(2); X.r[R_plate_bits] = ll_lattice_info(3);
    X.r[R_cell_count] = ll_lattice_info(4); X.r[R_plate_texels] = ll_lattice_info(5);
    X.r[R_chain_final] = h->chain;
}

LL_API uint32_t ll_exp_next(void) {
    for (;;) {
        const LlXi *in = &g_script[X.pc];
        const LlStats *st = ll_stats();
        const LiquidLightFrameHeader *h = ll_frame_header();
        switch (in->kind) {
        case K_BUILD:
            ll_scene_glass_build(X.n, X.seed);
            X.r[R_observers] = (uint64_t)h->width * h->height;
            X.r[R_entities] = ll_entity_count();
            X.r[R_shards] = ll_scene_info(1); X.r[R_droplets] = ll_scene_info(2);
            X.r[R_ripple_entities] = ll_scene_info(3); X.r[R_glass_bbox_px] = ll_scene_info(0);
            X.mut_addr = ((66u * h->height) / 100u - 4u) * h->width + h->width / 2u;
            X.pc++;
            return x_unit(LL_XL_BUILD, X.n);
        case K_FRAME:
            if (X.sub == 0u) {
                X.n_active = ll_frame_begin(in->ticks);
                X.obs_pos = 0u; X.sub = 1u;
                return x_unit(g_lbl_begin[in->stage], X.n_active);
            }
            if (X.sub == 1u) {
                if (X.obs_pos < X.n_active) {
                    const uint32_t count = X.n_active - X.obs_pos < LL_EXP_BATCH ? X.n_active - X.obs_pos : LL_EXP_BATCH;
                    X.v[0] = g_lbl_obs[in->stage]; X.v[1] = X.obs_pos; X.v[2] = count;
                    X.v[3] = in->stage == ST_REPLAY ? in->arg : 0u;
                    X.obs_pos += count;
                    return LL_XOP_OBSERVE;
                }
                X.sub = 2u;
            }
            if (X.sub == 2u) {
                ll_frame_end();
                x_stage_end(in->stage, in->arg);
                X.sub = in->audit ? 3u : 5u;
                return x_unit(g_lbl_end[in->stage], X.n_active);
            }
            if (X.sub == 3u) { ll_audit_reset(); X.sub = 4u; return LL_XOP_AUDIT; }
            if (X.sub == 4u) { x_stage_audit(in->stage, in->arg, X.rep_a); X.sub = 5u; }
            X.sub = 0u;
            if (++X.rep >= in->rep) { X.rep = 0u; X.pc++; }
            continue;
        case K_ANCHOR: {
            const int32_t rc = ll_anchor();
            if (in->arg == 0u) X.r[R_anchor_rc_first] = (uint64_t)(uint32_t)rc;
            else {
                X.r[R_anchor_rc_intact] = (uint64_t)(uint32_t)rc;
                X.anchor_hdr = *ll_frame_header(); X.anchor_seal = *ll_seal_envelope();
                X.r[R_chain_intact] = h->chain;
                X.r[R_ripple_phase_after] = ll_scene_info(5);
            }
            X.pc++;
            return x_unit(LL_XL_ANCHOR, 1u);
        }
        case K_SNAPSHOT:
            X.pc++; X.v[0] = 0u; X.v[1] = 0u; X.v[2] = 0u; X.v[3] = 0u;
            return LL_XOP_SNAPSHOT;
        case K_RIPPLE:
            ll_scene_ripple(in->arg);
            X.pc++;
            continue;
        case K_FRACTURE:
            ll_scene_fracture();
            X.pc++;
            return x_unit(LL_XL_FRACTURE, X.n);
        case K_SEALBENCH:
            ll_bench_seal_commit(256u);
            if (++X.rep >= in->rep) { X.rep = 0u; X.pc++; }
            return x_unit(LL_XL_SEAL_COMMIT, 256u);
        case K_TAGBENCH:
            X.sink ^= (uint32_t)ll_bench_carrier_tags(65536u);
            if (++X.rep >= in->rep) { X.rep = 0u; X.pc++; }
            return x_unit(LL_XL_CARRIER_TAG, 65536u);
        case K_BRANCH: {
            if (X.sub == 0u) {
                X.r[R_shatter_layer2_mismatch] = ll_verify_layer2();
                X.r[R_ring_frames] = st->ring_frames; X.r[R_folded_frames] = ll_lattice_info(8);
                X.r[R_ring_bytes_used] = st->ring_bytes_used;
                x_classify();
                X.sub = 1u; X.rep = 0u;
            }
            const uint32_t c = (X.sub - 1u);
            if (c >= 3u) { X.sub = 0u; X.rep = 0u; X.pc++; continue; }
            if (X.cls_n[c] < 64u || X.rep >= LL_EXP_BRANCH_BATCHES) { X.sub++; X.rep = 0u; continue; }
            x_branch_batch(c);
            X.rep++;
            return x_unit(LL_XL_BRANCH_SHARP + c, LL_EXP_CLASS_CAP);
        }
        case K_NAIVE: {
            const uint32_t per = x_naive_batch(X.rep);
            if (++X.rep >= in->rep) { X.rep = 0u; X.pc++; }
            return x_unit(LL_XL_NAIVE, per);
        }
        case K_UNDO: {
            const int32_t rc = ll_undo_frame();
            if (rc == 1) {
                X.undone = 1u;
                X.r[R_undo_step_status] = ll_frame_header()->chain == X.chain[LL_EXP_SHATTER_FRAMES - 2u] ? 1u : 0u;
            } else {
                X.r[R_undo_step_status] = 2u;   /* no step-exact frame in the ring at this lattice and entity count */
            }
            X.pc++;
            return x_unit(LL_XL_UNDO, 1u);
        }
        case K_UNFOLD: {
            const int32_t rc = ll_unfold_to_anchor();
            if (in->arg == 0u) {
                X.r[R_unfold_frames] = (uint64_t)(uint32_t)rc;
                X.r[R_unfold_expected] = LL_EXP_SHATTER_FRAMES - X.undone;
            } else {
                X.r[R_replay_unfold_frames] += (uint64_t)(uint32_t)rc;
            }
            X.pc++;
            return x_unit(LL_XL_UNFOLD, (uint32_t)rc);
        }
        case K_COMPARE:
            if (X.sub == 0u) { X.sub = 1u; X.v[0] = 0u; X.v[1] = 0u; X.v[2] = 0u; X.v[3] = 0u; return LL_XOP_COMPARE; }
            X.r[R_restore_bytes_differing] = X.rep_a; X.r[R_restore_abs_err] = X.rep_b;
            X.sub = 0u; X.pc++;
            continue;
        case K_VERIFY:
            X.r[R_header_envelope_equal] = (x_equal(&X.anchor_hdr, ll_frame_header(), sizeof X.anchor_hdr)
                                         && x_equal(&X.anchor_seal, ll_seal_envelope(), sizeof X.anchor_seal)) ? 1u : 0u;
            X.r[R_parity_errors] = ll_parity_scan();
            X.r[R_leaked_slots] = st->xor_blocks_in_use;
            X.r[R_freelist_fragments] = st->freelist_fragments;
            X.r[R_seal_audit_ok] = (uint64_t)ll_seal_audit();
            X.r[R_layer2_mismatch_after] = ll_verify_layer2();
            X.r[R_sleeping_after] = h->n3a_count[0];
            X.r[R_chain_unfolded] = h->chain;
            X.pc++;
            return x_unit(LL_XL_VERIFY, 1u);
        case K_AUDIT:
            if (X.sub == 0u) { ll_audit_reset(); X.sub = 1u; return LL_XOP_AUDIT; }
            X.r[R_audit_mismatch_after] = X.rep_a;
            X.sub = 0u; X.pc++;
            continue;
        case K_MUTATION:
            x_mutation();
            X.pc++;
            return x_unit(LL_XL_MUTATION, 128u);
        case K_NC_RESTORE: {
            uint32_t *o = ll_observer_words() + (uint64_t)X.mut_addr * 4u;
            if (X.sub == 0u) { o[0] ^= 4u; X.sub = 1u; X.v[0] = 1u; X.v[1] = 0u; X.v[2] = 0u; X.v[3] = 0u; return LL_XOP_COMPARE; }
            o[0] ^= 4u;
            X.r[R_nc_restore_differing] = X.rep_a;
            X.sub = 0u; X.pc++;
            continue;
        }
        case K_NC_PARITY: {
            uint32_t *o = ll_observer_words() + (uint64_t)X.mut_addr * 4u;
            o[1] ^= 32u;
            X.r[R_nc_parity_errors] = ll_parity_scan();
            o[1] ^= 32u;
            X.pc++;
            return x_unit(LL_XL_CONTROL, 1u);
        }
        case K_NC_WAKE:
            ll_negative_control(LL_NC_SUPPRESS_WAKE);
            X.pc++;
            continue;
        case K_NC_FOLD:
            ll_negative_control(LL_NC_SKIP_FOLD);
            X.pc++;
            continue;
        case K_NC_LEAK:
            ll_negative_control(LL_NC_LEAK_BLOCK);
            ll_unfold_to_anchor();
            X.r[R_nc_leak_slots] = ll_stats()->xor_blocks_in_use;
            X.pc++;
            return x_unit(LL_XL_CONTROL, 1u);
        default:
            x_finish();
            return LL_XOP_DONE;
        }
    }
}
