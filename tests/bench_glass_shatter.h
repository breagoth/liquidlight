/*
 * bench_glass_shatter.h: observer-backend interface of the Glass-Shatter benchmark host.
 * The CPU backend lives in bench_glass_shatter.c; the Metal backend lives in native/liquidlight_metal.mm.
 */
#ifndef BENCH_GLASS_SHATTER_H
#define BENCH_GLASS_SHATTER_H

#include <stdint.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const char *name;
    void (*prepare)(void *ctx);                                  /* after ll_init, once per run            */
    void (*observe)(void *ctx, uint32_t first, uint32_t count);  /* observe active [first, first + count)  */
    uint32_t (*audit)(void *ctx);                                /* full-lattice audit, state_mismatch     */
    void (*release)(void *ctx);                                  /* before the arena is freed              */
    void (*describe)(void *ctx, FILE *json);                     /* backend lines of the JSON document     */
    void *(*arena_alloc)(void *ctx, uint64_t bytes);             /* optional: backend-owned arena memory   */
    void (*arena_free)(void *ctx, void *arena, uint64_t bytes);
    void *ctx;
    double gpu_observe_s, gpu_audit_s;                           /* accumulated GPU execution time         */
    uint64_t gpu_observe_items, gpu_audit_items;
} LlBenchBackend;

int ll_bench_main(int argc, char **argv, LlBenchBackend *backend);

#ifdef __cplusplus
}
#endif

#endif /* BENCH_GLASS_SHATTER_H */
