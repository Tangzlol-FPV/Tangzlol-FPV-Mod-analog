// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (c) 2026 Tangzlol_FPV (Tangzlol-FPV Mod analog, a fork of tinkerglass)
#include "null4.h"
#include "mrc4.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* Found by simulation (README, "Another transmitter on the channel"): two stretches of a real NTSC signal into four antennas */
#define PIECE     2048          /* samples with weights of their own */
#define LEAST     512           /* fewer keep the last ones */
#define STEP      16            /* the weights come from every 16th sample */
#define LOOKS     192           /* of the longest piece, 1.5 * PIECE */
#define TURNS     3             /* with another transmitter, */
#define TURNS_ONE 2             /* without, */
#define TURNS_NEW 8             /* and at the very start */
#define HEARD     0.87f         /* look()'s answer from which a transmitter counts as heard: 3.5 dB over all else */
#define ENOUGH    0.01f         /* a turn that betters it by less is the last */
#define ALIKE     0.003f        /* and two sums whose answers differ by less are about as clear */
#define NOISE     0.80f         /* where it says noise, */
#define CLEAR     0.93f         /* and where a look is believed wholly */
#define SAME      0.15f         /* two waves this much alike (squared correlation) are one transmitter's */
#define STANDS    4.0f          /* a transmitter stands out from the noise by that, */
#define BESIDE    0.01f         /* and beside another one it has that share of its power at least */
#define FAR       0.4f          /* like() under which a place is not the one of a moment ago */
#define SURE      0.6f
#define ELSEWHERE 0.7f          /* near() under which it is not either, when the lines say so as well */
#define SLOW      0.4f          /* a weak signal's place goes this far a piece */
#define LOAD      0.003f        /* what is added to the four antennas' own power before it is inverted, a share of it; */
#define LOAD_OLD  0.02f         /* more with a place of a moment ago, which would be nulled itself for the little it is off */
#define RATE      15360000u
#define MOMENT    (RATE * 3 / 1000)     /* no transmitter goes FAR in that time */
#define AGAIN     5000          /* three pieces */
#define STAYS     (RATE / 50)           /* who is heard alone for so long, and nobody has seen it beside ours, is ours, camera or not */
#define GONE      (RATE / 5)            /* the other one's place is forgotten after that much silence */
#define SHOW      (RATE / 4)            /* and it is shown after that much of ours */
#define MISSED    (RATE / 50)   /* who is not heard for that long may be gone */
/* A camera is known by its lines: the tip of a sync, 72 samples, lies under all else, and the next one comes a line later, as evenly as a crystal swings */
#define NTSC      976.19        /* samples a line has, */
#define PAL       983.04
#define A_LINE    979.6         /* and between the two */
#define CLOCKS    0.1           /* so much it may be off: 100 ppm */
#define TIP       16            /* a tip is looked for in so many samples, */
#define HOP       48            /* every so many: one of them is wholly in it */
#define FALLS     0.08f         /* radians a sample that it lies under what comes after it, at least; a real one 0.5 */
#define NEXT      16            /* the next line's is there, give or take so many samples */
#define CAMERA    16            /* so many lines whose syncs follow each other are a camera's, and no burst's; */
#define FEW       4             /* and so many say something of a camera that is known; */
#define SURELY    48            /* more are not counted: a field sync takes up to 18 off */
#define EDGE      5.0           /* samples a line's place is measured off; many lines, whose errors are not independent */
#define WANDERS   8e-13         /* a camera's line length wanders: samples^2 a line. Measured on the recording: 1.7 samples after 2.5 s, 18 after 10 s; twice that here */
#define CLOSE     6.0           /* samples within which the lines must be known to say who is who: for some seconds after they were last seen */
#define STALE     (10 * (int32_t)RATE)  /* then they are forgotten */
#define RECALLS   (40 * (int32_t)RATE)  /* and who left its name is known again by its fields for so long: these are off by a line or so then */
#define SHARP     1e-6          /* a line's length is known by then, to a millionth */
#define JUMP      8             /* samples a line may be off where it is expected, besides what is not known better */
#define LONGS     3             /* the line of a field that begins with the first long pulse of its sync, */
#define FIRST     9             /* and the first one with an ordinary sync */
#define YOUNG     4             /* so many long pulses that were where they had to be, and a field's first line is known without a doubt */
#define STRIKES   4             /* long pulses that are missing in a row: two fields */
#define BEFORE    24            /* samples before a line's start that are looked at, */
#define BEHIND    136           /* and behind it */
#define FITS      0.35f         /* misfit() under which a line is a camera's, */
#define MISFITS   0.7f          /* and over which it is not */
#define VOTES     2             /* so many lines in a row for the other one turn them */
#define BEGINS    (RATE / 16)   /* until ours was seen for that long, the stronger one of two is ours */
#define TWO       (RATE / 200)          /* two cameras seen at once for so long, all in all, are two */
#define ECHO      100           /* samples: an echo is late by less; */
#define LATE      24            /* and when it alone is left, one that is late by less than this is the same camera, */
#define STEPS     5.0f          /* whose lines come by another way when they are so much later or sooner than they had to be, lately */
#define KEEPS     (RATE / 10)           /* beside another one, a camera that was ours is not given up before it was not seen for so long */
#define LOUDER    3.0f          /* of two ways that ours comes, the one that is so much stronger is the picture */
#define LOSES     (RATE / 160)          /* the other one is no longer followed when it was not seen for so long */
enum { OURS, THEIRS, LEFT = NULL4_LEFT };

/* Four numbers at once: one NEON register on the goggles, one SSE register on a PC, and the same C for both */
typedef float four_t __attribute__((vector_size(16), may_alias));
typedef int32_t fouri_t __attribute__((vector_size(16), may_alias));
typedef int8_t bytes_t __attribute__((vector_size(8)));
typedef float eight_t __attribute__((vector_size(32)));
#define AT(p, k) (*(const four_t *)((p) + (k)))
#define PUT(p, k) (*(four_t *)((p) + (k)))
static float total(four_t v) { return v[0] + v[1] + v[2] + v[3]; }
/* 1 / sqrt(x) for x > 0, to some 24 bits */
static four_t rsqrt4(four_t x)
{
    const fouri_t i = 0x5f375a86 - ((fouri_t)x >> 1);
    four_t y = (four_t)i;
    y = y * (1.5f - 0.5f * x * y * y);
    y = y * (1.5f - 0.5f * x * y * y);
    return y * (1.5f - 0.5f * x * y * y);
}

typedef struct { _Alignas(16) float xr[4][LOOKS], xi[4][LOOKS], sr[2][LOOKS], si[2][LOOKS]; int n; } looks_t;

static float power(const n4_t *v) { float s = 0; for (int a = 0; a < 4; a++) s += v[a].r * v[a].r + v[a].i * v[a].i; return s; }
static n4_t dot(const n4_t *u, const n4_t *v)           /* u^H v */
{
    n4_t s = { 0, 0 };
    for (int a = 0; a < 4; a++) { s.r += u[a].r * v[a].r + u[a].i * v[a].i; s.i += u[a].r * v[a].i - u[a].i * v[a].r; }
    return s;
}
/* How much one direction two places are: 1 the same, whatever the strength and the phase; 0 square to each other */
static float near(const n4_t *a, const n4_t *b) { const n4_t d = dot(a, b); return (d.r * d.r + d.i * d.i) / (power(a) * power(b) + 1e-12f); }
/* The same with the strength: 0.8 for the same direction at half the amplitude */
static float like(const n4_t *a, const n4_t *b) { const n4_t d = dot(a, b); return 2 * sqrtf(d.r * d.r + d.i * d.i) / (power(a) + power(b) + 1e-12f); }
static void copy(n4_t *a, const n4_t *b) { memcpy(a, b, 4 * sizeof *a); }
static void swap(n4_t *a, n4_t *b) { n4_t x[4]; copy(x, a); copy(a, b); copy(b, x); }
static void swapf(float *a, float *b) { const float x = *a; *a = *b; *b = x; }
/* samples since something: they stop at the end */
static uint32_t more(uint32_t since, int n) { return since + (uint32_t)n < since ? UINT32_MAX : since + (uint32_t)n; }
static uint32_t less(uint32_t since, int n) { return since > (uint32_t)n ? since - (uint32_t)n : 0; }
static void swapi(int *a, int *b) { const int x = *a; *a = *b; *b = x; }
static void swapu(uint32_t *a, uint32_t *b) { const uint32_t x = *a; *a = *b; *b = x; }
/* p, but only g of the way to it from `was` */
static void part(n4_t *p, const n4_t *was, float g)
{
    for (int a = 0; a < 4; a++) { p[a].r = was[a].r + g * (p[a].r - was[a].r); p[a].i = was[a].i + g * (p[a].i - was[a].i); }
}

