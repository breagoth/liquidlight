/*
 * bench_glass_shatter.c: host of the falsifiable Glass-Shatter Proof Benchmark.
 *
 * The experiment schedule is native/liquidlight_experiment.c (one step machine for every backend). This host
 * supplies the clock, the observer backend, and the reference copy for the restore comparison, then writes
 * one JSON document. The Metal host (native/liquidlight_metal.mm) reuses this file with LL_BENCH_NO_MAIN and
 * its own backend.
 *
 * Latency samples are means over one batch of up to 4,096 consecutive active observers (the host clock ticks
 * at 41.67 ns on Apple silicon, so single observers are below its resolution). Operation counts come from the
 * core and are exact.
 *
 * Criteria fixed before the first run (evaluated per lattice across the entity ramp, written to the JSON):
 *   C1  max query steps <= 12 at every entity count                      (structural, noise-free)
 *   C2  state_mismatch == 0 on every audited frame at every entity count (exact active-pixel isolation)
 *   C3  p50 per-active-observer latency: max/min across N <= 1.60 and |log-log slope| <= 0.05
 *   C4  p95: max/min <= 2.00;  p99: max/min <= 3.00
 *       C3 and C4 are evaluated on the per-batch minimum over five identical passes of the shatter (the first
 *       pass and four replays, each after an unwind to the anchor). The replays were added after smoke runs on a 390 x 844 lattice
 *       showed host preemption (load average near 20) inside single-pass percentiles, and before any run on the
 *       two certified lattices. The thresholds did not change. First-pass percentiles are reported next to them.
 *   C5  cost control: per-pixel latency of the per-entity reference has log-log slope >= 0.80 against N
 *   C6  Stage 1 still-scene sleep ratio > 0.95
 *   C7  Stage 3: restore_abs_err == 0, bytes differing == 0, leaked slots == 0, parity errors == 0,
 *       128/128 single-bit alterations detected by parity and refused by the fail-closed read
 *   C8  every negative control leaves zero (suppressed wake, skipped fold, kept block, flipped bit, altered restore)
 */
#define _POSIX_C_SOURCE 200809L
#define _DARWIN_C_SOURCE 1

#include "../native/liquidlight_core.h"
#include "../native/liquidlight_experiment.h"
#include "bench_glass_shatter.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/resource.h>
#ifdef __APPLE__
#include <pthread.h>
#include <sys/sysctl.h>
#endif

static double now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e9 + (double)ts.tv_nsec;
}

typedef struct { double *v; size_t n, cap; double total_ns; uint64_t items; } Series;

static void series_push(Series *s, double value, double ns, uint64_t items) {
    if (s->n == s->cap) { s->cap = s->cap ? s->cap * 2 : 256; s->v = realloc(s->v, s->cap * sizeof(double)); }
    s->v[s->n++] = value;
    s->total_ns += ns;
    s->items += items;
}

static int cmp_d(const void *a, const void *b) { const double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }

static double series_pct(const Series *s, double q) {
    if (s->n == 0) return 0.0;
    double *c = malloc(s->n * sizeof(double));
    memcpy(c, s->v, s->n * sizeof(double));
    qsort(c, s->n, sizeof(double), cmp_d);
    size_t i = (size_t)(q * (double)(s->n - 1) + 0.5);
    if (i >= s->n) i = s->n - 1;
    const double r = c[i];
    free(c);
    return r;
}

typedef struct {
    uint32_t n;
    uint64_t *r;                 /* result vector from the step machine                    */
    Series per_item[LL_XL_COUNT];/* ns per item, one sample per unit or per observe batch  */
    Series per_unit[LL_XL_COUNT];/* ns per unit                                            */
    Series rep[1 + LL_EXP_REPLICAS]; /* shatter observe batches: first pass and each replay */
    Series best;                 /* per-batch minimum over the passes                      */
    double wall_s;
    double gpu_observe_s, gpu_audit_s;
    uint64_t gpu_observe_items, gpu_audit_items;
    long peak_rss_bytes;
} Run;

