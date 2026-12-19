/* accuracy_study.c: how far the consolidated Layer 2 transmittance is from a per-entity reference.
 *
 * Consolidation is lossy by design: a cell that holds several entities stores the moments of their independent
 * cover, and a pixel inside it reads a prefiltered value. This tool measures that loss on larger pixel samples
 * than the certified experiment takes, and it changes nothing in that experiment.
 *
 * For each entity count it builds the reference scene, measures the intact glass, releases the fracture, runs the
 * 16 shatter frames of the experiment (2 ticks each), and measures the debris. A sample is a pixel whose query
 * reports matter. For each sample and channel it compares the 8-bit transmittance of the query with the 8-bit
 * transmittance of ll_naive_transmittance, which composes every entity that covers the pixel centre. That is a
 * point sample, so the per-pixel difference includes the spatial detail a prefiltered cell does not carry. The
 * cell-mean comparison removes that part: it averages both values over a 16 x 16 block and compares the means,
 * which is the quantity the independent-cover closure estimates.
 *
 *   build/accuracy_study [--lattice WxH] [--n a,b,c] [--samples M] [--out file.json]
 *
 * Strict ISO C11. Integer statistics; the JSON holds ratios of those integers (and one square root for the RMS).
 */
#include "../native/liquidlight_core.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t mix(uint64_t *s) {
    uint64_t z = (*s += UINT64_C(0x9E3779B97F4A7C15));
    z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);
    return z ^ (z >> 31);
}

static void run_frame(uint32_t ticks) {
    const uint32_t n = ll_frame_begin(ticks);
    for (uint32_t i = 0; i < n; i += 4096u) ll_observe_batch(i, 4096u);
    ll_frame_end();
}

typedef struct {
    uint32_t samples, sharp, tried;
    uint64_t abs_sum, pos_sum, neg_sum, sq_sum;
    uint32_t hist[256];          /* per-sample mean absolute error over the 3 channels, rounded down */
    uint32_t max_abs;
    uint64_t abs_sum_sharp, abs_sum_soft;
    uint32_t n_sharp, n_soft;
} Acc;

static void measure(uint32_t w, uint32_t h, uint32_t want, uint64_t seed, Acc *a) {
    memset(a, 0, sizeof *a);
    const uint64_t limit = (uint64_t)want * 4000u;
    while (a->samples < want && a->tried < limit) {
        const uint64_t r = mix(&seed);
        const uint32_t x = (uint32_t)(r % w), y = (uint32_t)((r >> 32) % h);
        uint32_t s[3], t[3];
        a->tried++;
        ll_query_pixel(x, y, s);
        if (!(s[2] & 32u)) continue;                         /* no matter at this pixel */
        ll_naive_transmittance(x, y, t);
        uint32_t dsum = 0;
        for (int c = 0; c < 3; c++) {
            const uint32_t ref = t[c] >> 8, got = (s[2] >> (8 + 8 * c)) & 255u;
            const uint32_t d = ref > got ? ref - got : got - ref;
            a->abs_sum += d; a->sq_sum += (uint64_t)d * d;
            if (got > ref) a->pos_sum += d; else a->neg_sum += d;
            if (d > a->max_abs) a->max_abs = d;
            dsum += d;
        }
        a->hist[dsum / 3u]++;
        if (s[0] & 0x40000000u) { a->abs_sum_sharp += dsum; a->n_sharp++; } else { a->abs_sum_soft += dsum; a->n_soft++; }
        a->samples++;
    }
}

/* Cell means: the quantity a SOFT cell stores is the mean transmittance over its 16 x 16 pixel block. For a
 * sampled block that holds matter, average the reference and the query over the block and compare the means. */
typedef struct { uint32_t cells; uint64_t abs_sum, pos_sum, neg_sum; uint32_t max_abs; uint64_t ref_sum, got_sum; } CellAcc;