/* (M + load I) w = p by Cholesky, M Hermitian and not negative */
typedef struct { n4_t l[4][4]; float inv[4]; } chol_t;
static void chol(chol_t *c, n4_t M[4][4], float load)
{
    for (int i = 0; i < 4; i++) for (int j = 0; j <= i; j++) {
        float r = M[i][j].r + (i == j ? load : 0), im = M[i][j].i;
        for (int k = 0; k < j; k++) { const n4_t a = c->l[i][k], b = c->l[j][k]; r -= a.r * b.r + a.i * b.i; im -= a.i * b.r - a.r * b.i; }
        if (i == j) {
            const float least = load * 1e-3f + 1e-9f, s = sqrtf(r > least ? r : least);
            c->l[i][i] = (n4_t){ s, 0 }; c->inv[i] = 1 / s;
        } else c->l[i][j] = (n4_t){ r * c->inv[j], im * c->inv[j] };
    }
}
static void solve(const chol_t *c, const n4_t *p, n4_t *w)
{
    n4_t z[4];
    for (int i = 0; i < 4; i++) {
        float r = p[i].r, im = p[i].i;
        for (int k = 0; k < i; k++) { const n4_t l = c->l[i][k]; r -= l.r * z[k].r - l.i * z[k].i; im -= l.r * z[k].i + l.i * z[k].r; }
        z[i] = (n4_t){ r * c->inv[i], im * c->inv[i] };
    }
    for (int i = 3; i >= 0; i--) {
        float r = z[i].r, im = z[i].i;
        for (int k = i + 1; k < 4; k++) { const n4_t l = c->l[k][i]; r -= l.r * w[k].r + l.i * w[k].i; im -= l.r * w[k].i - l.i * w[k].r; }
        w[i] = (n4_t){ r * c->inv[i], im * c->inv[i] };
    }
}

/* The strongest direction of a Hermitian matrix, as long as its amplitude, into u; returns its power */
static float strongest(n4_t M[4][4], n4_t *u)
{
    int b = 0; float up = 0, val = 0;
    for (int a = 0; a < 4; a++) { if (M[a][a].r > M[b][b].r) b = a; up += 0.5f * fabsf(M[a][a].r); }   /* so that no negative one is the largest */
    for (int a = 0; a < 4; a++) u[a] = M[a][b];
    u[b].r += up;
    for (int t = 0; t < 12; t++) {
        const float n = power(u);
        if (n < 1e-20f) { memset(u, 0, 4 * sizeof *u); return 0; }
        const float g = 1 / sqrtf(n); n4_t v[4];
        for (int a = 0; a < 4; a++) { u[a].r *= g; u[a].i *= g; }
        for (int i = 0; i < 4; i++) {
            v[i] = (n4_t){ up * u[i].r, up * u[i].i };
            for (int j = 0; j < 4; j++) { v[i].r += M[i][j].r * u[j].r - M[i][j].i * u[j].i; v[i].i += M[i][j].r * u[j].i + M[i][j].i * u[j].r; }
        }
        val = dot(u, v).r - up;
        copy(u, v);
    }
    const float g = val > 0 ? sqrtf(val / (power(u) + 1e-20f)) : 0;
    for (int a = 0; a < 4; a++) { u[a].r *= g; u[a].i *= g; }
    return val;
}
/* R without anything from the direction of p: whatever is that transmitter's, changes of its amplitude too, is gone from it */
static void without(n4_t E[4][4], n4_t R[4][4], const n4_t *p)
{
    const float n = 1 / (power(p) + 1e-12f); n4_t T[4][4];
    for (int j = 0; j < 4; j++) {
        float r = 0, i = 0;
        for (int k = 0; k < 4; k++) { r += p[k].r * R[k][j].r + p[k].i * R[k][j].i; i += p[k].r * R[k][j].i - p[k].i * R[k][j].r; }
        r *= n; i *= n;
        for (int k = 0; k < 4; k++) T[k][j] = (n4_t){ R[k][j].r - (p[k].r * r - p[k].i * i), R[k][j].i - (p[k].r * i + p[k].i * r) };
    }
    for (int k = 0; k < 4; k++) {
        float r = 0, i = 0;
        for (int j = 0; j < 4; j++) { r += T[k][j].r * p[j].r - T[k][j].i * p[j].i; i += T[k][j].r * p[j].i + T[k][j].i * p[j].r; }
        r *= n; i *= n;
        for (int j = 0; j < 4; j++) E[k][j] = (n4_t){ T[k][j].r - (r * p[j].r + i * p[j].i), T[k][j].i - (i * p[j].r - r * p[j].i) };
    }
}
/* Does a transmitter stand out from the noise beside q (NULL: anywhere), with at least that power? Its direction into u */
static int stands_out(n4_t R[4][4], const n4_t *q, n4_t *u, float least)
{
    n4_t E[4][4];
    if (q) without(E, R, q); else memcpy(E, R, sizeof E);
    const float top = strongest(E, u), rest = (E[0][0].r + E[1][1].r + E[2][2].r + E[3][3].r - top) / (q ? 2 : 3);
    return top > STANDS * rest && top > least;
}

/* What weights w give, made a wave of constant size (l's q-th), and what of that wave is on each antenna, into b. Returns how constant its
 * size was before: 1 for one FM transmitter alone, 0.79 for noise */
static float look(looks_t *l, const n4_t *w, int q, n4_t *b)
{
    const int n = l->n;
    float *const sr = l->sr[q], *const si = l->si[q];
    const float r0 = w[0].r, i0 = w[0].i, r1 = w[1].r, i1 = w[1].i, r2 = w[2].r, i2 = w[2].i, r3 = w[3].r, i3 = w[3].i;
    four_t m1 = { 0 }, m2 = { 0 }, br[4] = { { 0 } }, bi[4] = { { 0 } };
    for (int k = 0; k < n; k += 4) {
        /* a product a statement: each is one instruction with the sum before it */
        four_t yr = r0 * AT(l->xr[0], k), yi = r0 * AT(l->xi[0], k);
        yr += i0 * AT(l->xi[0], k); yi -= i0 * AT(l->xr[0], k);
        yr += r1 * AT(l->xr[1], k); yi += r1 * AT(l->xi[1], k);
        yr += i1 * AT(l->xi[1], k); yi -= i1 * AT(l->xr[1], k);
        yr += r2 * AT(l->xr[2], k); yi += r2 * AT(l->xi[2], k);
        yr += i2 * AT(l->xi[2], k); yi -= i2 * AT(l->xr[2], k);
        yr += r3 * AT(l->xr[3], k); yi += r3 * AT(l->xi[3], k);
        yr += i3 * AT(l->xi[3], k); yi -= i3 * AT(l->xr[3], k);
        four_t e = yr * yr + 1e-20f;
        e += yi * yi;
        const four_t g = rsqrt4(e);
        yr *= g; yi *= g;
        m1 += e * g; m2 += e;
        for (int a = 0; a < 4; a++) {
            const four_t xr = AT(l->xr[a], k), xi = AT(l->xi[a], k);
            br[a] += xr * yr; br[a] += xi * yi;
            bi[a] += xi * yr; bi[a] -= xr * yi;
        }
        PUT(sr, k) = yr; PUT(si, k) = yi;
    }
    for (int a = 0; a < 4; a++) b[a] = (n4_t){ total(br[a]) / n, total(bi[a]) / n };
    const float s1 = total(m1), s2 = total(m2);
    return s2 > n * 1e-9f ? s1 * s1 / (n * s2) : 0;     /* nothing at all is nobody */
}
/* How much the two waves of the last looks are one, a correlation */
static n4_t alike(const looks_t *l)
{
    four_t r = { 0 }, i = { 0 };
    for (int k = 0; k < l->n; k += 4) {
        const four_t ar = AT(l->sr[0], k), ai = AT(l->si[0], k), br = AT(l->sr[1], k), bi = AT(l->si[1], k);
        r += ar * br; r += ai * bi; i += ai * br; i -= ar * bi;
    }
    return (n4_t){ total(r) / l->n, total(i) / l->n };
}

