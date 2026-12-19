/*
 * liquidlight_experiment.h: the Glass-Shatter Proof experiment as a host-driven step machine.
 *
 * The schedule lives here once, in freestanding C11, so the native host, the wasm32 host and the Metal host run
 * the identical sequence of core calls. A host owns only three things: the clock, the observer backend
 * (who answers an OBSERVE or AUDIT request), and the reference copy used by the restore comparison.
 *
 * Host loop:
 *     ll_init(...); ll_exp_begin(n, seed, flags);
 *     for (;;) {
 *         t0 = clock(); op = ll_exp_next();
 *         OBSERVE : observe active [value(1), value(1) + value(2)) then stop the clock; value(3) is the
 *                   replica index (0 for the first pass, 1.. for identical replays of the shatter)
 *         AUDIT   : audit every row, ll_exp_report(state_mismatch, 0)
 *         SNAPSHOT: copy the observer, cell and plate slabs
 *         COMPARE : compare the slabs with the copy, ll_exp_report(bytes_differing, restore_abs_err)
 *         UNIT    : the call itself was the unit; value(0) is its label, value(1) its normalization count
 *         DONE    : read the results
 *     }
 * Every result slot is a deterministic integer. Two conforming backends produce identical result vectors.
 */
#ifndef LIQUIDLIGHT_EXPERIMENT_H
#define LIQUIDLIGHT_EXPERIMENT_H

#include "liquidlight_core.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LL_XOP_DONE     0u
#define LL_XOP_UNIT     1u
#define LL_XOP_OBSERVE  2u
#define LL_XOP_AUDIT    3u
#define LL_XOP_SNAPSHOT 4u
#define LL_XOP_COMPARE  5u

/* unit and observe labels (value(0)) */
#define LL_XL_BUILD          1u
#define LL_XL_COLD_BEGIN     2u
#define LL_XL_COLD_END       3u
#define LL_XL_STILL_BEGIN    4u
#define LL_XL_STILL_END      5u
#define LL_XL_RIPPLE_BEGIN   6u
#define LL_XL_RIPPLE_END     7u
#define LL_XL_SETTLE_BEGIN   8u
#define LL_XL_SETTLE_END     9u
#define LL_XL_SHATTER_BEGIN  10u
#define LL_XL_SHATTER_END    11u
#define LL_XL_REPLAY_BEGIN   12u
#define LL_XL_REPLAY_END     13u
#define LL_XL_CONTROL_BEGIN  14u
#define LL_XL_CONTROL_END    15u
#define LL_XL_ANCHOR         16u
#define LL_XL_FRACTURE       17u
#define LL_XL_BRANCH_SHARP   18u /* pure query over observers that cross a resolved (conic) cell       */
#define LL_XL_BRANCH_SOFT    19u /* pure query over observers that cross only consolidated cells       */
#define LL_XL_BRANCH_EMPTY   20u /* pure query over observers whose column holds no matter             */
#define LL_XL_NAIVE          21u /* per-entity reference over a pixel sample: work grows with entities */
#define LL_XL_UNDO           22u
#define LL_XL_UNFOLD         23u
#define LL_XL_VERIFY         24u
#define LL_XL_MUTATION       25u
#define LL_XL_SEAL_COMMIT    26u /* 224 B envelope rebuilds, value(1) repetitions                      */
#define LL_XL_CONTROL        27u
#define LL_XL_CARRIER_TAG    28u /* position-bound SipHash-2-4-128 carrier tags, value(1) repetitions   */
#define LL_XL_OBS_COLD       30u
#define LL_XL_OBS_STILL      31u
#define LL_XL_OBS_RIPPLE     32u
#define LL_XL_OBS_SETTLE     33u
#define LL_XL_OBS_SHATTER    34u
#define LL_XL_OBS_REPLAY     35u
#define LL_XL_OBS_CONTROL    36u
#define LL_XL_COUNT          40u

#define LL_XF_FULL_SEAL_SWEEP 0x1u /* run the keyed-seal column of the 128-bit alteration sweep (O(lattice) per bit) */

#define LL_EXP_BATCH          4096u
#define LL_EXP_STILL_FRAMES   3u
#define LL_EXP_RIPPLE_FRAMES  8u
#define LL_EXP_SETTLE_FRAMES  3u
#define LL_EXP_SHATTER_FRAMES 16u
#define LL_EXP_SHATTER_TICKS  2u
#define LL_EXP_REPLICAS       4u  /* identical replays of the shatter after the unwind (timing replicas) */
#define LL_EXP_REPLAY_FRAMES  (LL_EXP_REPLICAS * LL_EXP_SHATTER_FRAMES)

LL_API void        ll_exp_begin(uint32_t n_entities, uint64_t seed, uint32_t flags);
LL_API uint32_t    ll_exp_next(void);
LL_API uint32_t    ll_exp_value(uint32_t k);
LL_API void        ll_exp_report(uint64_t a, uint64_t b);
LL_API uint32_t    ll_exp_result_count(void);
LL_API const char *ll_exp_result_name(uint32_t i);
LL_API uint64_t    ll_exp_result(uint32_t i);
LL_API const char *ll_exp_label_name(uint32_t label);

#ifdef __cplusplus
}
#endif

#endif /* LIQUIDLIGHT_EXPERIMENT_H */