static void measure_cells(uint32_t w, uint32_t h, uint32_t want, uint64_t seed, CellAcc *a) {
    memset(a, 0, sizeof *a);
    uint32_t tried = 0;
    while (a->cells < want && tried < want * 4000u) {
        const uint64_t r = mix(&seed);
        const uint32_t x = (uint32_t)(r % w), y = (uint32_t)((r >> 32) % h);
        uint32_t s[3], t[3];
        tried++;
        ll_query_pixel(x, y, s);
        if (!(s[2] & 32u)) continue;
        const uint32_t x0 = x & ~15u, y0 = y & ~15u;
        if (x0 + 16u > w || y0 + 16u > h) continue;
        uint64_t ref[3] = { 0, 0, 0 }, got[3] = { 0, 0, 0 };
        for (uint32_t py = 0; py < 16u; py++) for (uint32_t px = 0; px < 16u; px++) {
            ll_query_pixel(x0 + px, y0 + py, s);
            ll_naive_transmittance(x0 + px, y0 + py, t);
            for (int c = 0; c < 3; c++) { ref[c] += t[c] >> 8; got[c] += (s[2] >> (8 + 8 * c)) & 255u; }
        }
        for (int c = 0; c < 3; c++) {                        /* means in 1/256 of an 8-bit quantum */
            const uint64_t d = ref[c] > got[c] ? ref[c] - got[c] : got[c] - ref[c];
            a->abs_sum += d;
            if (got[c] > ref[c]) a->pos_sum += d; else a->neg_sum += d;
            if (d > a->max_abs) a->max_abs = (uint32_t)d;
            a->ref_sum += ref[c]; a->got_sum += got[c];
        }
        a->cells++;
    }
}

static void emit_cells(FILE *f, const char *name, const CellAcc *a) {
    const double n = a->cells ? (double)a->cells * 3.0 * 256.0 * 255.0 : 1.0;
    fprintf(f, "\"%s\": {\"cells\": %u, \"mean_abs_err_of_cell_mean\": %.5f, \"mean_signed_err_of_cell_mean\": %.5f, "
               "\"max_abs_err_of_cell_mean\": %.5f, \"reference_mean_transmittance\": %.5f, \"layer2_mean_transmittance\": %.5f}",
            name, a->cells, (double)a->abs_sum / n, ((double)a->pos_sum - (double)a->neg_sum) / n, (double)a->max_abs / (256.0 * 255.0),
            (double)a->ref_sum / n, (double)a->got_sum / n);
}

static uint32_t pct(const Acc *a, uint32_t num, uint32_t den) {
    uint64_t target = ((uint64_t)a->samples * num + den - 1u) / den, seen = 0;
    for (uint32_t v = 0; v < 256u; v++) { seen += a->hist[v]; if (seen >= target) return v; }
    return 255u;
}

static void emit(FILE *f, const char *name, const Acc *a) {
    const double n3 = a->samples ? (double)a->samples * 3.0 * 255.0 : 1.0;
    fprintf(f, "\"%s\": {\"samples\": %u, \"pixels_tried\": %u, \"mean_abs_err\": %.5f, \"mean_signed_err\": %.5f, "
               "\"rms_err\": %.5f, \"p50_abs_err\": %.5f, \"p95_abs_err\": %.5f, \"max_channel_abs_err\": %.5f, "
               "\"sharp_samples\": %u, \"sharp_mean_abs_err\": %.5f, \"soft_samples\": %u, \"soft_mean_abs_err\": %.5f}",
            name, a->samples, a->tried, (double)a->abs_sum / n3, ((double)a->pos_sum - (double)a->neg_sum) / n3,
            a->samples ? sqrt((double)a->sq_sum / ((double)a->samples * 3.0)) / 255.0 : 0.0,
            (double)pct(a, 50, 100) / 255.0, (double)pct(a, 95, 100) / 255.0, (double)a->max_abs / 255.0,
            a->n_sharp, a->n_sharp ? (double)a->abs_sum_sharp / ((double)a->n_sharp * 3.0 * 255.0) : 0.0,
            a->n_soft, a->n_soft ? (double)a->abs_sum_soft / ((double)a->n_soft * 3.0 * 255.0) : 0.0);
}