/* The four antennas' samples, every STEP-th, and their covariance R. The number of looks is a multiple of 4 */
static void gather(looks_t *l, const int8_t *s, int n, int dc, n4_t R[4][4])
{
    const float off = (float)dc * 0.25f;
    int k = n / STEP & ~3;
    if (k > LOOKS) k = LOOKS;
    l->n = k;
    for (int i = 0; i < k; i++) {
        bytes_t b;
        memcpy(&b, s + 8 * STEP * i, sizeof b);
        const eight_t v = __builtin_convertvector(b, eight_t) + off;
        for (int a = 0; a < 4; a++) { l->xr[a][i] = v[2 * a]; l->xi[a][i] = v[2 * a + 1]; }
    }
    for (int a = 0; a < 4; a++) for (int b = 0; b <= a; b++) {
        four_t r = { 0 }, im = { 0 };
        for (int i = 0; i < k; i += 4) {
            const four_t ar = AT(l->xr[a], i), ai = AT(l->xi[a], i), br = AT(l->xr[b], i), bi = AT(l->xi[b], i);
            r += ar * br; r += ai * bi; im += ai * br; im -= ar * bi;
        }
        const float x = total(r) / k, y = total(im) / k;
        R[a][b] = (n4_t){ x, y }; R[b][a] = (n4_t){ x, -y };
    }
}

/* w as mrc4.c's 8-bit weights: y = sum of W x with W = conj(w), sum of |W| at most 254 */
static void to_bytes(const n4_t *w, int8_t W[8])
{
    float v[8], sum = 0, top = 0;
    for (int a = 0; a < 4; a++) { v[2 * a] = w[a].r; v[2 * a + 1] = -w[a].i; }
    for (int j = 0; j < 8; j++) { sum += fabsf(v[j]); if (fabsf(v[j]) > top) top = fabsf(v[j]); }
    if (!(sum > 1e-30f)) { memset(W, 0, 8); W[0] = 127; return; }       /* nothing: 254 / sum has to stay a number */
    const float g = 254 / sum < 127 / top ? 254 / sum : 127 / top;
    for (int j = 0; j < 8; j++) W[j] = (int8_t)lrintf(v[j] * g);
    for (;;) {
        int s = 0, big = 0;
        for (int j = 0; j < 8; j++) { s += abs(W[j]); if (abs(W[j]) > abs(W[big])) big = j; }
        if (s <= 254) break;
        W[big] = (int8_t)(W[big] > 0 ? W[big] - 1 : W[big] + 1);
    }
}

static void forget(null4_cam_t *c) { memset(c, 0, sizeof *c); c->sight = UINT32_MAX; }
static int here(const null4_t *m, int q) { return m->cam[q].seen >= CAMERA; }
/* That camera was not seen for some ms */
static int gone_(const null4_t *m, int q) { return !here(m, q) && m->cam[q].sight > LOSES; }
static int gone(const null4_t *m) { return gone_(m, OURS); }
/* The angle of x + iy, to 1e-5 (Abramowitz and Stegun, 4.4) */
static float angle(float y, float x)
{
    const float ax = fabsf(x), ay = fabsf(y), q = (ay < ax ? ay : ax) / ((ay < ax ? ax : ay) + 1e-30f), z = q * q;
    float a = ((((0.0208351f * z - 0.0851330f) * z + 0.1801410f) * z - 0.3302995f) * z + 0.9998660f) * q;
    if (ay > ax) a = 1.57079633f - a;
    if (x < 0) a = 3.14159265f - a;
    return y < 0 ? -a : a;
}
/* Two samples at once: the four antennas' I are the low bytes and their Q the high ones. Four samples' sums over the antennas, each of which fits 16 bits (mrc4.h) */
typedef int16_t shorts_t __attribute__((vector_size(16), may_alias));
typedef uint16_t ushorts_t __attribute__((vector_size(16), may_alias));
typedef uint32_t fouru_t __attribute__((vector_size(16), may_alias));
typedef int64_t longs_t __attribute__((vector_size(16), may_alias));
static shorts_t low(shorts_t v) { return (shorts_t)((ushorts_t)v << 8) >> 8; }
static four_t sums(shorts_t a, shorts_t b)
{
    const shorts_t t = (shorts_t)__builtin_shufflevector((fouri_t)a, (fouri_t)b, 0, 2, 4, 6) + (shorts_t)__builtin_shufflevector((fouri_t)a, (fouri_t)b, 1, 3, 5, 7);
    return __builtin_convertvector((fouri_t)(t + (shorts_t)((fouru_t)t << 16)) >> 16, four_t);
}
/* The level (frequency, in radians a sample) of what W gives over n samples from s on: mrc4_sum()'s sum, four samples at once, as a line has a dozen short
 * stretches to look at. Up to three samples behind them are read, and do not count */
static float level(const int8_t W[8], const int8_t *s, int n, int dc)
{
    static const fouri_t counts[4] = { { -1, -1, -1, -1 }, { -1, 0, 0, 0 }, { -1, -1, 0, 0 }, { -1, -1, -1, 0 } };
    int64_t w; memcpy(&w, W, sizeof w);
    const shorts_t ww = (shorts_t)(longs_t){ w, w }, wr = low(ww), wi = ww >> 8;
    const int wr_ = W[0] + W[2] + W[4] + W[6], wi_ = W[1] + W[3] + W[5] + W[7], sr = wr_ - wi_, si = wr_ + wi_;
    const float dr = (float)((sr * dc + (sr >= 0 ? 2 : -2)) / 4), di = (float)((si * dc + (si >= 0 ? 2 : -2)) / 4);     /* the samples' bias undone, as there */
    four_t cr = { 0 }, ci = { 0 }, lr = { 0 }, li = { 0 };              /* each sample by the one before it, the first one by nothing */
    for (int k = 0; k < n; k += 4) {
        shorts_t v[2]; memcpy(v, s + 8 * k, sizeof v);
        const shorts_t i0 = low(v[0]), q0 = v[0] >> 8, i1 = low(v[1]), q1 = v[1] >> 8;
        shorts_t r0 = i0 * wr, r1 = i1 * wr, j0 = q0 * wr, j1 = q1 * wr;
        r0 -= q0 * wi; r1 -= q1 * wi; j0 += i0 * wi; j1 += i1 * wi;
        four_t yr = sums(r0, r1) + dr, yi = sums(j0, j1) + di;
        if (k + 4 > n) { yr = (four_t)((fouri_t)yr & counts[n & 3]); yi = (four_t)((fouri_t)yi & counts[n & 3]); }
        const four_t pr = __builtin_shufflevector(lr, yr, 3, 4, 5, 6), pi = __builtin_shufflevector(li, yi, 3, 4, 5, 6);
        cr += yr * pr; cr += yi * pi; ci += yi * pr; ci -= yr * pi;
        lr = yr; li = yi;
    }
    return angle(total(ci), total(cr));
}

/* How far off, in samples, a line of c may be L lines after the last one that told it */
static double vague(const null4_cam_t *c, double L) { return sqrt(fmax(c->v[0] + L * (2 * c->v[1] + L * (c->v[2] + WANDERS * L / 3)), 0)); }
/* Samples from that one's start to pos */
static double since(const null4_cam_t *c, uint32_t pos) { return (int32_t)(pos - c->line0) - c->over; }
/* c's lines are known well enough at pos to tell it by them */
static int known_at(const null4_cam_t *c, uint32_t pos) { return c->sync > 0 && c->line > 900 && c->line < 1100 && vague(c, fabs(since(c, pos)) / c->line) < CLOSE; }
/* Where the first line of c in a piece begins that can be looked at, the *k-th after the one that told it last. The next ones follow a line apart */
static double first_line(const null4_cam_t *c, uint32_t pos, double *k)
{
    const double d = since(c, pos);
    *k = ceil((d + BEFORE) / c->line);
    return *k * c->line - d;
}
/* The k-th line's number in its field, as far as it is known where c's fields begin */
static double number(const null4_cam_t *c, double k)
{
    const double l = c->field > 0 ? fmod(rint(2 * ((int32_t)(c->line0 - c->field0) / c->line)) / 2 + k, c->field) : FIRST;       /* every second field begins in the middle of a line */
    return l < 0 ? l + c->field : l;
}
/* 0: a line with an ordinary sync; 1: one of the field sync's, or near it; 2: one that begins with a long pulse */
static int kind(const null4_cam_t *c, double l) { return l >= FIRST && !(c->field > 0 && l >= c->field - 1) ? 0 : l >= LONGS && l < LONGS + 2 ? 2 : 1; }
/* How badly what W gives fits a sync of c's at sample `at`: 0 as its own does, 1 not at all. The level before the pulse, at its tip and behind it: it falls
 * to the tip and rises by the sync's height; in the field sync, whose pulses are shorter or longer, it falls by that, and stays there in the long ones. Where
 * on the scale says nothing: a camera's levels move with the scene (AC coupling), and carriers are off. `slack`: samples `at` may be off. The height as it
 * is here into *height */
