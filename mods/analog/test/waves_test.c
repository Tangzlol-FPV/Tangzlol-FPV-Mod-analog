// SPDX-License-Identifier: AGPL-3.0-or-later
/* The phases between the antennas (waves.h) out of the combining's own sums, the goggles' (view/mrc4.c) and the radio's
 * (hook/cp_mrc4.h): what was put into the samples comes out, whichever antenna is the strongest; noise says so; a gap and a full ring
 * lose cells, not the order. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../hook/cp_mrc4.h"
#include "../hook/cp_offload.h"
#include "../view/iq_pack.h"
#include "../view/mrc4.h"
#include "../waves.h"

static int fails;
#define CHECK(c) do { if (!(c)) { fails++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)
#define PI 3.14159265358979
enum { N = 4000 };

static double gauss(void) { const double u = (rand() + 1.0) / (RAND_MAX + 2.0), v = (rand() + 1.0) / (RAND_MAX + 2.0); return sqrt(-2 * log(u)) * cos(2 * PI * v); }
static double angle(const waves_cell_t *c, int i) { return atan2(c->im[i], c->re[i]); }
static double alike(const waves_cell_t *c, int i) { return hypot(c->re[i], c->im[i]) / 32767; }
static double off(double a, double b) { return fabs(remainder(a - b, 2 * PI)); }

/* 130 frames of 260 us: amplitude and phase of each antenna, noise; the last whole cell */
static waves_cell_t frames(const double amp[4], const double at[4], double noise, int gain, int *cells)
{
    static int8_t s[8 * N];
    static uint8_t lut[IQP_LUT_SIZE], ph[N];
    static int built;
    if (!built) { iqp_build_phase_lut(lut); built = 1; }
    mrc4_t m;
    waves_sum_t sum = { 0 };
    waves_cell_t c = { 0 }, got = { 0 };
    double p = 0;
    mrc4_reset(&m);
    *cells = 0;
    for (int f = 0; f < 170; f++) {
        for (int k = 0; k < N; k++) {
            p += 0.4 * sin(k * 0.01 + f);
            for (int a = 0; a < 4; a++) {
                s[8 * k + 2 * a] = (int8_t)lrint(fmax(-128, fmin(127, amp[a] * cos(p + at[a]) + noise * gauss())));
                s[8 * k + 2 * a + 1] = (int8_t)lrint(fmax(-128, fmin(127, amp[a] * sin(p + at[a]) + noise * gauss())));
            }
        }
        mrc4_phase(&m, s, N, lut, ph);
        if (waves_add(&sum, m.cr, m.ci, m.p, (N + 15) / 16, 1000000 + (uint64_t)f * 260, gain, &c)) {
            CHECK(c.t_us >= 1000000 && c.t_us < 1000000 + (uint64_t)f * 260);
            CHECK(!*cells || (c.t_us - got.t_us >= WAVES_CELL_US && c.t_us - got.t_us < WAVES_CELL_US + 600));
            CHECK(c.frames >= 76 && c.frames <= 79 && c.gain == gain);
            got = c;
            ++*cells;
        }
    }
    return got;
}

static void phases(void)
{
    const double at[4] = { 0.4, 2.9, -1.2, 1.7 };
    int n;
    for (int strong = 0; strong < 4; strong++) {
        double amp[4] = { 20, 20, 20, 20 };
        amp[strong] = 80;
        const waves_cell_t c = frames(amp, at, 0, 40, &n);
        CHECK(n == 2);
        CHECK(off(angle(&c, 0), at[3] - at[2]) < 0.03 && off(angle(&c, 1), at[0] - at[2]) < 0.03 && off(angle(&c, 2), at[1] - at[2]) < 0.03);
        for (int i = 0; i < 3; i++) CHECK(alike(&c, i) > 0.98);
        for (int a = 0; a < 4; a++) CHECK(fabs(c.db[a] / 10.0 - (20 * log10(amp[a] / 128) - 40 - 30)) < 0.4);      /* as view.c's signal_db */
    }
    /* noise: its size says how much there is of it */
    const double weak[4] = { 0, 0, 20, 20 };
    waves_cell_t c = frames(weak, at, 10, 40, &n);
    CHECK(off(angle(&c, 0), at[3] - at[2]) < 0.1 && alike(&c, 0) > 0.55 && alike(&c, 0) < 0.8 && alike(&c, 1) < 0.15);
    const double none[4] = { 0 };
    c = frames(none, at, 20, 40, &n);
    for (int i = 0; i < 3; i++) CHECK(alike(&c, i) < 0.15);
    c = frames(none, at, 0, 40, &n);                    /* not even that */
    CHECK(n == 2 && !c.re[0] && !c.im[0] && c.db[2] <= -1500);
}

