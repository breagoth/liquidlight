/* c95-liquidlight-slab-exchange.kernel.c - fixed-point Beer-Lambert column and its (Z/2)^3 slab exchange.
 *
 * A liquidlight column holds 8 depth slabs. Each slab has a coverage c in 0..255 and a transmittance t in Q16.
 * The query composes them front to back and truncates after every slab:
 *
 *     T <- (T * ((255 - c) * 65535 + c * t) / 255) >> 16
 *
 * View T_m reads slab (s xor m) at depth s, for m in (Z/2)^3. The law of this capsule: for absorbing slabs the
 * composed transmittance is the same in every view up to the truncation order. Each step loses less than one
 * unit and every factor is below one, so two views differ by at most 7 units of 2^-16, which is at most one
 * quantum of a 10-bit radiance code. Emission breaks the law: light emitted behind a slab is attenuated by it.
 */
#include <stdint.h>

#define LLX_SLABS 8u
#define LLX_BOUND 7u

typedef struct { uint32_t t_q16; uint32_t l_q16; } llx_Column;

static uint32_t llx_factor(uint32_t cover, uint32_t t_q16) {
    return ((255u - cover) * 65535u + cover * t_q16) / 255u;
}

/* Front-to-back composition in view `mask`. emit may be 0 (absorbing column). */
static llx_Column llx_compose(const uint8_t *cover, const uint16_t *t, const uint16_t *emit, uint32_t mask) {
    llx_Column c;
    c.t_q16 = 65535u; c.l_q16 = 0u;
    for (uint32_t s = 0; s < LLX_SLABS; s++) {
        const uint32_t k = (s ^ mask) & 7u;
        if (emit) c.l_q16 += (c.t_q16 * (uint32_t)emit[k]) >> 16;
        c.t_q16 = (c.t_q16 * llx_factor(cover[k], t[k])) >> 16;
    }
    return c;
}

static uint32_t llx_absdiff(uint32_t a, uint32_t b) { return a > b ? a - b : b - a; }
static uint32_t llx_code10(uint32_t t_q16) { return (t_q16 * 1023u) >> 16; }

static uint32_t llx_next(uint32_t *s) {
    uint32_t z = (*s += 0x9E3779B9u);
    z = (z ^ (z >> 16)) * 0x85EBCA6Bu;
    z = (z ^ (z >> 13)) * 0xC2B2AE35u;
    return z ^ (z >> 16);
}

/* 0 when every law holds on 2,048 seeded columns; a bit per failed law otherwise. */
int llx_selfcheck(void) {
    uint32_t seed = 0x4C4C5831u, emissive_moved = 0u;
    int bad = 0;
    for (uint32_t trial = 0; trial < 2048u; trial++) {
        uint8_t cover[LLX_SLABS];
        uint16_t t[LLX_SLABS], emit[LLX_SLABS];
        for (uint32_t s = 0; s < LLX_SLABS; s++) {
            const uint32_t r = llx_next(&seed);
            cover[s] = (uint8_t)(r & 255u);
            t[s] = (uint16_t)(r >> 16);
            emit[s] = (uint16_t)(llx_next(&seed) >> 18);
        }
        const llx_Column base = llx_compose(cover, t, 0, 0u);
        for (uint32_t m = 1; m < 8u; m++) {
            const llx_Column v = llx_compose(cover, t, 0, m);
            if (llx_absdiff(v.t_q16, base.t_q16) > LLX_BOUND) bad |= 1;
            if (llx_absdiff(llx_code10(v.t_q16), llx_code10(base.t_q16)) > 1u) bad |= 2;
            /* involution and closure: exchanging the stored slabs by m, then viewing by m, is the identity */
            uint8_t c2[LLX_SLABS];
            uint16_t t2[LLX_SLABS];
            for (uint32_t s = 0; s < LLX_SLABS; s++) { c2[s] = cover[s ^ m]; t2[s] = t[s ^ m]; }
            const llx_Column back = llx_compose(c2, t2, 0, m);
            if (back.t_q16 != base.t_q16) bad |= 4;
            const uint32_t b = (m * 5u + trial) & 7u;
            const llx_Column ab = llx_compose(c2, t2, 0, b), direct = llx_compose(cover, t, 0, m ^ b);
            if (ab.t_q16 != direct.t_q16) bad |= 8;
            const llx_Column e0 = llx_compose(cover, t, emit, 0u), e1 = llx_compose(cover, t, emit, m);
            if (llx_absdiff(e0.l_q16, e1.l_q16) > LLX_BOUND) emissive_moved++;
        }
    }
    if (emissive_moved == 0u) bad |= 16;   /* the emissive control must be able to move */
    return bad;
}

/* x[0..7] slab transmittance in [0, 1]; x[8..15] coverage in [0, 1]; x[16] view mask 0..7;
 * x[17] (optional) emission of every slab in [0, 1], 0 for an absorbing column.
 * y = [T identity, T view, |dT| in units of 2^-16, 10-bit code identity, 10-bit code view, |dL| in units of 2^-16].
 * Returns 6; -1 for a bad argument; -2 when the view moves the column by more than the bound. */
int llx_port(const double *x, int n, double *y, int m) {
    if (!x || !y || (n != 17 && n != 18) || m < 6) return -1;
    uint8_t cover[LLX_SLABS];
    uint16_t t[LLX_SLABS], emit[LLX_SLABS];
    for (int i = 0; i < 16; i++) if (!(x[i] >= 0.0 && x[i] <= 1.0)) return -1;
    if (!(x[16] >= 0.0 && x[16] <= 7.0) || x[16] != (double)(uint32_t)x[16]) return -1;
    const double e = n == 18 ? x[17] : 0.0;
    if (!(e >= 0.0 && e <= 1.0)) return -1;
    for (uint32_t s = 0; s < LLX_SLABS; s++) {
        t[s] = (uint16_t)(x[s] * 65535.0 + 0.5);
        cover[s] = (uint8_t)(x[8u + s] * 255.0 + 0.5);
        emit[s] = (uint16_t)(e * 65535.0 + 0.5);
    }
    const uint32_t mask = (uint32_t)x[16];
    const uint16_t *em = e > 0.0 ? emit : 0;
    const llx_Column a = llx_compose(cover, t, em, 0u), b = llx_compose(cover, t, em, mask);
    const uint32_t dt = llx_absdiff(a.t_q16, b.t_q16), dl = llx_absdiff(a.l_q16, b.l_q16);
    y[0] = (double)a.t_q16 / 65536.0; y[1] = (double)b.t_q16 / 65536.0; y[2] = (double)dt;
    y[3] = (double)llx_code10(a.t_q16); y[4] = (double)llx_code10(b.t_q16); y[5] = (double)dl;
    if (dt > LLX_BOUND || dl > LLX_BOUND) return -2;
    return 6;
}