static float misfit(const null4_cam_t *c, const int8_t W[8], const int8_t *s, int at, int dc, int is, int slack, float *height)
{
    /* Blank from -23 to 0 (in the field sync from -72), the tip from there to 72 (35, 415), the porch to 144. The more samples, the less noise */
    const int wide = is == 2 && at >= 60;
    const float tip = level(W, s + 8 * (at + 6 + slack), is == 2 ? 60 - slack : is ? 22 - slack : 58 - 2 * slack, dc), later = is == 2 ? level(W, s + 8 * (at + 66), BEHIND - 74, dc) : tip;
    const float fall = level(W, s + 8 * (at - (wide ? 58 : 20)), wide ? 50 : 14, dc) - (tip + later) / 2;
    float e = 3 * (0.8f - fall / c->sync);
    *height = fall;
    if (e > MISFITS) return 1;                                          /* whatever is behind it: so are most lines in the other one's wave */
    if (!is) *height = level(W, s + 8 * (at + 82 + slack), 50 - 2 * slack, dc) - tip;
    e = fmaxf(fmaxf(2 * fabsf(*height / c->sync - 1), e), 2 * fabsf(later - tip) / c->sync);
    return e > 1 ? 1 : e;
}
/* What misfit() said of a line, with which weights: who is who and is it where it has to be are the same question as long as the names stay */
typedef struct { int8_t W[8]; int at, is, slack; float e, height; } looked_t;
/* A line of c was seen, the k-th after the one that told it last, `off` samples later than it was to be: a Kalman filter of its lines' place and, when they say something of
 * its `clock`, their length */
static void tells(null4_cam_t *c, double k, double off, int clock)
{
    const double a = c->v[0] + k * (2 * c->v[1] + k * (c->v[2] + WANDERS * k / 3)), b = c->v[1] + k * (c->v[2] + WANDERS * k / 2), g = 1 / (a + EDGE * EDGE);
    const double at = c->over + k * c->line + a * g * off, whole = floor(at);
    if (clock) c->line += b * g * off;
    c->v[0] = a * EDGE * EDGE * g; c->v[1] = b * EDGE * EDGE * g; c->v[2] = fmax(c->v[2] + WANDERS * k - b * b * g, 0);
    c->line0 += (uint32_t)(int64_t)whole; c->over = at - whole;
}
/* Camera c in its own wave: is each line where it has to be? 1: its fields begin elsewhere than they did, so it is another camera; 2: they are known now */
static int follow(null4_cam_t *c, const int8_t W[8], const int8_t *s, int n, uint32_t pos, int dc, const looked_t *was, int close)
{
    int news = 0;
    if (!known_at(c, pos)) { c->seen = 0; return 0; }
    double k, done = 0, at = first_line(c, pos, &k); const double line = c->line;
    const int slack = (int)(2 + 1.5 * vague(c, k));
    for (int lines = c->seen == SURELY && c->field > 0 ? 1 : 9; at + BEHIND < n && lines--; at += line, k++) {      /* without a doubt every second one will do */
        const double l = number(c, k - done);
        const int is = kind(c, l), i = (int)lrint(at), known = was->at == i && was->is == is && was->slack == slack && !memcmp(was->W, W, 8);
        float height = was->height;
        const float e = known ? was->e : misfit(c, W, s, i, dc, is, slack, &height);
        if (e > MISFITS) {
            c->seen = c->seen > 2 ? c->seen - 2 : 0;
            /* Two lines that begin with long pulses where none were known: there its fields begin. Where that is known already, they have to be so without a doubt */
            float x; const uint32_t here_ = pos + (uint32_t)i;
            if (!is && c->seen >= FEW && misfit(c, W, s, i, dc, 2, slack, &x) < (c->field > 0 ? FITS / 2 : FITS)) {
                const double from = rint((int32_t)(here_ - c->longs) / line);
                if (from == 1 || from == 2) {
                    news = c->field > 0 ? 1 : 2; c->pulses = c->strikes = 0;
                    c->field = line < A_LINE ? 262.5f : 312.5f; c->field0 = c->longs - (uint32_t)(LONGS * line);
                } else c->longs = here_;
            }
            /* And ordinary ones where they were, some times in a row, though its other lines go on: it is another camera, whose lines are where that one's were */
            if (is == 2 && c->seen >= CAMERA && !close && misfit(c, W, s, i, dc, 0, slack, &x) < FITS && ++c->strikes >= STRIKES) { news = 1; c->field = 0; c->pulses = c->strikes = 0; }
        }
        if (e > FITS) continue;
        if (c->seen < SURELY) c->seen++;
        if (c->seen >= CAMERA) c->sight = 0;
        if (c->seen < FEW) continue;                                    /* some fit in noise as well, now and then, and tell nothing */
        if (is == 2) { c->strikes = 0; c->pulses += c->pulses < SURELY; c->field0 = pos + (uint32_t)(i - (int)lrint(l * line)); }
        /* The line before the first one with a long pulse has none: else the field began a line sooner */
        else if (is && l >= LONGS - 1 && l < LONGS) { float x; if (misfit(c, W, s, i, dc, 2, slack, &x) < FITS) c->field0 -= (uint32_t)lrint(line); }
        if (is) continue;
        /* its two edges, each in the middle of a stretch when it is where it was to be */
        const float off = 8 * (level(W, s + 8 * (i - TIP / 2), TIP, dc) - level(W, s + 8 * (i + 72 - TIP / 2), TIP, dc)) / c->sync;
        const double late = i - at + (off > 8 ? 8 : off < -8 ? -8 : off);
        c->late += ((float)late - c->late) / 16;
        tells(c, k - done, late, fabsf(c->late) < STEPS); done = k;     /* by a longer way or a shorter one they say nothing of its clock */
        c->sync += (height - c->sync) / 32;
    }
    return news;
}
/* A camera that is not known yet, in q's wave: the lowest level of a line is the tip of its sync, and the next one's is a line later. Bursts have none */
static void search(null4_t *m, int q, const int8_t W[8], const int8_t *s, int n, uint32_t pos, int dc)
{
    for (int from = 0; from + 3 * BEHIND < n; from += (int)A_LINE) {
        const int to = from + (int)A_LINE < n - BEHIND ? from + (int)A_LINE : n - BEHIND;
        float low = 9; int at = 0;
        for (int i = from; i < to; i += HOP) { const float v = level(W, s + 8 * i, TIP, dc); if (v < low) { low = v; at = i; } }
        /* What comes 80 samples behind a stretch in the tip is the porch; and how much of what lies between is low says where the tip ends */
        const float fall = level(W, s + 8 * (at + 80), TIP, dc) - low; float in = 0;
        if (fall > FALLS) for (int j = 1; j < 5; j++) { const float x = (level(W, s + 8 * (at + TIP * j), TIP, dc) - low) / fall; in += x < 0 ? 1 : x > 1 ? 0 : 1 - x; }
        at += TIP + (int)(TIP * in) - 72;
        /* A dark bar in a picture has a porch as well, line for line: what comes before a sync is as high as what comes behind it, and between the two lie 72 samples */
        const null4_cam_t like_this = { .sync = fall }; float x;
        const int is = fall > FALLS && at >= BEFORE && at + BEHIND < n && misfit(&like_this, W, s, at, dc, 0, 6, &x) < MISFITS;
        const double ago = (int32_t)(pos - m->tip[q]), next = ceil((ago + from) / A_LINE) * A_LINE - ago;    /* where the next one is to be */
        if (m->tips[q] && is && fmin(fabs(remainder(at + ago, NTSC)), fabs(remainder(at + ago, PAL))) < NEXT) {
            m->tips[q] += 2; m->lines[q] += (int)rint((at + ago) / A_LINE); m->tip[q] = pos + (uint32_t)at; m->fall[q] += (fall - m->fall[q]) / 4;
        } else if (!m->tips[q] || (next + 60 < to && --m->tips[q] <= 0)) { /* not where it had to be; one that could not be looked at does not count */
            m->tips[q] = 2 * is; m->lines[q] = 0; m->tip[q] = m->start[q] = pos + (uint32_t)at; m->fall[q] = fall;
        }
    }
}

/* Is a, whose fields are known, the camera that b was? Its fields go on from b's, and its lines, as far as b's can still be told, or by another way. A field that was seen only once may
 * have begun a line sooner. -1: it may be, but where its lines are says little by now, and how long they are is not known well enough yet */
