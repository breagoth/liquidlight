/* dump_frame.c: renders the reference scene through the persistent observer lattice and writes PPM images.
 * Usage: dump_frame <width> <height> <entities> <shatter_frames> <out_prefix>                       */
#include "../native/liquidlight_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void run_frame(uint32_t ticks) {
    const uint32_t n = ll_frame_begin(ticks);
    for (uint32_t i = 0; i < n; i += 4096u) ll_observe_batch(i, 4096u);
    ll_frame_end();
}

static void write_ppm(const char *path, uint32_t w, uint32_t h) {
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fprintf(f, "P6\n%u %u\n255\n", w, h);
    const uint8_t *fb = ll_framebuffer();
    for (uint64_t i = 0; i < (uint64_t)w * h; i++) fwrite(fb + i * 4, 1, 3, f);
    fclose(f);
}

int main(int argc, char **argv) {
    if (argc < 6) { fprintf(stderr, "usage: dump_frame W H N FRAMES PREFIX\n"); return 2; }
    LlConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.width = (uint32_t)atoi(argv[1]); cfg.height = (uint32_t)atoi(argv[2]);
    cfg.max_entities = (uint32_t)atoi(argv[3]) + 16u;
    cfg.flags = LL_CFG_FRAMEBUFFER;
    cfg.ring_bytes = 1u << 20;
    const uint64_t bytes = ll_arena_bytes(&cfg);
    void *arena = malloc((size_t)bytes);
    if (!arena || ll_init(arena, bytes, &cfg) != 0) { fprintf(stderr, "init failed\n"); return 1; }
    ll_scene_glass_build((uint32_t)atoi(argv[3]), 0x51A7);
    char path[512];
    run_frame(0); run_frame(0);
    snprintf(path, sizeof path, "%s-intact.ppm", argv[5]);
    write_ppm(path, cfg.width, cfg.height);
    ll_scene_fracture();
    const int frames = atoi(argv[4]);
    for (int f = 0; f < frames; f++) run_frame(2);
    snprintf(path, sizeof path, "%s-shatter.ppm", argv[5]);
    write_ppm(path, cfg.width, cfg.height);
    printf("audit_state_mismatch=%u max_steps=%llu\n", ll_audit_rows(0, cfg.height), (unsigned long long)ll_stats()->max_steps);
    free(arena);
    return 0;
}