static uint64_t result_of(const Run *run, const char *name) {
    const uint32_t count = ll_exp_result_count();
    for (uint32_t i = 0; i < count; i++) if (strcmp(ll_exp_result_name(i), name) == 0) return run->r[i];
    fprintf(stderr, "unknown result %s\n", name);
    exit(3);
}

#ifndef LL_BENCH_NO_MAIN
/* default backend: the C11 core on the CPU */
static void cpu_observe(void *ctx, uint32_t first, uint32_t count) { (void)ctx; ll_observe_batch(first, count); }
static uint32_t cpu_audit(void *ctx) { (void)ctx; return ll_audit_rows(0u, ll_frame_header()->height); }
#endif

static void run_free(Run *run) {
    for (unsigned i = 0; i < LL_XL_COUNT; i++) { free(run->per_item[i].v); free(run->per_unit[i].v); }
    for (unsigned i = 0; i <= LL_EXP_REPLICAS; i++) free(run->rep[i].v);
    free(run->best.v);
    free(run->r);
}

static int run_one(uint32_t w, uint32_t h, uint32_t n, uint64_t seed, uint32_t flags, uint32_t ring_mb,
                   LlBenchBackend *be, Run *run, int quiet) {
    LlConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    memset(run, 0, sizeof *run);
    cfg.width = w; cfg.height = h; cfg.cell_shift = 4; cfg.plate_bits = 10;
    cfg.max_entities = n + 16u;
    cfg.ring_bytes = ring_mb << 20;
    const uint64_t bytes = ll_arena_bytes(&cfg);
    void *arena = be->arena_alloc ? be->arena_alloc(be->ctx, bytes) : malloc((size_t)bytes);
    if (!arena) { fprintf(stderr, "arena allocation of %llu bytes failed\n", (unsigned long long)bytes); return 0; }
    if (ll_init(arena, bytes, &cfg) != 0) { fprintf(stderr, "ll_init failed\n"); return 0; }
    if (be->prepare) be->prepare(be->ctx);
    const size_t px = (size_t)w * h, ncell = ll_lattice_info(4), ntex = ll_lattice_info(5);
    uint8_t *ref_obs = NULL, *ref_cell = NULL, *ref_plate = NULL;
    run->n = n;
    ll_exp_begin(n, seed, flags);
    const double t_start = now_ns();
    for (;;) {
        const double t0 = now_ns();
        const uint32_t op = ll_exp_next();
        if (op == LL_XOP_DONE) break;
        if (op == LL_XOP_OBSERVE) {
            const uint32_t label = ll_exp_value(0), first = ll_exp_value(1), count = ll_exp_value(2);
            const double t1 = now_ns();
            be->observe(be->ctx, first, count);
            const double dt = now_ns() - t1;
            if (count >= 256u) series_push(&run->per_item[label], dt / (double)count, dt, count);
            else { run->per_item[label].total_ns += dt; run->per_item[label].items += count; }
            if (count >= 256u && (label == LL_XL_OBS_SHATTER || label == LL_XL_OBS_REPLAY)) {
                const uint32_t replica = label == LL_XL_OBS_SHATTER ? 0u : ll_exp_value(3);
                if (replica <= LL_EXP_REPLICAS) series_push(&run->rep[replica], dt / (double)count, dt, count);
            }
        } else if (op == LL_XOP_UNIT) {
            const double dt = now_ns() - t0;
            const uint32_t label = ll_exp_value(0), count = ll_exp_value(1);
            series_push(&run->per_unit[label], dt, dt, 1u);
            if (count) series_push(&run->per_item[label], dt / (double)count, dt, count);
        } else if (op == LL_XOP_AUDIT) {
            ll_exp_report(be->audit(be->ctx), 0u);
        } else if (op == LL_XOP_SNAPSHOT) {
            ref_obs = malloc(px * 16); ref_cell = malloc(ncell * 32); ref_plate = malloc(ntex * 16);
            if (!ref_obs || !ref_cell || !ref_plate) { fprintf(stderr, "reference copy allocation failed\n"); return 0; }
            memcpy(ref_obs, ll_observer_words(), px * 16);
            memcpy(ref_cell, ll_cell_words(), ncell * 32);
            memcpy(ref_plate, ll_plate_words(), ntex * 16);
        } else if (op == LL_XOP_COMPARE) {
            uint64_t differing = 0, worst = 0;
            const uint8_t *o = (const uint8_t *)ll_observer_words(), *c = (const uint8_t *)ll_cell_words();
            const uint8_t *p = (const uint8_t *)ll_plate_words();
            for (size_t i = 0; i < px * 16; i++) differing += ref_obs[i] != o[i];
            for (size_t i = 0; i < ncell * 32; i++) differing += ref_cell[i] != c[i];
            for (size_t i = 0; i < ntex * 16; i++) differing += ref_plate[i] != p[i];
            const uint32_t *a = (const uint32_t *)(const void *)ref_obs, *b = ll_observer_words();
            for (size_t i = 0; i < px; i++) {
                const uint64_t pa = (uint64_t)(a[i * 4] & LL_MANT_MASK) | ((uint64_t)(a[i * 4 + 1] & LL_MANT_MASK) << 23);
                const uint64_t pb = (uint64_t)(b[i * 4] & LL_MANT_MASK) | ((uint64_t)(b[i * 4 + 1] & LL_MANT_MASK) << 23);
                for (int ch = 0; ch < 3; ch++) {
                    const int64_t x = (int64_t)((pa >> (10 * ch)) & 1023), y = (int64_t)((pb >> (10 * ch)) & 1023);
                    const uint64_t d = (uint64_t)(x > y ? x - y : y - x);
                    if (d > worst) worst = d;
                }
            }
            ll_exp_report(differing, worst);
        }
    }
    run->wall_s = (now_ns() - t_start) * 1e-9;
    {   /* identical passes: the per-batch minimum removes host preemption from each sample */
        size_t m = run->rep[0].n;
        for (unsigned k = 1; k <= LL_EXP_REPLICAS; k++) if (run->rep[k].n < m) m = run->rep[k].n;
        for (size_t i = 0; i < m; i++) {
            double v = run->rep[0].v[i];
            for (unsigned k = 1; k <= LL_EXP_REPLICAS; k++) if (run->rep[k].v[i] < v) v = run->rep[k].v[i];
            series_push(&run->best, v, 0.0, 0u);
        }
    }
    const uint32_t count = ll_exp_result_count();
    run->r = malloc(count * sizeof(uint64_t));
    for (uint32_t i = 0; i < count; i++) run->r[i] = ll_exp_result(i);
    run->gpu_observe_s = be->gpu_observe_s; run->gpu_audit_s = be->gpu_audit_s;
    run->gpu_observe_items = be->gpu_observe_items; run->gpu_audit_items = be->gpu_audit_items;
    be->gpu_observe_s = 0.0; be->gpu_audit_s = 0.0; be->gpu_observe_items = 0; be->gpu_audit_items = 0;
    struct rusage ru;
    getrusage(RUSAGE_SELF, &ru);
    run->peak_rss_bytes = ru.ru_maxrss;
    if (be->release) be->release(be->ctx);
    free(ref_obs); free(ref_cell); free(ref_plate);
    if (be->arena_free) be->arena_free(be->ctx, arena, bytes); else free(arena);
    if (!quiet) {
        const Series *s = &run->best;
        fprintf(stderr, "  %ux%u N=%-8u steps<=%llu audit_mismatch=%llu shatter p50/p95/p99 = %.1f / %.1f / %.1f ns per active observer"
                        " (%zu batches, best of 5 passes), restore_abs_err=%llu, %.1f s\n", w, h, n,
                (unsigned long long)result_of(run, "max_steps"), (unsigned long long)result_of(run, "shatter_audit_mismatch"),
                series_pct(s, 0.50), series_pct(s, 0.95), series_pct(s, 0.99), s->n,
                (unsigned long long)result_of(run, "restore_abs_err"), run->wall_s);
    }
    return 1;
}