/* The same out of what the radio sends with its frames of 131 us: the words before the samples, each antenna's power and in the top
 * byte of the last one a weight, by the frame's number. every: a frame that does not come, 0 none; bare: a hook that sends no weights */
static waves_cell_t pieces(const double amp[4], const double at[4], double noise, int gain, int every, int bare, int *cells, int *sets)
{
    enum { M = IQP_SMALL_N };
    static uint32_t x[2 * M];
    static uint8_t out[2 * M + 64];
    int8_t *const s = (int8_t *)x;
    cp_mrc4_t m;
    waves_set_t set = { 0 };
    waves_sum_t sum = { 0 };
    waves_cell_t c = { 0 }, got = { 0 };
    double p = 0;
    cp_mrc4_reset(&m);
    *cells = *sets = 0;
    for (int f = 0; f < 400; f++) {
        for (int k = 0; k < M; k++) {
            p += 0.4 * sin(k * 0.01 + f);
            for (int a = 0; a < 4; a++) {
                s[8 * k + 2 * a] = (int8_t)lrint(fmax(-128, fmin(127, amp[a] * cos(p + at[a]) + noise * gauss())));
                s[8 * k + 2 * a + 1] = (int8_t)lrint(fmax(-128, fmin(127, amp[a] * sin(p + at[a]) + noise * gauss())));
            }
        }
        uint32_t full, looked, word[4];
        cp_mrc4_run(&m, x, M, 2, 0, 0, 127, out, &full, &looked);
        const uint16_t seq = (uint16_t)(65400 + f);     /* it starts anew at 65536 */
        cp_piece_t piece;                               /* from the radio's one processor to the other */
        cp_weights_put(piece.w, m.W);
        for (int a = 0; a < 4; a++) word[a] = IQP_IQ8_MRC4_POWER((uint32_t)m.p[a]);
        if (!bare) word[3] |= IQP_IQ8_MRC4_WORD(cp_weight(piece.w, seq & 7u));
        if (every && f % every == 5) continue;
        float cr[4], ci[4], pw[4];
        for (int a = 0; a < 4; a++) pw[a] = (float)IQP_IQ8_MRC4_POWER(word[a]);
        if (!waves_set(&set, seq, IQP_IQ8_MRC4_WEIGHT(word[3]), cr, ci)) continue;
        ++*sets;
        if (!waves_add(&sum, cr, ci, pw, (M + CP_W_STEP - 1) / CP_W_STEP, 1000000 + (uint64_t)f * 131, gain, &c)) continue;
        CHECK(c.t_us >= 1000000 && c.t_us < 1000000 + (uint64_t)f * 131 && c.gain == gain && c.frames >= 10 && c.frames <= 21);
        got = c;
        ++*cells;
    }
    return got;
}