static int same(const null4_cam_t *a, const null4_cam_t *b)
{
    if (!(b->sync > 0 && a->field > 0 && a->field == b->field)) return 0;
    const double ago = since(b, a->line0) + a->over, L = fabs(ago) / b->line, off = 3 * vague(b, L) + JUMP, once = a->pulses ? 0 : 0.5;
    if (!(off < b->line && fabs(remainder((int32_t)(a->field0 - b->field0) / b->line, b->field) - once) < 1.6 + once + off / b->line && fabs(remainder(ago, b->line)) < off + LATE
        && fabs(a->line - b->line) < 4 * sqrt(a->v[2] + b->v[2] + WANDERS * L) + 0.002)) return 0;
    return off < 4 * JUMP || a->v[2] < SHARP ? 1 : -1;
}
/* A camera leaves its name: it is remembered, as ours or as another pilot's. The one that was ours first goes last, else the one that was gone for the longest time */
static void remember(null4_t *m, const null4_cam_t *c)
{
    int first = 0, at = -1;
    if (!(c->sync > 0 && c->field > 0 && (c->mine || c->beside))) return;
    if (c->asked < 2 && (c->pulses < 2 || !c->asked)) return;           /* its fields went on once at least, or it was known by them; and it is not somebody, perhaps, whose record says more */
    for (int k = 1; k < LEFT; k++) if (m->left[k].mine > m->left[first].mine) first = k;
    for (int k = 0; k < LEFT; k++) {
        const null4_cam_t *const a = &m->left[k];
        if (!(a->sync > 0)) { if (at < 0 || m->left[at].sync > 0) at = k; }
        else if (same(c, a) > 0) { at = k; break; }
        else if (k != first && (at < 0 || (m->left[at].sync > 0 && (int32_t)(a->line0 - m->left[at].line0) < 0))) at = k;
    }
    m->left[at] = *c;
}
/* The fields of the camera in q's name are known now: is it one that was here before, or the one that has the other name (what is left of a strong transmitter, or an echo)? Then it
 * is what that is. Of two records the last one counts. As long as it may be somebody whose lines cannot be told yet, nothing is said */
static void recall(null4_t *m, int q)
{
    null4_cam_t *const c = &m->cam[q], *const other = &m->cam[!q]; const null4_cam_t *was = NULL;
    for (int k = -1; k < LEFT; k++) {
        const null4_cam_t *const a = k < 0 ? other : &m->left[k]; const int is = same(c, a);
        if (is < 0) { c->asked = 0; return; }                           /* asked again, soon */
        if (is && (!was || (int32_t)(a->line0 - was->line0) > 0)) was = a;
    }
    if (!was) return;
    c->mine = was->mine; c->beside = was->beside ? 2 : 0; c->asked = 2;
    if (q == OURS && c->beside && other->beside == 1) other->beside = 0;        /* who is beside another pilot's is not another pilot's for that */
    if (here(m, q)) for (int k = 0; k < LEFT; k++) if (same(c, &m->left[k]) > 0) forget(&m->left[k]);       /* else it may go again before its fields went on, and nobody would know it */
    if (!here(m, !q) && same(c, other) > 0) { forget(other); m->apart = 0; }
}
/* Nobody has ours' name any more: who was ours first is what is waited for, as its lines may go on */
static void await(null4_t *m)
{
    int at = 0;
    for (int k = 1; k < LEFT; k++) if (m->left[k].mine > m->left[at].mine) at = k;
    if (m->left[at].mine) { m->cam[OURS] = m->left[at]; m->cam[OURS].seen = 0; m->apart = 0; }
}

/* A camera has been found in q's wave */
static void comes(null4_t *m, int q)
{
    const double way = (int32_t)(m->tip[q] - m->start[q]), line = way / fmax(m->lines[q], 1), usual = fabs(line - NTSC) < fabs(line - PAL) ? NTSC : PAL;
    const null4_cam_t is_new = { .line0 = m->tip[q], .line = usual, .v = { EDGE * EDGE, 0, fabs(line - usual) < 0.8 ? CLOCKS * CLOCKS : 0.1 }, .sync = m->fall[q], .seen = CAMERA * 3 / 2 };
    null4_cam_t *const c = &m->cam[q];
    const double ago = since(c, m->tip[q]), off = c->sync > 0 ? vague(c, fabs(ago) / c->line) : 1e9;
    if (off < 2 * JUMP && fabs(remainder(ago, c->line)) < JUMP + 3 * off && fabs(c->line - usual) < 1) {        /* it is back, as it seems; its field syncs will tell */
        if (!(c->field > 0)) c->mine = c->beside = 0;
        remember(m, c);
        c->line0 = is_new.line0; c->over = c->late = 0; c->v[0] = is_new.v[0]; c->v[1] = 0; c->sync = is_new.sync; c->seen = is_new.seen; c->sight = 0; c->pulses = m->tips[q] = 0;
        return;
    }
    /* Another pilot's lines in ours' wave, and not in its own: that is the other one, whose name it gets when the waves are turned */
    const null4_cam_t *const other = &m->cam[THEIRS];
    if (q == OURS && other->beside && !here(m, THEIRS) && known_at(other, m->tip[q]) && fabs(remainder(since(other, m->tip[q]), other->line)) < JUMP && fabs(other->line - usual) < 1) { m->tips[q] = 0; return; }
    /* Alone it is ours, in whose name ever it was found; and who was ours before may come back, or is just coming: some of its lines are seen */
    const int only = q == OURS ? !here(m, THEIRS) : gone(m) && m->cam[OURS].seen < FEW;
    /* Not yet: ours may be in a fade, and somebody else in its name for the time being; all the more with another one there, as then that is a third one */
    if ((q == OURS && !gone(m)) || (here(m, !q) && c->mine && c->sight < KEEPS)) return;
    m->tips[q] = 0;
    null4_cam_t *const to = &m->cam[only ? OURS : q];
    remember(m, to); *to = is_new; m->apart = 0;
    if (to == &m->cam[OURS] && m->cam[THEIRS].beside) m->cam[THEIRS].beside = 2;       /* the one that it was beside is gone */
    if (only || q == THEIRS) { m->held = 0; m->both = 0; }
    if (only && q == THEIRS) { remember(m, c); forget(c); }             /* that name is free */
}

/* The line syncs of the two fall together, but for so many samples */
static int near_by(const null4_t *m, double less)
{
    const null4_cam_t *const a = &m->cam[OURS], *const b = &m->cam[THEIRS];
    return a->sync > 0 && b->sync > 0 && fabs(a->line - b->line) < 1 && fabs(remainder(since(a, b->line0) + b->over, a->line)) < less;
}
/* Their field syncs do, too, as an echo's: 1; -1: they do not; 0: that is not known */
static int one(const null4_t *m)
{
    const null4_cam_t *const a = &m->cam[OURS], *const b = &m->cam[THEIRS];
    if (m->apart || !near_by(m, ECHO)) return -1;
    if (!(a->field > 0 && b->field > 0)) return 0;
    const double lines = fabs(remainder((int32_t)(a->field0 - b->field0) / a->line, a->field));
    if (lines >= FIRST) return -1;
    if (lines < 2.5) return a->pulses > 1 && b->pulses > 1;             /* one field sync alone may have been the other one's in this wave */
    return (a->pulses > YOUNG || a->asked > 1) && (b->pulses > YOUNG || b->asked > 1) ? -1 : 0;        /* a new echo's may seem to begin some lines too late: in a field sync the two are hardly two waves */
}
/* The camera in the other one's name is ours as well, as far as is known: its fields begin with ours', or it was found to be ours before and nothing says that they are two */
static int ours_too(const null4_t *m) { const int is = one(m); return is > 0 || (!is && m->cam[THEIRS].asked > 1 && m->cam[THEIRS].mine); }
/* Who is who, by the lines of both cameras in this piece: 1: the two waves have each other's names; -1: they have not; 0: they do not say */
static int lines_say(null4_t *m, int8_t W[2][8], const int h[2], const int8_t *s, int n, uint32_t pos, int dc, looked_t was[2])
{
    int say = 0;
    const int close = near_by(m, 4 * JUMP);
    for (int c = OURS; c <= THEIRS; c++) {
        const null4_cam_t *const cam = &m->cam[c], *const other = &m->cam[!c];
        /* One that is not seen now runs past the other's lines: it says nothing while the other one is */
        if (!known_at(cam, pos) || (close && !(cam->field > 0)) || (!here(m, c) && here(m, !c))) continue;
        double k, at = first_line(cam, pos, &k); const int slack = (int)(2 + 1.5 * vague(cam, k));
        for (int lines = m->votes < 0 ? 1 : 9; at + BEHIND < n && lines; at += cam->line, k++) {
            const int i = (int)lrint(at), is = kind(cam, number(cam, k)); float x;
            /* Where both have the same pulse, only one that is broken for a moment does not fit its own: only the field sync of one of the two tells them apart then */
            if (close && (is == 1 || is == kind(other, number(other, rint((since(other, pos) + at) / other->line))) || (!is && !(h[OURS] && h[THEIRS])))) continue;
            lines--;
            const float others = h[!c] ? misfit(cam, W[!c], s, i, dc, is, slack, &x) : 1, own = h[c] ? misfit(cam, W[c], s, i, dc, is, slack, &x) : 1;
            if (h[c] && !was[c].at) { was[c] = (looked_t){ .at = i, .is = is, .slack = slack, .e = own, .height = x }; memcpy(was[c].W, W[c], 8); }     /* the first one */
            say += others < FITS && own > MISFITS ? 1 : own < FITS && others > MISFITS ? -1 : 0;
        }
    }
    if (say > 0) m->votes = m->votes > 0 ? m->votes + say : say;
    else if (say < 0) m->votes = -1;
    if (m->votes >= VOTES) { m->votes = 0; return 1; }
    return say < 0 ? -1 : 0;
}