static void json_series(FILE *f, const char *key, const Series *item, const Series *unit) {
    fprintf(f, "        \"%s\": {\"samples\": %zu, \"items\": %llu, \"total_ms\": %.4f, \"ns_per_item_min\": %.3f, \"ns_per_item_p50\": %.3f, "
               "\"ns_per_item_p95\": %.3f, \"ns_per_item_p99\": %.3f, \"ns_per_item_mean\": %.3f, \"unit_ms_p50\": %.5f, \"unit_ms_max\": %.5f}",
            key, item->n, (unsigned long long)item->items, item->total_ns * 1e-6, series_pct(item, 0.0), series_pct(item, 0.50), series_pct(item, 0.95),
            series_pct(item, 0.99), item->items ? item->total_ns / (double)item->items : 0.0,
            series_pct(unit, 0.50) * 1e-6, series_pct(unit, 1.0) * 1e-6);
}

static double slope_loglog(const double *x, const double *y, int n) {
    double sx = 0, sy = 0, sxx = 0, sxy = 0;
    int m = 0;
    for (int i = 0; i < n; i++) {
        if (x[i] <= 0 || y[i] <= 0) continue;
        const double lx = log(x[i]), ly = log(y[i]);
        sx += lx; sy += ly; sxx += lx * lx; sxy += lx * ly; m++;
    }
    const double den = (double)m * sxx - sx * sx;
    return (m >= 2 && den != 0.0) ? ((double)m * sxy - sx * sy) / den : 0.0;
}