static void weights(void)
{
    const double at[4] = { 0.4, 2.9, -1.2, 1.7 };
    int n, sets;
    for (int strong = 0; strong < 4; strong++) for (int every = 0; every < 40; every += 20) {
        double amp[4] = { 20, 20, 20, 20 };
        amp[strong] = 80;
        const waves_cell_t c = pieces(amp, at, 0, 40, every, 0, &n, &sets);
        CHECK(n == 2 && (every ? sets == 30 : sets == 50));
        CHECK(off(angle(&c, 0), at[3] - at[2]) < 0.06 && off(angle(&c, 1), at[0] - at[2]) < 0.06 && off(angle(&c, 2), at[1] - at[2]) < 0.06);
        for (int i = 0; i < 3; i++) CHECK(alike(&c, i) > 0.9);      /* a weight is a whole number, 30 or so of the 127 */
        for (int a = 0; a < 4; a++) CHECK(fabs(c.db[a] / 10.0 - (20 * log10(amp[a] / 128) - 40 - 30)) < 0.4);
    }
    const double weak[4] = { 0, 0, 20, 20 };
    waves_cell_t c = pieces(weak, at, 10, 40, 0, 0, &n, &sets);
    CHECK(off(angle(&c, 0), at[3] - at[2]) < 0.1 && alike(&c, 0) > 0.55 && alike(&c, 0) < 0.8 && alike(&c, 1) < 0.15);
    const double none[4] = { 0 };
    c = pieces(none, at, 20, 40, 0, 0, &n, &sets);
    for (int i = 0; i < 3; i++) CHECK(alike(&c, i) < 0.15);
    c = pieces(none, at, 0, 40, 0, 0, &n, &sets);
    CHECK(n == 2 && !c.re[0] && !c.im[0] && c.db[2] <= -1500);
    pieces(weak, at, 10, 40, 0, 1, &n, &sets);          /* no weights in the words: nothing, not a phase of zero */
    CHECK(!n && !sets);
    pieces(weak, at, 10, 40, 6, 0, &n, &sets);          /* never eight in a row */
    CHECK(!n && !sets);
    waves_set_t s = { 0 };
    float cr[4], ci[4];
    n = 0;
    for (int i = 0; i < 24; i++) if (i < 4 || i > 11) n += waves_set(&s, (uint16_t)i, 1, cr, ci);      /* eight are missing: 4 follows 3, of another set */
    CHECK(n == 1);
}

static void gaps(void)
{
    const float cr[4] = { 1000, 1000, 1000, 1000 }, ci[4] = { 0 }, p[4] = { 1000, 1000, 1000, 1000 };
    waves_sum_t s = { 0 };
    waves_cell_t c;
    uint64_t t = 5000000;
    int n = 0;
    for (int i = 0; i < 50; i++) n += waves_add(&s, cr, ci, p, 250, t += 260, 0, &c);
    CHECK(!n);
    for (int i = 0; i < 76; i++) n += waves_add(&s, cr, ci, p, 250, i ? t += 260 : (t += 900000), 0, &c);
    CHECK(!n);                                          /* what was before the gap is not in it */
    n = waves_add(&s, cr, ci, p, 250, t += 260, 0, &c) || waves_add(&s, cr, ci, p, 250, t += 260, 0, &c);
    CHECK(n && c.t_us > 5900000 && c.re[0] > 32700 && c.im[0] == 0);
    CHECK(!waves_add(&s, cr, ci, p, 0, t, 0, &c));
}

static void ring(void)
{
    static waves_ring_t r;
    waves_msg_t m;
    waves_cell_t c = { 0 };
    CHECK(sizeof m == 8 + WAVES_MOST * 32);
    waves_take(&r, &m);
    CHECK(m.magic == WAVES_MAGIC && m.n == 0);
    uint64_t put = 0, got = 0;
    for (int round = 0; round < 40; round++) {          /* ten cells in each 200 ms */
        for (int i = 0; i < 10; i++) { c.t_us = ++put; waves_put(&r, &c); }
        waves_take(&r, &m);
        CHECK(m.n == 10);
        for (unsigned i = 0; i < m.n; i++) CHECK(m.cell[i].t_us == ++got);
    }
    for (int i = 0; i < 100; i++) { c.t_us = ++put; waves_put(&r, &c); }        /* nobody takes them */
    waves_take(&r, &m);                                 /* one message has all that is left of them */
    for (unsigned i = 0; i < m.n; i++) CHECK(m.cell[i].t_us == ++got);
    CHECK(m.n == WAVES_RING);
    waves_take(&r, &m);
    CHECK(m.n == 0);
}

int main(void)
{
    phases();
    weights();
    gaps();
    ring();
    if (fails) { printf("%d failed\n", fails); return 1; }
    printf("waves: ok\n");
    return 0;
}
