/*
 * test_core.c: verification suite of the liquidlight reference core.
 *
 * Every check prints one line. A check named negative_control passes when the fault it injects is detected.
 * The program prints `TEST_CORE checks=N failed=M` and returns M != 0.
 * `--vectors` prints primitive digests for comparison with an independent oracle (OpenSSL) by the Makefile.
 */
#include "../native/liquidlight_core.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_checks = 0, g_failed = 0;

static void check(const char *name, int ok, const char *detail) {
    g_checks++;
    if (!ok) g_failed++;
    printf("%-52s %s %s\n", name, ok ? "PASS" : "FAIL", detail ? detail : "");
}

static uint64_t sm(uint64_t *s) {
    uint64_t x = (*s += UINT64_C(0x9E3779B97F4A7C15));
    x = (x ^ (x >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    x = (x ^ (x >> 27)) * UINT64_C(0x94D049BB133111EB);
    return x ^ (x >> 31);
}

static void hex(const uint8_t *b, int n, char *out) {
    static const char d[] = "0123456789abcdef";
    for (int i = 0; i < n; i++) { out[2 * i] = d[b[i] >> 4]; out[2 * i + 1] = d[b[i] & 15]; }
    out[2 * n] = 0;
}

/* ── primitives ─────────────────────────────────────────────────────────────────────────────────── */

static uint32_t crc_serial_order(void) {
    uint32_t r = 1u, k = 0;
    do { r <<= 1; if (r & 0x20000u) r ^= (0x20000u | LL_CRC17_POLY); k++; } while (r != 1u && k < 200000u);
    return k;
}

/* Builds a codeword with random data bits by fixing the CRC field through the public reference CRC. */
static void random_record(uint64_t *seed, uint32_t *l, int lanes) {
    for (int i = 0; i < lanes; i++) l[i] = LL_VACUUM_WORD | (uint32_t)(sm(seed) & LL_MANT_MASK);
    l[lanes - 1] &= ~(UINT32_C(0x1FFFF) << 6);
    if (lanes == 8) l[7] &= ~UINT32_C(0xF);
    l[lanes - 1] |= ll_crc17(l, (uint32_t)lanes) << 6;
}

static void test_parity(void) {
    char buf[160];
    uint64_t seed = 11;
    const uint32_t ord = crc_serial_order();
    snprintf(buf, sizeof buf, "order(x)=%u generator=0x%05X", ord, LL_CRC17_POLY);
    check("crc17: order of x exceeds the 184-bit codeword", ord >= 184u, buf);

    uint32_t vac4[4] = { LL_VACUUM_WORD, LL_VACUUM_WORD, LL_VACUUM_WORD, LL_VACUUM_WORD };
    uint32_t vac8[8];
    for (int i = 0; i < 8; i++) vac8[i] = LL_VACUUM_WORD;
    check("vacuum {1,1,1,1} is a 16 B codeword", ll_carrier16_check(vac4) == 1, "");
    check("vacuum {1 x 8} is a 32 B codeword", ll_cell32_check(vac8) == 1, "");

    int ok4 = 1, ok8 = 1;
    unsigned long long s1 = 0, d1 = 0, s2 = 0, d2 = 0, p1 = 0, pd1 = 0, p2 = 0, pd2 = 0;
    for (int rep = 0; rep < 64; rep++) {
        uint32_t a[4], b[8];
        random_record(&seed, a, 4);
        random_record(&seed, b, 8);
        if (!ll_carrier16_check(a)) ok4 = 0;
        if (!ll_cell32_check(b)) ok8 = 0;
        for (int i = 0; i < 128; i++) {
            a[i >> 5] ^= 1u << (i & 31);
            s1++; if (!ll_carrier16_check(a)) d1++;
            if (rep < 4) for (int j = i + 1; j < 128; j++) {
                a[j >> 5] ^= 1u << (j & 31);
                p1++; if (!ll_carrier16_check(a)) pd1++;
                a[j >> 5] ^= 1u << (j & 31);
            }
            a[i >> 5] ^= 1u << (i & 31);
        }
        for (int i = 0; i < 256; i++) {
            b[i >> 5] ^= 1u << (i & 31);
            s2++; if (!ll_cell32_check(b)) d2++;
            if (rep < 2) for (int j = i + 1; j < 256; j++) {
                b[j >> 5] ^= 1u << (j & 31);
                p2++; if (!ll_cell32_check(b)) pd2++;
                b[j >> 5] ^= 1u << (j & 31);
            }
            b[i >> 5] ^= 1u << (i & 31);
        }
    }
    check("crc17: table form equals bit-serial form (16 B)", ok4, "64 random records");
    check("crc17: table form equals bit-serial form (32 B)", ok8, "64 random records");
    snprintf(buf, sizeof buf, "%llu/%llu", d1, s1);
    check("16 B record: every single-bit flip detected", d1 == s1, buf);
    snprintf(buf, sizeof buf, "%llu/%llu", pd1, p1);
    check("16 B record: every double-bit flip detected", pd1 == p1, buf);
    snprintf(buf, sizeof buf, "%llu/%llu", d2, s2);
    check("32 B record: every single-bit flip detected", d2 == s2, buf);
    snprintf(buf, sizeof buf, "%llu/%llu", pd2, p2);
    check("32 B record: every double-bit flip detected", pd2 == p2, buf);
}

static void test_hilbert(void) {
    char buf[160];
    uint64_t seed = 7;
    int rt = 1, prefix = 1, unit = 1;
    for (uint32_t bits = 1; bits <= 12; bits++) {
        const uint32_t mask = (1u << bits) - 1u;
        for (int i = 0; i < 4000; i++) {
            const uint64_t r = sm(&seed);
            const uint32_t x = (uint32_t)r & mask, y = (uint32_t)(r >> 16) & mask, z = (uint32_t)(r >> 32) & mask;
            const uint64_t k = ll_hilbert3_encode(x, y, z, bits);
            uint32_t dx, dy, dz;
            ll_hilbert3_decode(k, bits, &dx, &dy, &dz);
            if (dx != x || dy != y || dz != z) rt = 0;
            if (bits > 1 && (k >> 3) != ll_hilbert3_encode(x >> 1, y >> 1, z >> 1, bits - 1)) prefix = 0;
        }
    }
    for (uint64_t k = 0; k + 1 < 4096; k++) {   /* consecutive keys are lattice neighbours */
        uint32_t a[3], b[3];
        ll_hilbert3_decode(k, 4, &a[0], &a[1], &a[2]);
        ll_hilbert3_decode(k + 1, 4, &b[0], &b[1], &b[2]);
        int d = abs((int)a[0] - (int)b[0]) + abs((int)a[1] - (int)b[1]) + abs((int)a[2] - (int)b[2]);
        if (d != 1) unit = 0;
    }
    check("hilbert3: encode/decode round trip, 1..12 bits", rt, "48,000 coordinates");
    check("hilbert3: parent key equals child key >> 3", prefix, "44,000 coordinates");
    snprintf(buf, sizeof buf, "4,095 steps of a 16^3 cube");
    check("hilbert3: unit Manhattan step along the curve", unit, buf);
}

static void test_hash_known_answers(void) {
    uint8_t out[32], key[16];
    char h[65];
    ll_sha256((const uint8_t *)"abc", 3, out);
    hex(out, 32, h);
    check("sha256(\"abc\") known answer",
          strcmp(h, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == 0, h);
    for (int i = 0; i < 16; i++) key[i] = (uint8_t)i;
    ll_siphash24_128(key, (const uint8_t *)"", 0, out);
    hex(out, 16, h);
    check("siphash-2-4-128(key 00..0f, empty) known answer",
          strcmp(h, "a3817f04ba25a8e66df67214c7550293") == 0, h);
}

static void print_vectors(void) {
    uint8_t msg[200], out[32], key[16];
    char h[65];
    for (int i = 0; i < 200; i++) msg[i] = (uint8_t)(i * 7 + 3);
    for (int i = 0; i < 16; i++) key[i] = (uint8_t)i;
    const int lens[] = { 0, 1, 7, 8, 15, 24, 55, 56, 64, 144, 192, 200 };
    for (unsigned k = 0; k < sizeof lens / sizeof lens[0]; k++) {
        ll_sha256(msg, (uint32_t)lens[k], out); hex(out, 32, h);
        printf("sha256 %d %s\n", lens[k], h);
        ll_siphash24_128(key, msg, (uint32_t)lens[k], out); hex(out, 16, h);
        printf("siphash128 %d %s\n", lens[k], h);
    }
    ll_merkle16_sha256(msg, 192, out); hex(out, 32, h);
    printf("merkle16 192 %s\n", h);
}

/* ── engine ─────────────────────────────────────────────────────────────────────────────────────── */

static void *g_arena = NULL;

static int engine_init(uint32_t w, uint32_t h, uint32_t max_ent, uint32_t ring_bytes) {
    LlConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.width = w; cfg.height = h; cfg.cell_shift = 4; cfg.plate_bits = 8;
    cfg.max_entities = max_ent; cfg.ring_bytes = ring_bytes;
    const uint64_t bytes = ll_arena_bytes(&cfg);
    free(g_arena);
    g_arena = malloc((size_t)bytes);
    if (!g_arena) return 0;
    memset(g_arena, 0xA5, (size_t)bytes);   /* the core must write every byte it reads */
    return ll_init(g_arena, bytes, &cfg) == 0;
}

static uint32_t run_frame(uint32_t ticks) {
    const uint32_t n = ll_frame_begin(ticks);
    for (uint32_t i = 0; i < n; i += 1024u) ll_observe_batch(i, 1024u);
    ll_frame_end();
    return n;
}

typedef struct { uint8_t *obs, *cells, *plate, *acc, *pacc, *ent; LiquidLightFrameHeader hdr; LiquidLightSeal224 seal; } Snap;

static size_t g_px, g_ncells, g_ntex;

static void snap_take(Snap *s) {
    s->obs = malloc(g_px * 16); s->cells = malloc(g_ncells * 32); s->plate = malloc(g_ntex * 16);
    s->acc = malloc((size_t)ll_debug_bytes(0)); s->pacc = malloc((size_t)ll_debug_bytes(1));
    s->ent = malloc((size_t)ll_debug_bytes(2) + 1);
    memcpy(s->obs, ll_observer_words(), g_px * 16);
    memcpy(s->cells, ll_cell_words(), g_ncells * 32);
    memcpy(s->plate, ll_plate_words(), g_ntex * 16);
    memcpy(s->acc, ll_debug_ptr(0), (size_t)ll_debug_bytes(0));
    memcpy(s->pacc, ll_debug_ptr(1), (size_t)ll_debug_bytes(1));
    memcpy(s->ent, ll_debug_ptr(2), (size_t)ll_debug_bytes(2));
    s->hdr = *ll_frame_header();
    s->seal = *ll_seal_envelope();
}

static int snap_equal(const Snap *s, char *why, size_t n) {
    if (memcmp(s->obs, ll_observer_words(), g_px * 16)) { snprintf(why, n, "observers differ"); return 0; }
    if (memcmp(s->cells, ll_cell_words(), g_ncells * 32)) { snprintf(why, n, "cells differ"); return 0; }
    if (memcmp(s->plate, ll_plate_words(), g_ntex * 16)) { snprintf(why, n, "plate differs"); return 0; }
    if (memcmp(s->acc, ll_debug_ptr(0), (size_t)ll_debug_bytes(0))) { snprintf(why, n, "cell accumulators differ"); return 0; }
    if (memcmp(s->pacc, ll_debug_ptr(1), (size_t)ll_debug_bytes(1))) { snprintf(why, n, "plate accumulators differ"); return 0; }
    if (memcmp(s->ent, ll_debug_ptr(2), (size_t)ll_debug_bytes(2))) { snprintf(why, n, "entities differ"); return 0; }
    if (memcmp(&s->hdr, ll_frame_header(), sizeof s->hdr)) { snprintf(why, n, "frame header differs"); return 0; }
    if (memcmp(&s->seal, ll_seal_envelope(), sizeof s->seal)) { snprintf(why, n, "seal envelope differs"); return 0; }
    snprintf(why, n, "memcmp == 0 on observers, cells, plate, accumulators, entities, header, envelope");
    return 1;
}

static void snap_free(Snap *s) { free(s->obs); free(s->cells); free(s->plate); free(s->acc); free(s->pacc); free(s->ent); }

static uint32_t restore_abs_err(const Snap *s) {   /* largest radiance difference in 10-bit quanta */
    const uint32_t *a = (const uint32_t *)(const void *)s->obs, *b = ll_observer_words();
    uint32_t worst = 0;
    for (size_t i = 0; i < g_px; i++) {
        const uint64_t pa = (uint64_t)(a[i * 4] & LL_MANT_MASK) | ((uint64_t)(a[i * 4 + 1] & LL_MANT_MASK) << 23);
        const uint64_t pb = (uint64_t)(b[i * 4] & LL_MANT_MASK) | ((uint64_t)(b[i * 4 + 1] & LL_MANT_MASK) << 23);
        for (int c = 0; c < 3; c++) {
            const int32_t x = (int32_t)((pa >> (10 * c)) & 1023), y = (int32_t)((pb >> (10 * c)) & 1023);
            const uint32_t d = (uint32_t)(x > y ? x - y : y - x);
            if (d > worst) worst = d;
        }
    }
    return worst;
}

static void test_engine(uint32_t n_entities, uint32_t ring_bytes, const char *tag) {
    char buf[256], name[128];
    const uint32_t W = 320, H = 416;
    if (!engine_init(W, H, n_entities + 64, ring_bytes)) { check("engine init", 0, tag); return; }
    g_px = (size_t)W * H; g_ncells = ll_lattice_info(4); g_ntex = ll_lattice_info(5);
    const LlStats *st = ll_stats();

    check("init: untouched lattice is all vacuum and seals", ll_parity_scan() == 0 && ll_seal_audit() == 1, tag);
    Snap vacuum;
    snap_take(&vacuum);

    snprintf(name, sizeof name, "scene: %u bonded fragments", n_entities);
    check(name, ll_scene_glass_build(n_entities, 0x51A7) == (int32_t)n_entities, tag);

    uint32_t n = run_frame(0);
    uint32_t bad = ll_audit_rows(0, H);
    snprintf(buf, sizeof buf, "active=%u of %zu state_mismatch=%u max_steps=%llu", n, g_px, bad, (unsigned long long)st->max_steps);
    check("cold frame: every observer queried, audit exact", n == g_px && bad == 0 && st->max_steps <= LL_STEP_BUDGET, buf);
    check("cold frame: layer 2 equals projection of layer 1", ll_verify_layer2() == 0, tag);

    n = run_frame(0);
    const uint32_t n2 = run_frame(0);
    snprintf(buf, sizeof buf, "active=%u then %u; sleeping=%llu of %zu", n, n2, (unsigned long long)st->n3a[0], g_px);
    check("still scene: zero active observers, all asleep", n == 0 && n2 == 0 && st->n3a[0] == g_px, buf);
    check("anchor at the intact glass", ll_anchor() == 0, tag);
    Snap intact;
    snap_take(&intact);

    /* calm ripple: one exact period of 8 ticks */
    ll_scene_ripple(1);
    uint32_t worst_bad = 0, track_seen = 0;
    ll_audit_reset();
    for (int f = 0; f < 8; f++) {
        run_frame(1);
        bad = ll_audit_rows(0, H);
        if (bad > worst_bad) worst_bad = bad;
        if (ll_verify_layer2() != 0) worst_bad += 1000000u;
    }
    track_seen = ll_audit_info(0);
    ll_scene_ripple(0);
    run_frame(0); run_frame(0); run_frame(0);
    bad = ll_audit_rows(0, H);
    snprintf(buf, sizeof buf, "state_mismatch=%u tracked=%u max_residual=%u violations=%u", worst_bad + bad, track_seen,
             ll_audit_info(1), ll_audit_info(2));
    check("ripple period: audit exact on every frame", worst_bad == 0 && bad == 0 && ll_audit_info(2) == 0, buf);
    snprintf(buf, sizeof buf, "ripple_phase=%u sleeping=%llu", ll_scene_info(5), (unsigned long long)st->n3a[0]);
    check("ripple period closes: phase 0 and all asleep", ll_scene_info(5) == 0 && st->n3a[0] == g_px, buf);
    {
        /* the world returned to the intact state through forward motion alone */
        int same = memcmp(intact.acc, ll_debug_ptr(0), (size_t)ll_debug_bytes(0)) == 0
                && memcmp(intact.pacc, ll_debug_ptr(1), (size_t)ll_debug_bytes(1)) == 0;
        check("ripple period: accumulators return bit for bit", same, tag);
    }
    check("anchor after the ripple", ll_anchor() == 0, tag);
    Snap anchor;
    snap_take(&anchor);

    /* fracture ramp */
    check("fracture releases every bond", ll_scene_fracture() == (int32_t)n_entities, tag);
    uint64_t chain[12];
    Snap mid;
    uint64_t steps = 0, queries = 0, woken = 0, changed = 0;
    worst_bad = 0;
    for (int f = 0; f < 12; f++) {
        run_frame(2);
        bad = ll_audit_rows(0, H);
        if (bad > worst_bad) worst_bad = bad;
        if (ll_verify_layer2() != 0) worst_bad += 1000000u;
        chain[f] = ll_frame_header()->chain;
        steps += st->query_steps; queries += st->query_count; woken += st->woken; changed += st->changed_queries;
        if (f == 8) snap_take(&mid);
    }
    snprintf(buf, sizeof buf, "state_mismatch=%u woken=%llu queries=%llu changed=%llu steps=%llu max_steps=%llu", worst_bad,
             (unsigned long long)woken, (unsigned long long)queries, (unsigned long long)changed, (unsigned long long)steps,
             (unsigned long long)st->max_steps);
    check("fracture ramp: audit exact, steps within K=12", worst_bad == 0 && st->max_steps <= LL_STEP_BUDGET, buf);
    check("fracture ramp: parity scan and seal audit", ll_parity_scan() == 0 && ll_seal_audit() == 1, tag);
    {   /* layer 1 from scratch equals the incrementally maintained accumulators */
        size_t na = (size_t)ll_debug_bytes(0), np = (size_t)ll_debug_bytes(1);
        uint8_t *a = malloc(na), *p = malloc(np);
        memcpy(a, ll_debug_ptr(0), na); memcpy(p, ll_debug_ptr(1), np);
        ll_rebuild_accumulators();
        int same = memcmp(a, ll_debug_ptr(0), na) == 0 && memcmp(p, ll_debug_ptr(1), np) == 0;
        check("accumulators: incremental equals rebuild from entities", same, tag);
        free(a); free(p);
    }
    snprintf(buf, sizeof buf, "ring_frames=%llu folded=%u xor_blocks=%llu", (unsigned long long)st->ring_frames,
             ll_lattice_info(8), (unsigned long long)st->xor_blocks_in_use);
    check("history: step-exact ring plus folded XOR blocks", st->ring_frames + ll_lattice_info(8) == 12, buf);

    /* step-exact undo back to frame 8 when the ring holds those frames */
    if (st->ring_frames >= 3) {
        int ok = ll_undo_frame() == 1 && ll_undo_frame() == 1 && ll_undo_frame() == 1;
        char why[160];
        ok = ok && snap_equal(&mid, why, sizeof why);
        check("step undo: three frames back, bit for bit", ok, why);
        check("step undo: seal audit holds", ll_seal_audit() == 1, tag);
        for (int f = 9; f < 12; f++) run_frame(2);   /* redo by replay */
        snprintf(buf, sizeof buf, "chain=%016llx", (unsigned long long)ll_frame_header()->chain);
        check("replay after undo: identical digest chain", ll_frame_header()->chain == chain[11], buf);
    }
    snap_free(&mid);

    /* full unwind to the intact glass */
    const int32_t unwound = ll_unfold_to_anchor();
    char why[160];
    int same = snap_equal(&anchor, why, sizeof why);
    snprintf(buf, sizeof buf, "frames=%d; %s", unwound, why);
    check("unfold to anchor: intact glass restored", unwound == 12 && same, buf);
    snprintf(buf, sizeof buf, "restore_abs_err=%u", restore_abs_err(&anchor));
    check("unfold to anchor: restore_abs_err == 0", restore_abs_err(&anchor) == 0, buf);
    snprintf(buf, sizeof buf, "leaked_slots=%llu fragments=%llu", (unsigned long long)st->xor_blocks_in_use,
             (unsigned long long)st->freelist_fragments);
    check("unfold to anchor: 0 leaked slots, 1 fragment", st->xor_blocks_in_use == 0 && st->freelist_fragments == 1, buf);
    check("unfold to anchor: parity scan, seal audit, layer 2", ll_parity_scan() == 0 && ll_seal_audit() == 1 && ll_verify_layer2() == 0, tag);
    check("unfold to anchor: full audit exact", ll_audit_rows(0, H) == 0, tag);

    /* replay the shatter: the digest chain repeats */
    ll_scene_fracture();
    int chain_ok = 1;
    for (int f = 0; f < 12; f++) { run_frame(2); if (ll_frame_header()->chain != chain[f]) chain_ok = 0; }
    check("replay from anchor: digest chain repeats frame by frame", chain_ok, tag);

    /* negative controls */
    ll_negative_control(LL_NC_SUPPRESS_WAKE);
    run_frame(2);
    bad = ll_audit_rows(0, H);
    snprintf(buf, sizeof buf, "state_mismatch=%u (expected > 0)", bad);
    check("negative_control: suppressed wake is flagged by the audit", bad > 0, buf);

    ll_negative_control(LL_NC_SKIP_FOLD);
    run_frame(2);
    bad = ll_verify_layer2();
    snprintf(buf, sizeof buf, "layer2 mismatches=%u (expected > 0)", bad);
    check("negative_control: skipped fold is flagged by layer-2 check", bad > 0, buf);

    ll_negative_control(LL_NC_LEAK_BLOCK);
    ll_unfold_to_anchor();
    snprintf(buf, sizeof buf, "leaked_slots=%llu (expected 1 or more, 0 only when no block was allocated)",
             (unsigned long long)st->xor_blocks_in_use);
    check("negative_control: a kept XOR block is counted as leaked", st->xor_blocks_in_use >= 1 || ll_lattice_info(8) == 0, buf);

    /* single-bit alterations: per-record parity and keyed seal, reported separately */
    {
        uint32_t *o = ll_observer_words();
        const size_t addr = (g_px / 2) + 37;
        unsigned par = 0, seal = 0, read = 0;
        for (int bit = 0; bit < 128; bit++) {
            o[addr * 4 + (bit >> 5)] ^= 1u << (bit & 31);
            uint32_t rgb, n3a;
            if (!ll_carrier16_check(o + addr * 4)) par++;
            if (!ll_observer_read((uint32_t)addr, &rgb, &n3a) && rgb == 0) read++;
            if (!ll_seal_audit()) seal++;
            o[addr * 4 + (bit >> 5)] ^= 1u << (bit & 31);
        }
        snprintf(buf, sizeof buf, "parity=%u/128 fail_closed_read=%u/128 seal=%u/128", par, read, seal);
        check("observer: 128/128 single-bit alterations detected", par == 128 && read == 128 && seal == 128, buf);
        uint32_t *c = ll_cell_words();
        size_t ci = 0;
        for (size_t i = 0; i < g_ncells; i++) if (((c[i * 8 + 7] >> 4) & 3u) != 0u) { ci = i; break; }
        par = 0; seal = 0;
        for (int bit = 0; bit < 256; bit++) {
            c[ci * 8 + (bit >> 5)] ^= 1u << (bit & 31);
            if (!ll_cell32_check(c + ci * 8)) par++;
            if (!ll_seal_audit()) seal++;
            c[ci * 8 + (bit >> 5)] ^= 1u << (bit & 31);
        }
        snprintf(buf, sizeof buf, "parity=%u/256 seal=%u/256", par, seal);
        check("cell: 256/256 single-bit alterations detected", par == 256 && seal == 256, buf);
        uint32_t *e = ll_seal_words();
        unsigned env = 0;
        for (int bit = 0; bit < 224 * 8; bit++) {
            e[bit >> 5] ^= 1u << (bit & 31);
            if (!ll_seal_verify_envelope()) env++;
            e[bit >> 5] ^= 1u << (bit & 31);
        }
        snprintf(buf, sizeof buf, "%u/1792", env);
        check("envelope: 1792/1792 single-bit alterations detected", env == 1792, buf);
        check("after the alteration sweep: seal audit holds again", ll_seal_audit() == 1 && ll_parity_scan() == 0, tag);

        /* a relocated valid record keeps its parity; only the position-bound seal refuses it */
        uint32_t t[4];
        size_t a2 = addr + 5;
        while (memcmp(o + addr * 4, o + a2 * 4, 16) == 0 && a2 + 1 < g_px) a2++;
        memcpy(t, o + addr * 4, 16); memcpy(o + addr * 4, o + a2 * 4, 16); memcpy(o + a2 * 4, t, 16);
        snprintf(buf, sizeof buf, "parity_scan=%u seal_audit=%d", ll_parity_scan(), ll_seal_audit());
        check("negative_control: two swapped observers pass parity, seal refuses", ll_parity_scan() == 0 && ll_seal_audit() == 0, buf);
        memcpy(t, o + addr * 4, 16); memcpy(o + addr * 4, o + a2 * 4, 16); memcpy(o + a2 * 4, t, 16);
    }
    snap_free(&intact); snap_free(&anchor); snap_free(&vacuum);
}

static void test_vacuum_unfold(void) {
    char why[200];
    const uint32_t W = 320, H = 416;
    if (!engine_init(W, H, 600, 1u << 16)) { check("vacuum unfold init", 0, ""); return; }
    g_px = (size_t)W * H; g_ncells = ll_lattice_info(4); g_ntex = ll_lattice_info(5);
    Snap vacuum;
    snap_take(&vacuum);
    ll_scene_glass_build(500, 99);
    run_frame(0); run_frame(0);
    ll_scene_fracture();
    for (int f = 0; f < 5; f++) run_frame(2);
    const int32_t n = ll_unfold_to_anchor();
    int same = snap_equal(&vacuum, why, sizeof why);
    const uint32_t *o = ll_observer_words();
    size_t nonvac = 0;
    for (size_t i = 0; i < g_px * 4; i++) if (o[i] != LL_VACUUM_WORD) nonvac++;
    char buf[320];
    snprintf(buf, sizeof buf, "frames=%d non-vacuum words=%zu; %s", n, nonvac, why);
    check("vacuum involution: unfold to {1,1,1,1} everywhere", n == 7 && same && nonvac == 0, buf);
    check("vacuum involution: seal audit of the vacuum lattice", ll_seal_audit() == 1 && ll_entity_count() == 0, "");
    snap_free(&vacuum);
}

static void test_order_independence(void) {
    const uint32_t W = 256, H = 256, N = 160;
    int32_t pos[160][3]; uint32_t rad[160], tilt[160], az[160], kind[160];
    uint64_t seed = 4242;
    for (uint32_t i = 0; i < N; i++) {
        pos[i][0] = (int32_t)(sm(&seed) % (W << 8));
        pos[i][1] = (int32_t)(sm(&seed) % (60u << 8));
        pos[i][2] = (int32_t)(sm(&seed) % (80u << 8)) - (40 << 8);
        rad[i] = 4u + (uint32_t)(sm(&seed) % 300u);
        tilt[i] = (uint32_t)(sm(&seed) % LL_PHASE_M); az[i] = (uint32_t)(sm(&seed) % LL_PHASE_M);
        kind[i] = (uint32_t)(sm(&seed) & 1u);
    }
    uint8_t *cells = NULL, *plate = NULL, *obs = NULL;
    size_t nc = 0, nt = 0, np = (size_t)W * H;
    int same = 1;
    for (int pass = 0; pass < 2; pass++) {
        engine_init(W, H, N, 1u << 16);
        nc = ll_lattice_info(4); nt = ll_lattice_info(5);
        for (uint32_t k = 0; k < N; k++) {
            const uint32_t i = pass == 0 ? k : N - 1 - k;
            ll_entity_add(kind[i], kind[i], pos[i][0], pos[i][1], pos[i][2], rad[i], tilt[i], az[i]);
        }
        run_frame(0);
        if (pass == 0) {
            cells = malloc(nc * 32); plate = malloc(nt * 16); obs = malloc(np * 16);
            memcpy(cells, ll_cell_words(), nc * 32); memcpy(plate, ll_plate_words(), nt * 16);
            memcpy(obs, ll_observer_words(), np * 16);
        } else {
            same = memcmp(cells, ll_cell_words(), nc * 32) == 0 && memcmp(plate, ll_plate_words(), nt * 16) == 0
                && memcmp(obs, ll_observer_words(), np * 16) == 0;
        }
    }
    check("deposit order independence: reversed insertion, same bits", same, "160 entities, cells + plate + observers");
    free(cells); free(plate); free(obs);
}

static void test_fuzz(void) {
    char buf[200];
    const uint32_t W = 208, H = 176;
    engine_init(W, H, 512, 1u << 20);
    g_px = (size_t)W * H; g_ncells = ll_lattice_info(4); g_ntex = ll_lattice_info(5);
    uint64_t seed = 31337;
    uint32_t bad_audit = 0, bad_l2 = 0, frames = 0, max_steps = 0;
    run_frame(0);
    for (int round = 0; round < 60; round++) {
        const uint32_t op = (uint32_t)(sm(&seed) % 4u);
        if (op == 0 && ll_entity_count() < 500) {
            for (int k = 0; k < 6; k++) {
                const uint32_t kind = (uint32_t)(sm(&seed) % 3u);
                ll_entity_add(kind, kind, (int32_t)(sm(&seed) % (W << 8)), (int32_t)(sm(&seed) % (120u << 8)),
                              (int32_t)(sm(&seed) % (160u << 8)) - (80 << 8), 2u + (uint32_t)(sm(&seed) % 500u),
                              (uint32_t)(sm(&seed) % LL_PHASE_M), (uint32_t)(sm(&seed) % LL_PHASE_M));
            }
        } else if (op == 1 && ll_entity_count() > 0) {
            for (int k = 0; k < 5; k++)
                ll_entity_launch((uint32_t)(sm(&seed) % ll_entity_count()), (int32_t)(sm(&seed) % 2048) - 1024,
                                 (int32_t)(sm(&seed) % 3072) - 512, (int32_t)(sm(&seed) % 2048) - 1024,
                                 (uint32_t)(sm(&seed) % (LL_PHASE_M / 32u)));
        } else if (op == 2) {
            ll_deposit_cell((uint32_t)(sm(&seed) % ll_lattice_info(0)), (uint32_t)(sm(&seed) % ll_lattice_info(1)),
                            (uint32_t)(sm(&seed) % 8u), 2u, 1u + (uint32_t)(sm(&seed) % 65536u),
                            (int32_t)(sm(&seed) % 200) - 100, (int32_t)(sm(&seed) % 200) - 100, 1);
        }
        run_frame((uint32_t)(sm(&seed) % 3u));
        frames++;
        bad_audit += ll_audit_rows(0, H);
        bad_l2 += ll_verify_layer2();
        if (ll_stats()->max_steps > max_steps) max_steps = (uint32_t)ll_stats()->max_steps;
    }
    snprintf(buf, sizeof buf, "frames=%u entities=%u state_mismatch=%u layer2_mismatch=%u max_steps=%u", frames,
             ll_entity_count(), bad_audit, bad_l2, max_steps);
    check("random-move fuzz: audit and layer-2 checks stay exact", bad_audit == 0 && bad_l2 == 0 && max_steps <= LL_STEP_BUDGET, buf);
    check("random-move fuzz: parity scan and seal audit", ll_parity_scan() == 0 && ll_seal_audit() == 1, "");
}

static void test_visible_rect(void) {
    char buf[200];
    const uint32_t W = 320, H = 416;
    engine_init(W, H, 400, 1u << 20);
    g_px = (size_t)W * H;
    ll_scene_glass_build(300, 5);
    ll_set_visible_rect(0, 0, W, 200);
    uint32_t n = run_frame(0);
    const uint32_t held_rows = H - 208;   /* cells are 16 px; rows 0..207 intersect the rectangle */
    snprintf(buf, sizeof buf, "active=%u expected=%u", n, W * 208u);
    check("visible rectangle: only covered cells are observed", n == W * 208u, buf);
    ll_audit_reset();
    uint32_t bad = ll_audit_rows(0, H);
    snprintf(buf, sizeof buf, "state_mismatch=%u held_observers=%u", bad, ll_audit_info(3));
    check("visible rectangle: audit exact, held rows skipped", bad == 0 && ll_audit_info(3) == W * held_rows, buf);
    ll_set_visible_rect(0, 0, W, H);
    n = run_frame(0);
    bad = ll_audit_rows(0, H);
    snprintf(buf, sizeof buf, "active=%u state_mismatch=%u", n, bad);
    check("visible rectangle: revealed observers wake once, exact", n == W * held_rows && bad == 0, buf);
}

static int engine_init_fb(uint32_t w, uint32_t h, uint32_t max_ent, uint32_t ring_bytes) {
    LlConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.width = w; cfg.height = h; cfg.cell_shift = 4; cfg.plate_bits = 8;
    cfg.max_entities = max_ent; cfg.ring_bytes = ring_bytes; cfg.flags = LL_CFG_FRAMEBUFFER;
    const uint64_t bytes = ll_arena_bytes(&cfg);
    free(g_arena);
    g_arena = malloc((size_t)bytes);
    if (!g_arena) return 0;
    memset(g_arena, 0xA5, (size_t)bytes);
    return ll_init(g_arena, bytes, &cfg) == 0;
}

static uint32_t count_vacuum(void) {
    const uint32_t *o = ll_observer_words();
    uint32_t n = 0;
    for (size_t i = 0; i < g_px; i++)
        if (o[4 * i] == LL_VACUUM_WORD && o[4 * i + 1] == LL_VACUUM_WORD && o[4 * i + 2] == LL_VACUUM_WORD && o[4 * i + 3] == LL_VACUUM_WORD) n++;
    return n;
}

/* An observed observer never equals the vacuum record, whatever it observed and at whatever epoch. */
static void test_observed_is_not_vacuum(void) {
    char buf[200];
    const uint32_t W = 96, H = 64;
    engine_init(W, H, 16, 1u << 20);
    g_px = (size_t)W * H;
    uint32_t *zero = calloc(g_px * 3, 4);
    uint32_t worst = 0, audit_bad = 0, frames = 0, woken = 0;
    for (int round = 0; round < 24; round++) {       /* 48 frame epochs: every residue of the epoch tag */
        ll_invalidate_all();
        const uint32_t n = ll_frame_begin(0);
        ll_commit_batch(0, n, zero);                 /* radiance 0, no dependency, no sector, no sensitivity */
        ll_frame_end();
        woken += n; frames++;
        if (count_vacuum() > worst) worst = count_vacuum();
        const uint32_t m = ll_frame_begin(0);        /* nothing woke them: every observer goes to sleep */
        ll_frame_end();
        (void)m; frames++;
        if (count_vacuum() > worst) worst = count_vacuum();
        audit_bad += ll_audit_rows_external(0, H, zero);
    }
    snprintf(buf, sizeof buf, "frames=%u commits=%u observers_equal_to_vacuum=%u state_mismatch=%u", frames, woken, worst, audit_bad);
    check("an observed all-zero observer never equals the vacuum record", worst == 0 && audit_bad == 0 && woken == 24u * W * H, buf);
    check("all-zero observers: parity scan and seal audit", ll_parity_scan() == 0 && ll_seal_audit() == 1, "");
    free(zero);
}

/* The present buffer is a function of the observer lattice: rewind and rebuild keep it exact. */
static void test_present_buffer(void) {
    char buf[240];
    const uint32_t W = 320, H = 416;
    g_px = (size_t)W * H;
    uint8_t *intact = malloc(g_px * 4), *step = malloc(g_px * 4), *prev = malloc(g_px * 4);

    /* step-exact ring (4 MiB): one frame back, then the rest */
    engine_init_fb(W, H, 700, 1u << 22);
    ll_scene_glass_build(600, 11);
    run_frame(0); run_frame(0);
    check("present buffer: anchor at rest", ll_anchor() == 0, "");
    uint8_t *fb = ll_framebuffer();
    memcpy(intact, fb, g_px * 4);
    ll_scene_fracture();
    for (int f = 0; f < 6; f++) run_frame(2);
    memcpy(prev, fb, g_px * 4);
    run_frame(2);
    memcpy(step, fb, g_px * 4);
    const int32_t rc = ll_undo_frame();
    uint32_t outside = 0, differ = 0;
    const uint32_t x0 = ll_present_rect(0), y0 = ll_present_rect(1), x1 = ll_present_rect(2), y1 = ll_present_rect(3);
    for (uint32_t y = 0; y < H; y++) for (uint32_t x = 0; x < W; x++) {
        if (memcmp(step + 4 * ((size_t)y * W + x), fb + 4 * ((size_t)y * W + x), 4) != 0) {
            differ++;
            if (x < x0 || x >= x1 || y < y0 || y >= y1) outside++;
        }
    }
    snprintf(buf, sizeof buf, "undo=%d pixels_changed=%u outside_rect=%u rect=%u,%u-%u,%u", rc, differ, outside, x0, y0, x1, y1);
    check("undo keeps the present buffer in step and reports its rectangle", rc == 1 && memcmp(prev, fb, g_px * 4) == 0 && differ > 0 && outside == 0, buf);
    for (int f = 0; f < 10; f++) run_frame(2);
    int32_t n = ll_unfold_to_anchor();
    snprintf(buf, sizeof buf, "frames_unwound=%d", n);
    check("unfold through the ring returns the present buffer byte for byte", n == 16 && memcmp(intact, fb, g_px * 4) == 0, buf);

    /* rebuild from the lattice: 500 altered display pixels are replaced, nothing else changes */
    for (int k = 0; k < 500; k++) fb[4 * ((size_t)k * 263u % g_px) + 1] ^= 0x20u;
    const uint32_t fixed = ll_framebuffer_rebuild();
    snprintf(buf, sizeof buf, "pixels_rewritten=%u", fixed);
    check("rebuild derives the present buffer from the observers", fixed == 500 && memcmp(intact, fb, g_px * 4) == 0, buf);
    check("rebuild of an exact buffer rewrites 0 pixels", ll_framebuffer_rebuild() == 0, "");

    /* XOR blocks (128 KiB ring): every frame folds; the unfold applies the per-slot blocks */
    engine_init_fb(W, H, 700, 1u << 17);
    ll_scene_glass_build(600, 11);
    run_frame(0); run_frame(0);
    const int32_t arc = ll_anchor();
    fb = ll_framebuffer();
    const int same_build = memcmp(intact, fb, g_px * 4) == 0;
    ll_scene_fracture();
    for (int f = 0; f < 40; f++) run_frame(2);
    const uint32_t folded = ll_lattice_info(8);
    const int moved = memcmp(intact, fb, g_px * 4) != 0;
    n = ll_unfold_to_anchor();
    snprintf(buf, sizeof buf, "anchor=%d frames_unwound=%d folded_into_xor_blocks=%u image_moved=%d", arc, n, folded, moved);
    check("unfold through XOR blocks returns the present buffer byte for byte", arc == 0 && same_build && n == 40 && folded > 0 && moved && memcmp(intact, fb, g_px * 4) == 0, buf);
    free(intact); free(step); free(prev);
}

/* A rectangle of observers can be held for one exact re-observation; unchanged values present nothing. */
static void test_invalidate_rect(void) {
    char buf[200];
    const uint32_t W = 320, H = 416;
    engine_init_fb(W, H, 400, 1u << 20);
    g_px = (size_t)W * H;
    ll_scene_glass_build(300, 5);
    run_frame(0); run_frame(0);
    uint8_t *before = malloc(g_px * 16);
    memcpy(before, ll_observer_words(), g_px * 16);
    ll_invalidate_rect(40, 50, 100, 90);             /* columns 2..6 and 3..5: 5 x 3 cells of 16 px */
    const uint32_t n = run_frame(0);
    const uint32_t empty = ll_present_rect(0) >= ll_present_rect(2);
    ll_audit_reset();
    const uint32_t bad = ll_audit_rows(0, H);
    run_frame(0);                                    /* the re-observed observers return to sleep */
    uint32_t radiance_changed = 0;
    const uint32_t *a = (const uint32_t *)(const void *)before, *b = ll_observer_words();
    for (size_t i = 0; i < g_px; i++)
        if (((a[4 * i] ^ b[4 * i]) & LL_MANT_MASK) | ((a[4 * i + 1] ^ b[4 * i + 1]) & 0x7Fu)) radiance_changed++;
    snprintf(buf, sizeof buf, "active=%u expected=%u state_mismatch=%u radiance_changed=%u present_rect_empty=%u", n, 5u * 3u * 256u, bad, radiance_changed, empty);
    check("invalidate rect: exactly the covered columns re-observe, and nothing is presented", n == 5u * 3u * 256u && bad == 0 && radiance_changed == 0 && empty == 1, buf);
    ll_invalidate_rect(1000, 1000, 2000, 2000);
    check("invalidate rect: a rectangle outside the lattice holds nothing", run_frame(0) == 0, "");
    free(before);
}

/* A rewind that returns observers to never-observed holds their columns again. */
static void test_rewind_reholds_vacuum(void) {
    char buf[200];
    const uint32_t W = 320, H = 416;
    engine_init(W, H, 400, 1u << 22);
    g_px = (size_t)W * H;
    ll_scene_glass_build(300, 5);
    ll_set_visible_rect(0, 0, W, 208);
    run_frame(0); run_frame(0);
    const int32_t arc = ll_anchor();                 /* rows 208.. are still never-observed */
    const uint32_t vac0 = count_vacuum();
    ll_set_visible_rect(0, 0, W, H);
    const uint32_t revealed = run_frame(0);
    run_frame(0);
    const uint32_t vac1 = count_vacuum();
    const int32_t n = ll_unfold_to_anchor();
    const uint32_t vac2 = count_vacuum();
    const uint32_t again = run_frame(0);
    ll_audit_reset();
    const uint32_t bad = ll_audit_rows(0, H);
    snprintf(buf, sizeof buf, "anchor=%d vacuum %u -> %u -> %u, revealed=%u, unwound=%d, observed_again=%u, state_mismatch=%u held=%u",
             arc, vac0, vac1, vac2, revealed, n, again, bad, ll_audit_info(3));
    check("rewind to never-observed holds the columns again and re-observes them", arc == 0 && vac0 == W * 208u && vac1 == 0 && vac2 == vac0
          && revealed == W * 208u && again == W * 208u && bad == 0 && ll_audit_info(3) == 0, buf);
}

/* An unfold also returns boundary events that no frame has absorbed: zero frames since the anchor. */
static void test_unfold_pending_events(void) {
    char buf[200], why[160];
    const uint32_t W = 320, H = 416;
    engine_init(W, H, 400, 1u << 22);
    g_px = (size_t)W * H; g_ncells = ll_lattice_info(4); g_ntex = ll_lattice_info(5);
    ll_scene_glass_build(300, 5);
    run_frame(0); run_frame(0);
    const int32_t arc = ll_anchor();
    Snap s;
    snap_take(&s);
    ll_deposit_cell(3, 4, 2, 1, 30000, 10, -20, 1);
    const int32_t id = ll_entity_add(LL_KIND_DROPLET, 1, 100 << 8, 90 << 8, 0, 64, 0, 0);
    ll_entity_launch((uint32_t)id, 256, 0, 0, 0);
    char w0[160];
    const int changed = !snap_equal(&s, w0, sizeof w0);
    const int32_t n = ll_unfold_to_anchor();
    const int same = snap_equal(&s, why, sizeof why);
    snprintf(buf, sizeof buf, "anchor=%d state_changed=%d frames_unwound=%d %s", arc, changed, n, why);
    check("unfold with zero frames returns pending deposits, adds and launches", arc == 0 && changed && n == 0 && same, buf);
    /* the same events followed by one frame, then one more pending deposit */
    ll_deposit_cell(3, 4, 2, 1, 30000, 10, -20, 1);
    run_frame(1);
    ll_deposit_cell(5, 6, 1, 0, 20000, 0, 0, 1);
    const int32_t n2 = ll_unfold_to_anchor();
    const int same2 = snap_equal(&s, why, sizeof why);
    snprintf(buf, sizeof buf, "frames_unwound=%d %s", n2, why);
    check("unfold with one frame and a pending deposit is exact", n2 == 1 && same2, buf);
    check("unfold with pending events: seal audit and parity", ll_seal_audit() == 1 && ll_parity_scan() == 0, "");
    snap_free(&s);
}

/* The boundary event log refuses, before any change, the event that does not fit. */
static void test_event_log_refusal(void) {
    char buf[240], why[160];
    const uint32_t W = 128, H = 128;
    engine_init(W, H, 64, 1u << 20);
    g_px = (size_t)W * H; g_ncells = ll_lattice_info(4); g_ntex = ll_lattice_info(5);
    run_frame(0); run_frame(0);
    const int32_t arc = ll_anchor();
    Snap s;
    snap_take(&s);
    uint32_t accepted = 0;
    int32_t rc = 0;
    for (uint32_t i = 0; i < LL_EVENT_LOG_CAPACITY + 8u; i++) {     /* alternating signs on one cell */
        rc = ll_deposit_cell(4, 4, 4, 1, 60000, 0, 0, (i & 1u) ? -1 : 1);
        if (rc == 0) accepted++; else break;
    }
    const size_t nacc = (size_t)ll_debug_bytes(0);
    uint8_t *acc = malloc(nacc);
    memcpy(acc, ll_debug_ptr(0), nacc);
    const int32_t rc2 = ll_deposit_cell(5, 5, 1, 0, 1000, 0, 0, 1);
    const int32_t rc3 = ll_entity_add(LL_KIND_DROPLET, 1, 60 << 8, 40 << 8, 0, 64, 0, 0);
    const int32_t rc4 = ll_scene_ripple(1);
    const int unchanged = memcmp(acc, ll_debug_ptr(0), nacc) == 0 && ll_entity_count() == 0u;
    run_frame(0);
    const int32_t n = ll_unfold_to_anchor();
    const int same = snap_equal(&s, why, sizeof why);
    snprintf(buf, sizeof buf, "anchor=%d accepted=%u first_refusal=%d later=%d,%d,%d state_unchanged_by_refusals=%d unwound=%d %s",
             arc, accepted, rc, rc2, rc3, rc4, unchanged, n, why);
    check("a full event log refuses the next boundary event and changes nothing", accepted == LL_EVENT_LOG_CAPACITY && rc == -3 && rc2 == -3
          && rc3 == -4 && rc4 == -4 && unchanged, buf);
    check("the rewind stays exact after a full event log", n == 1 && same, buf);
    check("an anchor empties the event log", ll_anchor() == 0 && ll_deposit_cell(5, 5, 1, 0, 1000, 0, 0, 1) == 0, "");
    free(acc); snap_free(&s);
}

/* External reversible world: exchanges carry no event; the client supplies the opposite exchange before a rewind. */
static void test_exchange_contract(void) {
    char buf[240], why[160];
    const uint32_t W = 160, H = 160;
    engine_init(W, H, 64, 1u << 25);                 /* a 32 MiB ring keeps all 40 frames step-exact */
    g_px = (size_t)W * H; g_ncells = ll_lattice_info(4); g_ntex = ll_lattice_info(5);
    run_frame(0); run_frame(0);
    ll_anchor();
    Snap s0;
    snap_take(&s0);
    /* 20,000 signed exchanges in 40 frames: far beyond the event log */
    uint64_t seed = 77;
    enum { PER = 500, FRAMES = 40 };
    static uint32_t log_cu[PER * FRAMES], log_cv[PER * FRAMES], log_sl[PER * FRAMES], log_ar[PER * FRAMES];
    uint32_t refused = 0, bad = 0, k = 0;
    Snap mid; int have_mid = 0; uint32_t k_mid = 0;
    for (int f = 0; f < FRAMES; f++) {
        if (f == 30) { snap_take(&mid); have_mid = 1; k_mid = k; }
        for (int i = 0; i < PER; i++, k++) {
            log_cu[k] = (uint32_t)(sm(&seed) % 10u); log_cv[k] = (uint32_t)(sm(&seed) % 10u);
            log_sl[k] = (uint32_t)(sm(&seed) % 8u); log_ar[k] = 256u + (uint32_t)(sm(&seed) % 60000u);
            if (ll_exchange_cell(log_cu[k], log_cv[k], log_sl[k], 1, log_ar[k], 0, 0, 1) != 0) refused++;
        }
        run_frame(0);
        if (f % 8 == 7) { ll_audit_reset(); bad += ll_audit_rows(0, H) + ll_verify_layer2(); }
    }
    /* ten frames back, one at a time: the client first returns the exchanges of that frame */
    int32_t undone = 0;
    for (int f = FRAMES - 1; f >= 30; f--) {
        for (int i = PER - 1; i >= 0; i--) { const uint32_t j = (uint32_t)f * PER + (uint32_t)i; ll_exchange_cell(log_cu[j], log_cv[j], log_sl[j], 1, log_ar[j], 0, 0, -1); }
        undone += ll_undo_frame();
    }
    const int same_mid = have_mid && snap_equal(&mid, why, sizeof why);
    snprintf(buf, sizeof buf, "exchanges=%u refused=%u audit_and_layer2_mismatch=%u frames_undone=%d %s", k, refused, bad, undone, why);
    check("exchanges beyond the event log stay exact, and ten frames undo to the retained state", refused == 0 && bad == 0 && undone == 10 && same_mid && k_mid == 15000u, buf);
    /* the rest: every remaining exchange is returned, then one unfold */
    for (uint32_t j = k_mid; j-- > 0u;) ll_exchange_cell(log_cu[j], log_cv[j], log_sl[j], 1, log_ar[j], 0, 0, -1);
    const int32_t n = ll_unfold_to_anchor();
    const int same0 = snap_equal(&s0, why, sizeof why);
    snprintf(buf, sizeof buf, "frames_unwound=%d %s", n, why);
    check("unfold after the client returned its exchanges equals the anchor", n == 30 && same0 && ll_verify_layer2() == 0, buf);
    /* negative control: an unfold with exchanges still outstanding leaves the accumulators ahead of the cells */
    ll_exchange_cell(3, 3, 2, 1, 40000, 0, 0, 1);
    run_frame(0);
    ll_unfold_to_anchor();
    const uint32_t l2 = ll_verify_layer2();
    ll_exchange_cell(3, 3, 2, 1, 40000, 0, 0, -1);
    snprintf(buf, sizeof buf, "layer2_mismatch_with_outstanding_exchange=%u after_return=%u", l2, ll_verify_layer2());
    check("negative control: an outstanding exchange is reported by the Layer 2 verification", l2 > 0 && ll_verify_layer2() == 0, buf);
    snap_free(&s0); if (have_mid) snap_free(&mid);
}

/* Frame epochs pass 8192 (the 13-bit epoch field of cells and texels wraps) with the lattice exact throughout. */
static void test_epoch_rollover(void) {
    char buf[200];
    const uint32_t W = 96, H = 96;
    engine_init(W, H, 64, 1u << 20);
    g_px = (size_t)W * H;
    ll_scene_glass_build(24, 9);
    run_frame(0);
    ll_scene_ripple(1);
    uint32_t bad = 0, audits = 0, woke = 0;
    for (uint32_t f = 0; f < 8300u; f++) {
        woke += run_frame(1);
        if (f % 512u == 0u || (f >= 8180u && f <= 8200u)) { ll_audit_reset(); bad += ll_audit_rows(0, H) + ll_verify_layer2(); audits++; }
    }
    const int64_t epoch = ll_frame_header()->frame_epoch;
    snprintf(buf, sizeof buf, "frame_epoch=%lld audits=%u state_and_layer2_mismatch=%u observers_woken=%u parity_errors=%u", (long long)epoch, audits, bad, woke, ll_parity_scan());
    check("epoch rollover at 8192 frames: audit, Layer 2, parity and seal stay exact", epoch > 8192 && bad == 0 && woke > 0 && ll_parity_scan() == 0 && ll_seal_audit() == 1, buf);
}

/* A cell that changes while its column is outside the visible rectangle is observed exactly when revealed. */
static void test_hidden_span_change(void) {
    char buf[200];
    const uint32_t W = 320, H = 416;
    engine_init(W, H, 400, 1u << 22);
    g_px = (size_t)W * H;
    ll_scene_glass_build(300, 5);
    run_frame(0); run_frame(0);
    ll_set_visible_rect(0, 0, W, 208);
    run_frame(0);
    ll_deposit_cell(10, 20, 3, 1, 50000, 20, -10, 1);     /* row 320: hidden */
    const uint32_t a1 = run_frame(0);
    ll_deposit_cell(10, 20, 3, 1, 50000, 20, -10, -1);    /* removed while still hidden */
    ll_deposit_cell(4, 22, 2, 0, 30000, 0, 0, 1);
    const uint32_t a2 = run_frame(0);
    ll_audit_reset();
    const uint32_t bad_hidden = ll_audit_rows(0, H);
    const uint32_t held = ll_audit_info(3);
    ll_set_visible_rect(0, 0, W, H);
    const uint32_t a3 = run_frame(0);
    run_frame(0);
    ll_audit_reset();
    const uint32_t bad = ll_audit_rows(0, H) + ll_verify_layer2();
    snprintf(buf, sizeof buf, "active_while_hidden=%u,%u held=%u mismatch_hidden=%u revealed_active=%u mismatch_after=%u held_after=%u", a1, a2, held, bad_hidden, a3, bad, ll_audit_info(3));
    check("a change during a hidden span is held and observed exactly at the reveal", a1 == 0 && a2 == 0 && held > 0 && bad_hidden == 0 && a3 > 0 && bad == 0 && ll_audit_info(3) == 0, buf);
}

int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "--vectors") == 0) { print_vectors(); return 0; }
    test_parity();
    test_hilbert();
    test_hash_known_answers();
    test_engine(300, 1u << 22, "N=300 ring=4MiB");
    test_engine(3000, 1u << 17, "N=3000 ring=128KiB");
    test_vacuum_unfold();
    test_order_independence();
    test_fuzz();
    test_visible_rect();
    test_observed_is_not_vacuum();
    test_present_buffer();
    test_invalidate_rect();
    test_rewind_reholds_vacuum();
    test_unfold_pending_events();
    test_event_log_refusal();
    test_exchange_contract();
    test_epoch_rollover();
    test_hidden_span_change();
    free(g_arena);
    printf("TEST_CORE checks=%d failed=%d\n", g_checks, g_failed);
    return g_failed != 0;
}
