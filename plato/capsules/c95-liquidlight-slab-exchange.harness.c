/* c95-liquidlight-slab-exchange.harness.c - independent oracle and negative controls */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int llx_selfcheck(void);
int llx_port(const double *x, int n, double *y, int m);

static double unit(uint64_t *s) {
    *s = *s * 6364136223846793005ULL + 1442695040888963407ULL;
    return (double)(*s >> 11) / 9007199254740992.0;
}

int main(void) {
    if (llx_selfcheck() != 0) { fprintf(stderr, "FAIL: llx_selfcheck = %d\n", llx_selfcheck()); return 1; }

    /* 1. Oracle: the real product of the slab factors does not depend on the order. Every view of an absorbing
     *    column must lie within 8 units of 2^-16 below it, and two views within 7 units of each other. */
    uint64_t seed = 0x1D0C0FFEEULL;
    double worst_oracle = 0.0, worst_view = 0.0, worst_code = 0.0;
    int columns = 0;
    for (int trial = 0; trial < 20000; trial++) {
        double x[17], y[6], real = 1.0;
        for (int s = 0; s < 8; s++) { x[s] = unit(&seed); x[8 + s] = unit(&seed); }
        for (int s = 0; s < 8; s++) {
            const double t = floor(x[s] * 65535.0 + 0.5), c = floor(x[8 + s] * 255.0 + 0.5);
            real *= floor(((255.0 - c) * 65535.0 + c * t) / 255.0) / 65536.0;
        }
        real *= 65535.0;
        for (int mask = 1; mask < 8; mask++) {
            x[16] = (double)mask;
            if (llx_port(x, 17, y, 6) != 6) { fprintf(stderr, "FAIL: absorbing column refused at trial %d mask %d\n", trial, mask); return 1; }
            const double below = real - y[1] * 65536.0;
            if (below < -1e-6 || below >= 8.0) { fprintf(stderr, "FAIL: view is %.3f units from the real product\n", below); return 1; }
            if (below > worst_oracle) worst_oracle = below;
            if (y[2] > worst_view) worst_view = y[2];
            if (fabs(y[3] - y[4]) > worst_code) worst_code = fabs(y[3] - y[4]);
        }
        columns++;
    }
    if (worst_view > 7.0 || worst_code > 1.0) { fprintf(stderr, "FAIL: bound exceeded\n"); return 1; }

    /* 2. negative_control: an emissive column is order-dependent and is refused through the invariant path. */
    int emissive_refused = 0, emissive_tried = 0;
    for (int trial = 0; trial < 2000; trial++) {
        double x[18], y[6];
        for (int s = 0; s < 8; s++) { x[s] = 0.2 + 0.6 * unit(&seed); x[8 + s] = 0.5 + 0.5 * unit(&seed); }
        x[16] = 7.0; x[17] = 0.5;
        const int rc = llx_port(x, 18, y, 6);
        emissive_tried++;
        if (rc == -2) emissive_refused++;
        else if (rc != 6) { fprintf(stderr, "FAIL: emissive column returned %d\n", rc); return 1; }
    }
    if (emissive_refused < emissive_tried * 9 / 10) { fprintf(stderr, "FAIL: negative_control refused only %d of %d\n", emissive_refused, emissive_tried); return 1; }

    /* 3. Argument refusals and determinism. */
    double x[18] = { 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 1, 1, 1, 1, 1, 1, 1, 1, 3, 0 }, y1[6], y2[6];
    if (llx_port(0, 17, y1, 6) != -1 || llx_port(x, 16, y1, 6) != -1 || llx_port(x, 17, y1, 5) != -1) { fprintf(stderr, "FAIL: argument refusal\n"); return 1; }
    x[16] = 8.0; if (llx_port(x, 17, y1, 6) != -1) { fprintf(stderr, "FAIL: mask 8 accepted\n"); return 1; }
    x[16] = 2.5; if (llx_port(x, 17, y1, 6) != -1) { fprintf(stderr, "FAIL: fractional mask accepted\n"); return 1; }
    x[16] = 3.0; x[0] = 1.5; if (llx_port(x, 17, y1, 6) != -1) { fprintf(stderr, "FAIL: transmittance 1.5 accepted\n"); return 1; }
    x[0] = 0.5;
    if (llx_port(x, 17, y1, 6) != 6 || llx_port(x, 17, y2, 6) != 6) { fprintf(stderr, "FAIL: port\n"); return 1; }
    for (int i = 0; i < 6; i++) if (y1[i] != y2[i]) { fprintf(stderr, "FAIL: port is not deterministic\n"); return 1; }
    /* eight half-transmitting, fully covering slabs: 2^-8 of the light passes */
    if (fabs(y1[0] - 1.0 / 256.0) > 9.0 / 65536.0) { fprintf(stderr, "FAIL: 2^-8 column gives %.9f\n", y1[0]); return 1; }

    printf("llx columns=%d views=7 max_units_below_real=%.3f max_view_units=%.0f max_code_quanta=%.0f emissive_refused=%d/%d PASS\n",
           columns, worst_oracle, worst_view, worst_code, emissive_refused, emissive_tried);
    return 0;
}