static void host_info(FILE *f) {
    char model[128] = "unknown", brand[128] = "unknown", osver[64] = "unknown";
    uint64_t mem = 0; int ncpu = 0;
#ifdef __APPLE__
    size_t len = sizeof model; sysctlbyname("hw.model", model, &len, NULL, 0);
    len = sizeof brand; sysctlbyname("machdep.cpu.brand_string", brand, &len, NULL, 0);
    len = sizeof osver; sysctlbyname("kern.osproductversion", osver, &len, NULL, 0);
    len = sizeof mem; sysctlbyname("hw.memsize", &mem, &len, NULL, 0);
    len = sizeof ncpu; sysctlbyname("hw.ncpu", &ncpu, &len, NULL, 0);
#endif
    double la[3] = { 0, 0, 0 };
    getloadavg(la, 3);
    time_t now = time(NULL);
    char stamp[64];
    strftime(stamp, sizeof stamp, "%Y-%m-%dT%H:%M:%SZ", gmtime(&now));
    fprintf(f, "  \"host\": {\"model\": \"%s\", \"cpu\": \"%s\", \"logical_cpus\": %d, \"memory_bytes\": %llu, \"os_version\": \"%s\", "
               "\"load_average_1m\": %.2f, \"load_average_5m\": %.2f, \"measured_utc\": \"%s\", \"compiler\": \"%s\"},\n",
            model, brand, ncpu, (unsigned long long)mem, osver, la[0], la[1], stamp, __VERSION__);
}