int main(int argc, char **argv) {
    uint32_t w = 1170, h = 2532, want = 4096, ns[8] = { 100, 1000, 10000, 100000, 1000000 }, nn = 5;
    const char *out = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--lattice") && i + 1 < argc) { if (sscanf(argv[++i], "%ux%u", &w, &h) != 2) return 2; }
        else if (!strcmp(argv[i], "--samples") && i + 1 < argc) want = (uint32_t)strtoul(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--out") && i + 1 < argc) out = argv[++i];
        else if (!strcmp(argv[i], "--n") && i + 1 < argc) {
            nn = 0;
            for (char *p = strtok(argv[++i], ","); p && nn < 8; p = strtok(NULL, ",")) ns[nn++] = (uint32_t)strtoul(p, NULL, 10);
        } else return 2;
    }
    FILE *f = out ? fopen(out, "w") : stdout;
    if (!f) return 2;
    fprintf(f, "{\"schema\": \"liquidlight.accuracy.v0\", \"provenance_tag\": \"measured\", \"lattice\": \"%ux%u\", "
               "\"samples_requested\": %u,\n \"quantity\": \"8-bit transmittance toward the observer, error as a fraction of full scale\",\n"
               " \"reference\": \"ll_naive_transmittance: every entity that covers the pixel centre, composed in turn\",\n"
               " \"sample_rule\": \"uniform random pixels of the lattice, kept when the Layer 2 query reports matter\",\n \"runs\": [\n", w, h, want);
    for (uint32_t k = 0; k < nn; k++) {
        LlConfig cfg;
        memset(&cfg, 0, sizeof cfg);
        cfg.width = w; cfg.height = h; cfg.cell_shift = 4; cfg.plate_bits = 10;
        cfg.max_entities = ns[k] + 64u; cfg.ring_bytes = 1u << 20;
        const uint64_t bytes = ll_arena_bytes(&cfg);
        void *arena = malloc((size_t)bytes);
        if (!arena || ll_init(arena, bytes, &cfg) != 0 || ll_scene_glass_build(ns[k], UINT64_C(0x51a7c0ffee)) < 0) { fprintf(stderr, "setup failed at N=%u\n", ns[k]); return 1; }
        run_frame(0); run_frame(0);
        Acc intact, debris;
        /* the per-entity reference costs O(N) per pixel: bound the largest runs */
        uint32_t m = want;
        if ((uint64_t)m * ns[k] > UINT64_C(2500000000)) m = (uint32_t)(UINT64_C(2500000000) / ns[k]);
        measure(w, h, m, 0xACC0u + ns[k], &intact);
        ll_scene_fracture();
        for (int fr = 0; fr < 16; fr++) run_frame(2);
        measure(w, h, m, 0xACC1u + ns[k], &debris);
        CellAcc cells;
        uint32_t mc = want / 16u ? want / 16u : 1u;         /* 256 reference pixels per sampled cell */
        if ((uint64_t)mc * 256u * ns[k] > UINT64_C(16000000000)) mc = (uint32_t)(UINT64_C(16000000000) / (256u * (uint64_t)ns[k]));
        measure_cells(w, h, mc, 0xACC2u + ns[k], &cells);
        ll_audit_reset();
        const uint32_t bad = ll_audit_rows(0, h);
        fprintf(f, "  {\"entities\": %u, \"shards\": %u, \"droplets\": %u, \"audit_state_mismatch\": %u, ", ll_entity_count(), ll_scene_info(1), ll_scene_info(2), bad);
        emit(f, "intact_glass", &intact); fprintf(f, ", "); emit(f, "after_16_shatter_frames", &debris);
        fprintf(f, ", "); emit_cells(f, "after_16_shatter_frames_cell_means", &cells);
        fprintf(f, "}%s\n", k + 1 < nn ? "," : "");
        fprintf(stderr, "N=%-8u cell means: %u cells mean_abs %.4f signed %+.4f\n", ns[k], cells.cells,
                cells.cells ? (double)cells.abs_sum / (cells.cells * 3.0 * 256.0 * 255.0) : 0.0,
                cells.cells ? ((double)cells.pos_sum - (double)cells.neg_sum) / (cells.cells * 3.0 * 256.0 * 255.0) : 0.0);
        fprintf(stderr, "N=%-8u intact: %u samples mean_abs %.4f signed %+.4f | debris: %u samples mean_abs %.4f signed %+.4f p95 %.4f\n", ns[k],
                intact.samples, intact.samples ? (double)intact.abs_sum / (intact.samples * 765.0) : 0.0,
                intact.samples ? ((double)intact.pos_sum - (double)intact.neg_sum) / (intact.samples * 765.0) : 0.0,
                debris.samples, debris.samples ? (double)debris.abs_sum / (debris.samples * 765.0) : 0.0,
                debris.samples ? ((double)debris.pos_sum - (double)debris.neg_sum) / (debris.samples * 765.0) : 0.0, (double)pct(&debris, 95, 100) / 255.0);
        free(arena);
    }
    fprintf(f, " ]}\n");
    if (out) fclose(f);
    return 0;
}