/* Lines of c in this piece that are in what W gives, less those that are not */
static int fits(const null4_cam_t *c, const int8_t W[8], const int8_t *s, int n, uint32_t pos, int dc)
{
    if (!known_at(c, pos)) return 0;
    int say = 0; double k, at = first_line(c, pos, &k); const int slack = (int)(2 + 1.5 * vague(c, k));
    for (; at + BEHIND < n; at += c->line, k++) {
        float x; const float e = misfit(c, W, s, (int)lrint(at), dc, kind(c, number(c, k)), slack, &x);
        say += e < FITS ? 1 : e > MISFITS ? -1 : 0;
    }
    return say;
}
/* Who else is there, beside the two at p and q? Its place into b, its weights into w; returns how clear it is. l's first wave is lost */
static float beside(looks_t *l, n4_t R[4][4], const chol_t *all, const n4_t *p, const n4_t *q, n4_t *b, n4_t *w)
{
    n4_t E[4][4], o[4]; float f = 0;
    const n4_t d = dot(p, q); const float g = 1 / (power(p) + 1e-12f);
    for (int a = 0; a < 4; a++) o[a] = (n4_t){ q[a].r - g * (d.r * p[a].r - d.i * p[a].i), q[a].i - g * (d.r * p[a].i + d.i * p[a].r) };
    without(E, R, p);
    if (!stands_out(E, o, w, BESIDE * power(q))) return 0;
    for (int t = 0; t <= TURNS; t++) { f = look(l, w, 0, b); solve(all, b, w); }
    return f;
}

/* Weights for a transmitter that is not clear in these samples: they say too little of it to null all else by them. Who else is there is nulled: q, and x (NULL: nobody) */
static void faint(chol_t *c, float mean, const n4_t *p, const n4_t *q, const n4_t *x, n4_t *w)
{
    n4_t C[4][4]; const n4_t *const o[2] = { q, x };
    memset(C, 0, sizeof C);
    for (int k = 0; k < 2; k++) if (o[k]) for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) {
        C[i][j].r += o[k][i].r * o[k][j].r + o[k][i].i * o[k][j].i; C[i][j].i += o[k][i].i * o[k][j].r - o[k][i].r * o[k][j].i;
    }
    chol(c, C, LOAD_OLD * mean);
    solve(c, p, w);
}

void null4_reset(null4_t *m) { memset(m, 0, sizeof *m); m->W[0] = 127; forget(&m->cam[OURS]); forget(&m->cam[THEIRS]); }

/* One transmitter is there, of two that are known, at place p: 1 when it is the other one. Who was silent only for a moment is back sooner than who has been
 * gone for long, all the more when it is known to be no burst; when that says nothing, the one whose place it is nearer to */
static int whose(const null4_t *m, const n4_t *p)
{
    if (one(m) > 0) return 0;                                           /* two ways of one camera, and one of them is left: ours */
    if (less(m->silent[0], here(m, 1) ? MOMENT : 8 * MOMENT) / 8 > m->silent[1]) return 1;
    if (less(m->silent[1], here(m, 0) ? MOMENT : 8 * MOMENT) / 8 > m->silent[0]) return 0;
    return near(p, m->p[1]) > near(p, m->p[0]);
}