int ll_bench_main(int argc, char **argv, LlBenchBackend *be) {
    uint32_t lat_w[8], lat_h[8]; int n_lat = 0;
    uint32_t ns[16]; int n_ns = 0;
    const char *out_path = NULL, *label = be->name;
    uint64_t seed = UINT64_C(0x51A7C0FFEE);
    uint32_t ring_mb = 64u;
    int quiet = 0, full_sweep_all = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--lattice") && i + 1 < argc) {
            const char *v = argv[++i];
            if (!strcmp(v, "mobile")) { lat_w[n_lat] = 1170; lat_h[n_lat++] = 2532; }
            else if (!strcmp(v, "4k")) { lat_w[n_lat] = 3840; lat_h[n_lat++] = 2160; }
            else if (sscanf(v, "%ux%u", &lat_w[n_lat], &lat_h[n_lat]) == 2) n_lat++;
        } else if (!strcmp(argv[i], "--n") && i + 1 < argc) {
            char *copy = strdup(argv[++i]);
            for (char *tok = strtok(copy, ","); tok && n_ns < 16; tok = strtok(NULL, ",")) ns[n_ns++] = (uint32_t)strtoul(tok, NULL, 10);
            free(copy);
        } else if (!strcmp(argv[i], "--out") && i + 1 < argc) out_path = argv[++i];
        else if (!strcmp(argv[i], "--backend-name") && i + 1 < argc) label = argv[++i];
        else if (!strcmp(argv[i], "--seed") && i + 1 < argc) seed = strtoull(argv[++i], NULL, 0);
        else if (!strcmp(argv[i], "--ring-mb") && i + 1 < argc) ring_mb = (uint32_t)strtoul(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--quiet")) quiet = 1;
        else if (!strcmp(argv[i], "--full-seal-sweep")) full_sweep_all = 1;
    }
    if (n_lat == 0) { lat_w[0] = 1170; lat_h[0] = 2532; lat_w[1] = 3840; lat_h[1] = 2160; n_lat = 2; }
    if (n_ns == 0) { ns[0] = 100; ns[1] = 1000; ns[2] = 10000; ns[3] = 100000; ns[4] = 1000000; n_ns = 5; }
#ifdef __APPLE__
    pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
#endif
    FILE *f = out_path ? fopen(out_path, "w") : stdout;
    if (!f) { fprintf(stderr, "cannot open %s\n", out_path); return 2; }
    int all_ok = 1;
    fprintf(f, "{\n  \"schema\": \"liquidlight.glass-shatter.backend.v0\",\n  \"backend\": \"%s\",\n", label);
    fprintf(f, "  \"provenance_tag\": \"measured\",\n");
    host_info(f);
    if (be->describe) be->describe(be->ctx, f);
    fprintf(f, "  \"experiment\": {\"seed\": \"0x%llx\", \"batch_observers\": %u, \"still_frames\": %u, \"ripple_frames\": %u, "
               "\"shatter_frames\": %u, \"shatter_ticks_per_frame\": %u, \"replay_frames\": %u, \"ring_mebibytes\": %u, "
               "\"cell_shift\": 4, \"plate_bits\": 10, \"step_budget\": %u},\n",
            (unsigned long long)seed, LL_EXP_BATCH, LL_EXP_STILL_FRAMES, LL_EXP_RIPPLE_FRAMES, LL_EXP_SHATTER_FRAMES,
            LL_EXP_SHATTER_TICKS, LL_EXP_REPLAY_FRAMES, ring_mb, LL_STEP_BUDGET);
    fprintf(f, "  \"lattices\": [\n");
    for (int li = 0; li < n_lat; li++) {
        Run *runs = calloc((size_t)n_ns, sizeof(Run));
        if (!quiet) fprintf(stderr, "[%s] lattice %ux%u\n", label, lat_w[li], lat_h[li]);
        for (int k = 0; k < n_ns; k++) {
            const uint32_t flags = (k == 0 || full_sweep_all) ? LL_XF_FULL_SEAL_SWEEP : 0u;
            if (!run_one(lat_w[li], lat_h[li], ns[k], seed, flags, ring_mb, be, &runs[k], quiet)) return 2;
        }
        fprintf(f, "    {\n      \"width\": %u, \"height\": %u, \"observers\": %llu,\n      \"runs\": [\n", lat_w[li], lat_h[li],
                (unsigned long long)lat_w[li] * lat_h[li]);
        double xs[16], p50[16], p95[16], p99[16], naive[16];
        int c1 = 1, c2 = 1, c6 = 1, c7 = 1, c8 = 1;
        for (int k = 0; k < n_ns; k++) {
            const Run *r = &runs[k];
            const double obs = (double)result_of(r, "observers");
            fprintf(f, "      {\n        \"entities\": %u,\n        \"wall_seconds\": %.3f,\n        \"peak_rss_bytes\": %ld,\n", r->n, r->wall_s, r->peak_rss_bytes);
            fprintf(f, "        \"results\": {");
            const uint32_t count = ll_exp_result_count();
            for (uint32_t i = 0; i < count; i++) {
                const char *nm = ll_exp_result_name(i);
                if (strncmp(nm, "chain_", 6) == 0) fprintf(f, "%s\"%s\": \"%016llx\"", i ? ", " : "", nm, (unsigned long long)r->r[i]);
                else fprintf(f, "%s\"%s\": %llu", i ? ", " : "", nm, (unsigned long long)r->r[i]);
            }
            fprintf(f, "},\n        \"timing\": {\n");
            int first = 1;
            for (uint32_t lb = 1; lb < LL_XL_COUNT; lb++) {
                if (r->per_item[lb].n == 0 && r->per_unit[lb].n == 0 && r->per_item[lb].items == 0) continue;
                if (!first) fprintf(f, ",\n");
                first = 0;
                char key[64];
                snprintf(key, sizeof key, "%s", ll_exp_label_name(lb));
                json_series(f, key, &r->per_item[lb], &r->per_unit[lb]);
            }
            fprintf(f, "\n        },\n");
            const double still_sleep = (double)result_of(r, "still_sleeping_min") / obs;
            const double ripple_sleep = (double)result_of(r, "ripple_sleeping_min") / obs;
            const double qc = (double)result_of(r, "shatter_query_count");
            fprintf(f, "        \"stage2_latency_ns_per_active_observer\": {\"timed_region\": \"query + observer commit + N2 tuple + two seal tags\", "
                       "\"batches\": %zu, \"first_pass\": {\"p50\": %.3f, \"p95\": %.3f, \"p99\": %.3f}, "
                       "\"best_of_passes\": {\"passes\": %u, \"p50\": %.3f, \"p95\": %.3f, \"p99\": %.3f}},\n",
                    r->best.n, series_pct(&r->rep[0], 0.50), series_pct(&r->rep[0], 0.95), series_pct(&r->rep[0], 0.99),
                    1u + LL_EXP_REPLICAS, series_pct(&r->best, 0.50), series_pct(&r->best, 0.95), series_pct(&r->best, 0.99));
            fprintf(f, "        \"derived\": {\"stage1_still_sleep_ratio\": %.6f, \"stage1_ripple_sleep_ratio_min\": %.6f, "
                       "\"stage1_cold_frame_ms\": %.3f, \"stage1_cold_ns_per_observer_p50\": %.3f, \"stage1_still_frame_us_p50\": %.3f, "
                       "\"stage2_mean_steps_per_query\": %.4f, \"stage2_changed_fraction_of_queries\": %.6f, "
                       "\"stage2_active_fraction_peak\": %.6f, \"stage2_world_field_wake_ms_p50\": %.4f, \"stage3_unfold_ms\": %.3f, "
                       "\"seal_envelope_commit_ns\": %.1f, \"seal_carrier_tag_ns\": %.2f, "
                       "\"reference_mean_abs_transmittance_err\": %.5f, \"reference_mean_signed_transmittance_err\": %.5f",
                    still_sleep, ripple_sleep,
                    (r->per_unit[LL_XL_COLD_BEGIN].total_ns + r->per_item[LL_XL_OBS_COLD].total_ns + r->per_unit[LL_XL_COLD_END].total_ns) * 1e-6,
                    series_pct(&r->per_item[LL_XL_OBS_COLD], 0.50),
                    (series_pct(&r->per_unit[LL_XL_STILL_BEGIN], 0.50) + series_pct(&r->per_unit[LL_XL_STILL_END], 0.50)) * 1e-3,
                    qc > 0 ? (double)result_of(r, "shatter_query_steps") / qc : 0.0,
                    qc > 0 ? (double)result_of(r, "shatter_changed_queries") / qc : 0.0,
                    (double)result_of(r, "shatter_active_peak") / obs,
                    series_pct(&r->per_unit[LL_XL_SHATTER_BEGIN], 0.50) * 1e-6,
                    series_pct(&r->per_unit[LL_XL_UNFOLD], 0.50) * 1e-6,
                    series_pct(&r->per_item[LL_XL_SEAL_COMMIT], 0.50), series_pct(&r->per_item[LL_XL_CARRIER_TAG], 0.50),
                    result_of(r, "naive_px") ? (double)result_of(r, "naive_abs_err_sum") / (255.0 * 3.0 * (double)result_of(r, "naive_px")) : 0.0,
                    result_of(r, "naive_px") ? ((double)result_of(r, "naive_pos_err_sum") - (double)result_of(r, "naive_neg_err_sum"))
                                               / (255.0 * 3.0 * (double)result_of(r, "naive_px")) : 0.0);
            if (r->gpu_observe_items) fprintf(f, ", \"gpu_ns_per_active_observer\": %.3f", r->gpu_observe_s * 1e9 / (double)r->gpu_observe_items);
            if (r->gpu_audit_items) fprintf(f, ", \"gpu_full_lattice_ns_per_observer\": %.4f", r->gpu_audit_s * 1e9 / (double)r->gpu_audit_items);
            fprintf(f, "}\n      }%s\n", k + 1 < n_ns ? "," : "");
            xs[k] = (double)r->n;
            p50[k] = series_pct(&r->best, 0.50);
            p95[k] = series_pct(&r->best, 0.95);
            p99[k] = series_pct(&r->best, 0.99);
            naive[k] = series_pct(&r->per_item[LL_XL_NAIVE], 0.50);
            if (result_of(r, "max_steps") > LL_STEP_BUDGET) c1 = 0;
            if (result_of(r, "cold_audit_mismatch") | result_of(r, "ripple_audit_mismatch") | result_of(r, "shatter_audit_mismatch")
                | result_of(r, "audit_mismatch_after") | result_of(r, "ripple_track_violations")) c2 = 0;
            if (!(still_sleep > 0.95)) c6 = 0;
            if (result_of(r, "restore_abs_err") | result_of(r, "restore_bytes_differing") | result_of(r, "leaked_slots")
                | result_of(r, "parity_errors") | result_of(r, "layer2_mismatch_after") | result_of(r, "shatter_layer2_mismatch")) c7 = 0;
            if (result_of(r, "mutation_parity_detected") != 128 || result_of(r, "mutation_read_refused") != 128
                || result_of(r, "mutation_seal_detected") != result_of(r, "mutation_seal_tested")
                || result_of(r, "envelope_detected") != result_of(r, "envelope_tested")
                || result_of(r, "seal_audit_ok") != 1 || result_of(r, "header_envelope_equal") != 1
                || result_of(r, "freelist_fragments") != 1 || result_of(r, "unfold_frames") != result_of(r, "unfold_expected")
                || result_of(r, "replay_chain_match") != result_of(r, "replay_frames") || result_of(r, "undo_step_status") == 0
                || result_of(r, "replay_unfold_frames") != (LL_EXP_REPLICAS - 1u) * LL_EXP_SHATTER_FRAMES) c7 = 0;
            if (!result_of(r, "nc_wake_mismatch") || !result_of(r, "nc_fold_mismatch") || !result_of(r, "nc_leak_slots")
                || !result_of(r, "nc_parity_errors") || !result_of(r, "nc_restore_differing")) c8 = 0;
        }
        double mn50 = 1e300, mx50 = 0, mn95 = 1e300, mx95 = 0, mn99 = 1e300, mx99 = 0;
        for (int k = 0; k < n_ns; k++) {
            if (p50[k] < mn50) mn50 = p50[k];
            if (p50[k] > mx50) mx50 = p50[k];
            if (p95[k] < mn95) mn95 = p95[k];
            if (p95[k] > mx95) mx95 = p95[k];
            if (p99[k] < mn99) mn99 = p99[k];
            if (p99[k] > mx99) mx99 = p99[k];
        }
        const double s50 = slope_loglog(xs, p50, n_ns), sn = slope_loglog(xs, naive, n_ns);
        const double r50 = mn50 > 0 ? mx50 / mn50 : 0, r95 = mn95 > 0 ? mx95 / mn95 : 0, r99 = mn99 > 0 ? mx99 / mn99 : 0;
        const int c3 = n_ns < 2 || (r50 <= 1.60 && fabs(s50) <= 0.05);
        const int c4 = n_ns < 2 || (r95 <= 2.00 && r99 <= 3.00);
        const int c5 = n_ns < 2 || sn >= 0.80;
        fprintf(f, "      ],\n      \"criteria\": {\n");
        fprintf(f, "        \"C1_max_steps_within_budget\": %s,\n", c1 ? "true" : "false");
        fprintf(f, "        \"C2_isolation_audit_exact\": %s,\n", c2 ? "true" : "false");
        fprintf(f, "        \"C3_p50_flat\": %s, \"p50_max_over_min\": %.4f, \"p50_loglog_slope\": %.5f, \"p50_limit_ratio\": 1.60, \"p50_limit_abs_slope\": 0.05,\n",
                c3 ? "true" : "false", r50, s50);
        fprintf(f, "        \"C4_tails_bounded\": %s, \"p95_max_over_min\": %.4f, \"p99_max_over_min\": %.4f, \"p95_limit_ratio\": 2.00, \"p99_limit_ratio\": 3.00,\n",
                c4 ? "true" : "false", r95, r99);
        fprintf(f, "        \"C5_reference_cost_grows_with_entities\": %s, \"reference_loglog_slope\": %.5f, \"reference_limit_min_slope\": 0.80,\n",
                c5 ? "true" : "false", sn);
        fprintf(f, "        \"C6_still_sleep_ratio_above_0p95\": %s,\n", c6 ? "true" : "false");
        fprintf(f, "        \"C7_rewind_and_integrity\": %s,\n", c7 ? "true" : "false");
        fprintf(f, "        \"C8_negative_controls_leave_zero\": %s\n      }\n    }%s\n", c8 ? "true" : "false", li + 1 < n_lat ? "," : "");
        if (!(c1 && c2 && c3 && c4 && c5 && c6 && c7 && c8)) all_ok = 0;
        if (!quiet) fprintf(stderr, "  criteria: C1=%d C2=%d C3=%d (p50 ratio %.3f, slope %.4f) C4=%d (p95 %.3f, p99 %.3f) C5=%d (slope %.3f) C6=%d C7=%d C8=%d\n",
                            c1, c2, c3, r50, s50, c4, r95, r99, c5, sn, c6, c7, c8);
        for (int k = 0; k < n_ns; k++) run_free(&runs[k]);
        free(runs);
    }
    double la[3] = { 0, 0, 0 };
    getloadavg(la, 3);
    fprintf(f, "  ],\n  \"load_average_1m_at_end\": %.2f,\n  \"all_criteria_pass\": %s\n}\n", la[0], all_ok ? "true" : "false");
    if (out_path) fclose(f);
    return all_ok ? 0 : 1;
}

#ifndef LL_BENCH_NO_MAIN
int main(int argc, char **argv) {
    LlBenchBackend be;
    memset(&be, 0, sizeof be);
    be.name = "cpu-c11";
    be.observe = cpu_observe;
    be.audit = cpu_audit;
    return ll_bench_main(argc, argv, &be);
}
#endif