void null4_weights(null4_t *m, const int8_t *s, int n, uint32_t pos, int dc, null4_log_t *log)
{
    if (n < LEAST) return;
    looks_t l; n4_t R[4][4];
    for (int k = OURS; k <= THEIRS; k++) {                              /* before the positions come round again, in 280 s */
        null4_cam_t *const c = &m->cam[k];
        const int32_t ago = (int32_t)(pos - c->line0), field = (int32_t)(pos - c->field0);
        if (c->sync > 0 && (ago > STALE || ago < -STALE)) { remember(m, c); forget(c); if (k == THEIRS) m->held = 0; }
        if (field > STALE || field < -STALE) c->field = 0;
    }
    for (int k = 0; k < LEFT; k++) {
        null4_cam_t *const c = &m->left[k]; const int32_t ago = (int32_t)(pos - c->line0);
        if (c->sync > 0 && (ago > RECALLS || ago < -RECALLS)) forget(c);
        c->sight = more(c->sight, n); if (c->mine) c->mine = more(c->mine, n);
    }
    gather(&l, s, n, dc, R);
    for (int a = 0; a < 4; a++) m->ant[a] = R[a][a].r * 512;
    const float mean = (R[0][0].r + R[1][1].r + R[2][2].r + R[3][3].r) * 0.25f + 1e-6f;
    const n4_t *const was0 = m->p[0], *const was1 = m->p[1];
    const int known = m->known;
    n4_t p[2][4], w[2][4], b[2][4], u[4];       /* places; weights; what a look found; a place found anew */
    float flat[2] = { 0, 0 };                   /* look()'s answers */
    int two = known > 1, found[2] = { !known, 0 };      /* found: the place is from this piece alone */
    int alone = 0;                              /* nothing stands out beside ours */
    chol_t old, all;
    chol(&old, R, LOAD_OLD * mean); chol(&all, R, LOAD * mean);
    if (known) copy(p[0], was0); else strongest(R, p[0]);
    copy(p[1], was1);
    solve(&old, p[0], w[0]);
    if (two) solve(&old, p[1], w[1]);

    float before = 0;
    for (int t = 0, turns = !known ? TURNS_NEW : two ? TURNS : TURNS_ONE; ; t++) {
        flat[0] = look(&l, w[0], 0, b[0]);
        if (!t && known && flat[0] <= HEARD) {  /* its place is a little off, and it was nulled itself: with nothing nulled */
            const float f = look(&l, was0, 0, b[0]);
            if (f > flat[0]) flat[0] = f; else look(&l, w[0], 0, b[0]);
        }
        flat[1] = two ? look(&l, w[1], 1, b[1]) : 0;
        if (!two) copy(p[0], b[0]);
        else {
            const n4_t c = alike(&l);
            const float cc = c.r * c.r + c.i * c.i;
            if (cc > SAME) {
                /* One transmitter in both. The one that was looking anew has found the one that is known; else whose() */
                const int q = found[0] != found[1] ? found[0] : known > 1 && whose(m, b[0]);
                copy(p[q], b[q]); flat[!q] = 0;
                if (known > !q) { copy(p[!q], m->p[!q]); copy(b[!q], p[!q]); } else two = 0;
            } else {                            /* each place without what the other wave has of this one by chance */
                const float d = 1 / (1 - cc);
                for (int a = 0; a < 4; a++) {
                    const n4_t x = b[0][a], y = b[1][a];
                    p[0][a] = (n4_t){ (x.r - (c.r * y.r + c.i * y.i)) * d, (x.i - (c.r * y.i - c.i * y.r)) * d };
                    p[1][a] = (n4_t){ (y.r - (c.r * x.r - c.i * x.i)) * d, (y.i - (c.r * x.i + c.i * x.r)) * d };
                }
            }
        }
        solve(&all, b[0], w[0]);                /* the least squares fit of each wave by the four antennas */
        if (two) solve(&all, b[1], w[1]);
        if (t + 1 >= turns || (flat[0] > CLEAR && flat[0] < before + ENOUGH && flat[1] > CLEAR)) break;       /* a turn that brought nothing more is the last */
        before = flat[0];
        const int h0 = flat[0] > HEARD, h1 = flat[1] > HEARD;
        int q = -1;
        if (!h0 && !found[0]) {
            /* Ours is not where it was. Who stands out besides the other one is ours, elsewhere; with both silent, one of the two */
            if (stands_out(R, h1 ? p[1] : NULL, u, h1 ? BESIDE * power(p[1]) : 0)) q = two && !h1 && !found[1] && whose(m, u);
        } else if (h0 && !h1 && !found[1]) {
            if (stands_out(R, p[0], u, BESIDE * power(p[0]))) q = two = 1; else alone = 1;
        }
        if (q >= 0) { copy(p[q], u); copy(w[q], u); found[q] = 1; if (turns < 5) turns = turns < TURNS ? TURNS + 1 : turns + 1; }
    }

    /* Who is who: by the lines; and by where they were a moment ago when those do not say it. `turn`: 1: the two waves have each other's names; 2: the one who
     * was called the other one is ours */
    int h[2] = { flat[0] > HEARD, two && flat[1] > HEARD }, turn = 0;
    int ours = 0, third = 0; n4_t x[4];         /* ours was found by its lines; a third one is at x */
    int8_t W[2][8]; for (int q = 0; q < 2; q++) if (h[q]) to_bytes(w[q], W[q]);
    looked_t looked[2] = { 0 };
    const int say = known && (h[0] || h[1]) ? lines_say(m, W, h, s, n, pos, dc, looked) : 0;
    if (say > 0 && !(h[0] && !h[1] && one(m) > 0)) turn = 1;           /* of two ways of one camera only one is heard, the other one's: it is ours all the same (as whose() says) */
    else if (say < 0) ;
    /* Ours was there a moment ago and the other one was not, and only what stands in the other's name is there now, in ours' place: that is ours */
    else if (known && h[1] && !h[0] && !m->silent[0] && m->silent[1] && like(p[1], was0) > SURE && (known < 2 || like(p[1], was0) > like(p[1], was1))) turn = 1;
    /* When the other one alone is heard, the lines say it, and with ours silent for longer nobody does: it stays the other one */
    else if (known && two && (h[0] || (h[1] && !(m->cam[OURS].sync > 0) && m->silent[0] < MISSED))) {
        const float keep = (h[0] ? near(p[0], was0) : 0) + (h[1] && known > 1 ? near(p[1], was1) : 0);
        const float change = (h[1] ? near(p[1], was0) : 0) + (h[0] && known > 1 ? near(p[0], was1) : 0);
        if (known > 1 && h[0] && !h[1] ? whose(m, p[0]) : change > keep) {
            swap(p[0], p[1]); swap(w[0], w[1]); swapf(&flat[0], &flat[1]); swapi(&found[0], &found[1]); swapi(&h[0], &h[1]);
            if (!h[0]) copy(p[0], was0);
            if (!h[1]) { if (known > 1) copy(p[1], was1); else two = 0; }
        }
    }
    /* With a third transmitter on the channel ours may be in neither wave. Who has not the lines of ours is not ours while those are known: ours is looked for beside the two,
     * by its lines. When these samples do not show it, it stays for a moment where it was, and the third one is nulled as well */
    const null4_cam_t *const own = &m->cam[OURS];
    if (two && known && h[0]) to_bytes(w[0], W[0]);
    const int its = two && known && h[0] && !turn ? fits(own, W[0], s, n, pos, dc) : 0;
    if (two && known && h[1] && !turn && known_at(own, pos) && (h[0] ? its < 0 : m->silent[0] < MOMENT)) {
        n4_t v[4]; int8_t V[8]; int is = 0;
        const float f = beside(&l, R, &all, h[0] ? p[0] : was0, p[1], u, v);
        if (f > HEARD) { to_bytes(v, V); is = fits(own, V, s, n, pos, dc); }
        if (is > 0) { copy(p[0], u); copy(w[0], v); flat[0] = f; found[0] = h[0] = ours = 1; }
        else if (h[0] && m->silent[0] < MOMENT && near(p[0], was0) < ELSEWHERE) { copy(x, p[0]); third = 1; copy(p[0], was0); flat[0] = 0; h[0] = 0; }
        else if (!h[0] && is < 0) { copy(x, u); third = 1; }
    }
    /* No transmitter goes that far in a moment: what is heard in ours' name is another one */
    if (two && known && h[0] && !turn && !ours && its <= 0 && m->silent[0] < MOMENT && like(p[0], was0) < FAR) { copy(p[0], was0); flat[0] = 0; h[0] = 0; }
    /* At the start: ours is the only one that is clear, or the stronger one, as without all this */
    if (m->sure < BEGINS && h[1] && !turn && here(m, OURS) == here(m, THEIRS)) {
        if (h[0]) {
            const float e = power(p[1]) > power(p[0]) ? 1 : -1, g = here(m, OURS) ? 0.02f : 0.1f;
            m->edge = known ? m->edge + g * (e - m->edge) : e;
        }
        if (h[0] ? m->edge > 0.5f : !here(m, OURS)) { turn = 2; m->edge = -1; }
    }
    /* Do no harm: as long as two cameras were not seen at once, whoever has one is ours; and of its two ways the much louder one is, as long as that wave has its lines and is not
     * somebody else's by now. So is who is heard alone for some time, camera or not */
    m->stays = h[1] && !h[0] && !(m->cam[THEIRS].beside && m->cam[THEIRS].sight < LOSES) ? more(m->stays, n) : less(m->stays, h[0] ? 2 * n : n / 4);
    if (!turn && known && (h[1] || (m->alone && h[0]))) {
        const int maybe = !m->cam[THEIRS].beside && here(m, THEIRS);
        int louder = maybe && h[1] && power(p[1]) > LOUDER * power(p[0]) && ours_too(m);
        if (louder) { to_bytes(w[1], W[1]); louder = fits(&m->cam[THEIRS], W[1], s, n, pos, dc) > 0; }
        if (m->wrong || louder || (maybe && gone(m))) turn = 2;
        else if (h[1] && m->stays > STAYS) turn = 1;
    }
    if (turn) {
        if (log && m->sure >= BEGINS) log->turned++;
        swap(p[0], p[1]); swap(w[0], w[1]); swapf(&flat[0], &flat[1]); swapi(&h[0], &h[1]);
        found[0] = found[1] = 1;
        /* It was so for longer when ours is now where the other one was */
        const int long_ = known > 1 ? like(p[0], was1) > like(p[0], was0) : h[1];
        if (long_ || turn > 1) {
            swapu(&m->silent[0], &m->silent[1]); swapu(&m->again[0], &m->again[1]);
            swapi(&m->tips[0], &m->tips[1]); swapi(&m->lines[0], &m->lines[1]); swapu(&m->tip[0], &m->tip[1]); swapu(&m->start[0], &m->start[1]); swapf(&m->fall[0], &m->fall[1]);
        }
        if (turn > 1) { const null4_cam_t c = m->cam[OURS]; m->cam[OURS] = m->cam[THEIRS]; m->cam[THEIRS] = c;
            m->cam[OURS].beside = 0;
            if (m->alone) await(m);
            if (m->wrong || m->held) { if (!m->cam[THEIRS].beside) m->cam[THEIRS].beside = m->cam[THEIRS].sync > 0; m->cam[THEIRS].mine = 0; }
            if (m->alone) m->without = SHOW + 1;
        }
        if (h[1]) two = 1;
        else if (known > 1) { copy(p[1], long_ ? was0 : was1); if (near(p[0], p[1]) > ELSEWHERE) two = 0; }        /* only one is heard, and both places are its */
        else two = 0;
        m->stays = 0; m->wrong = m->alone = 0;
    }

    if (!two && known && !h[0]) {
        /* Nobody else there: the strongest direction is ours, clear or not, turned as it was. Slowly, as it may be weak */
        strongest(R, u);
        const n4_t d = dot(u, was0); const float e = d.r * d.r + d.i * d.i, g = 1 / sqrtf(e + 1e-12f);
        for (int a = 0; a < 4; a++) p[0][a] = e > 1e-12f ? (n4_t){ (u[a].r * d.r - u[a].i * d.i) * g, (u[a].r * d.i + u[a].i * d.r) * g } : u[a];
        const float f = look(&l, p[0], 0, b[0]);
        if (f + 0.02f >= flat[0]) flat[0] = f; else copy(p[0], was0);
        h[0] = flat[0] > HEARD;
        if (h[0]) solve(&all, b[0], w[0]); else part(p[0], was0, SLOW);
    } else for (int q = 0; q <= two; q++) if (known > q && !(found[q] && h[q])) {
        /* A look moves a place as far as it was clear: who is silent for a moment, or in a fade, stays where it was, and what is half clear
         * and more like the other one's is the other one */
        const float g = !h[q] && (m->silent[q] > MOMENT || (known > 1 && like(p[q], m->p[!q]) > like(p[q], m->p[q]))) ? 0 : (flat[q] - NOISE) / (CLEAR - NOISE);
        part(p[q], m->p[q], g < 0 ? 0 : g > 1 ? 1 : g);
    }

    for (int q = 0; q < 2; q++) {
        null4_cam_t *const c = &m->cam[q];
        c->sight = more(c->sight, n);
        /* After some silence a piece that sounds like a transmitter is noise more often than one, but with the right lines: AGAIN in a row are not. While ours is gone (none of its lines
         * was seen), what comes, in whose name ever, has to have a camera */
        const int away = m->cam[OURS].sync > 0 ? m->cam[OURS].sight > MISSED : m->silent[0] > MISSED && m->silent[q] > MISSED;
        m->again[q] = h[q] ? more(m->again[q], n) : 0;
        if (c->sight > LOSES && (c->pulses || c->asked)) { remember(m, c); c->pulses = c->strikes = c->asked = 0; }     /* whoever has its lines next has to show its fields again */
        /* A camera that is known is looked for where it was as well, though there is hardly more than noise: its lines are seen in what no longer sounds like a transmitter */
        const int weak = !h[q] && known > q && (known < 2 || near(p[q], p[!q]) < ELSEWHERE);
        if (weak) faint(&old, mean, p[q], h[!q] ? p[!q] : NULL, q == OURS && third ? x : NULL, w[q]);
        if (h[q] || weak) {
            to_bytes(w[q], W[q]);
            const null4_cam_t before_ = *c;
            const int news = follow(c, W[q], s, n, pos, dc, &looked[q], near_by(m, 4 * JUMP));
            if (news == 1) {                    /* another camera has its name now; the one that had it may be the one in the other name */
                if (here(m, !q) && same(&m->cam[!q], &before_) > 0) { m->cam[!q].mine = before_.mine; m->cam[!q].beside = before_.beside; } else remember(m, &before_);
                if (q == OURS && m->cam[THEIRS].beside) m->cam[THEIRS].beside = 2;
                c->mine = c->beside = m->apart = 0; c->v[0] = EDGE * EDGE; c->v[1] = 0; c->v[2] = CLOCKS * CLOCKS; if (q == THEIRS) { m->held = 0; m->both = 0; } }      /* nor is its clock the one that was known */
            if (news) c->asked = 0;
            /* Once its clock is its own; and if it was nobody then, again some fields later: the first long pulse can be missed, and its fields seem to begin a line or two too late then */
            if (c->field > 0 && (c->asked ? c->asked == 1 && c->pulses > YOUNG : news == 2 || c->pulses)) { c->asked++; recall(m, q); }
            if (here(m, q)) m->tips[q] = 0; else search(m, q, W[q], s, n, pos, dc);
            if (m->tips[q] >= 2 * CAMERA) comes(m, q);
        } else { c->seen = c->seen > 4 ? c->seen - 4 : 0; m->tips[q] -= m->tips[q] > 0; }
        if ((weak && here(m, q)) || (h[q] && (say || (away ? here(m, q) : m->silent[q] <= MOMENT || m->again[q] >= AGAIN)))) m->silent[q] = 0; else m->silent[q] = more(m->silent[q], n);
        m->heard[q] = h[q];
    }
    if (here(m, OURS)) m->sure = more(m->sure, n);
    for (int q = 0; q < 2; q++) if (!m->cam[q].beside && (m->cam[q].mine || (q == OURS && m->sure >= BEGINS && here(m, OURS)))) m->cam[q].mine = more(m->cam[q].mine, n);
    /* The proof that there are two: both have a camera, at once and for some ms, and the two are not one. It is about the one in the other one's name, and
     * ends with it: when it is not seen for some ms, whoever is seen next may be anybody; or when the two turn out to be one */
    const int path = one(m), both = h[0] && h[1] && here(m, OURS) && here(m, THEIRS);
    if (path < 0 && both && !m->held && (m->both = more(m->both, n)) > TWO) m->held = 1;
    if (m->held && both && !near_by(m, ECHO)) m->apart = 1;
    if (path > 0 && both && !m->cam[OURS].beside) m->cam[THEIRS].beside = 0;
    if ((path > 0 && both) || m->cam[THEIRS].sight > LOSES) { m->held = 0; m->both = 0; }
    /* Who was ours first is ours, when it is that camera without a doubt: by the place of its lines and of its field syncs */
    m->alone = here(m, OURS) && m->cam[OURS].beside && gone_(m, THEIRS);
    m->wrong = m->alone || (both && path < 0 && ((m->cam[OURS].beside && !m->cam[THEIRS].beside) || (!m->cam[THEIRS].beside && m->cam[THEIRS].mine > m->cam[OURS].mine && m->cam[THEIRS].field > 0)));
    /* Who is seen beside ours is another pilot's, whatever it was while ours was away; and ours is one that has shown its fields */
    if (m->held && both && path < 0 && !m->wrong && !m->cam[OURS].beside && m->cam[OURS].asked) { m->cam[THEIRS].mine = 0; if (!m->cam[THEIRS].beside) m->cam[THEIRS].beside = 1; }
    if (two && m->silent[1] > GONE) two = 0;
    /* The other one's picture until ours is there again: until its lines are seen, or anybody's with a camera. It is held back for a quarter of a second only while it
     * was followed without a gap since it was seen beside ours */
    const uint32_t wait = m->held ? SHOW : MOMENT;
    if (!m->cam[OURS].beside && (here(m, OURS) || (h[0] && m->cam[OURS].sight < MISSED))) m->without = less(m->without, 2 * n);       /* who is there only now and then does not cut the other one's picture each time */
    else if (m->without < wait + MOMENT) m->without += (uint32_t)n;
    else m->without = wait + MOMENT;
    /* Two ways of one camera, as far as is known: whichever is clear, at once */
    m->shown = path >= 0 && !m->held && !h[0] && h[1] ? m->cam[THEIRS].seen > 0 : here(m, THEIRS) && m->without > wait;
    if (m->shown) copy(w[0], w[1]);
    else if (h[0] && alone && !h[1]) copy(w[0], p[0]);
    else if (h[0] && (!h[1] || (!turn && !m->held && here(m, THEIRS) && near_by(m, ECHO)))) {
        /* What stands out beside ours is no transmitter, or has our lines: noise or an echo, which is better nulled; or what receivers unlike each other make of
         * ours, which is not. By strength when that is about as clear */
        if (look(&l, p[0], 0, u) > flat[0] - ALIKE) copy(w[0], p[0]);
    }
    else if (!h[0]) faint(&old, mean, p[0], h[1] ? p[1] : NULL, third ? x : NULL, w[0]);
    to_bytes(w[0], m->W);
    if (log) {
        log->pieces++; log->silent += !h[0]; log->shown += (unsigned)null4_other(m);
        if (h[0] && h[1]) { log->with++; log->level += 10 * log10f((power(p[1]) + 1e-9f) / (power(p[0]) + 1e-9f)); }
    }
    memcpy(m->p, p, sizeof p);
    m->known = 1 + two;
}

void null4_gap(null4_t *m, uint32_t lost)
{
    const int k = lost > INT32_MAX ? INT32_MAX : (int)lost;
    for (int q = 0; q < 2; q++) { m->silent[q] = more(m->silent[q], k); m->cam[q].sight = more(m->cam[q].sight, k); }
    m->without = more(m->without, k);
    if (lost > MOMENT) for (int q = 0; q < 2; q++) { m->again[q] = m->stays = 0; m->tips[q] = m->cam[q].seen = 0; }        /* who was there before says nothing any more */
    if (lost > LOSES) { m->held = m->wrong = m->alone = 0; m->both = 0; }
}

void null4_iq(null4_t *m, const int8_t *s, int n, uint32_t pos, int dc, int16_t *yi, int16_t *yq, null4_log_t *log)
{
    for (int at = 0, k; at < n; at += k) {
        k = n - at < PIECE * 3 / 2 ? n - at : PIECE;
        null4_weights(m, s + 8 * at, k, pos + (uint32_t)at, dc, log);
        mrc4_sum(s + 8 * at, k, m->W, dc, yi + at, yq + at);
    }
}
