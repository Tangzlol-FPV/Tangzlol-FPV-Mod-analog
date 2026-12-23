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
#define BESIDE    0.01f         /* and beside ours has that share of its power at least; */
#define BACK      0.02f         /* ours, come back beside the other one, that of the other's */
#define FAR       0.4f          /* like() under which a place is not the one of a moment ago */
#define SURE      0.6f
#define SLOW      0.4f          /* a weak signal's place goes this far a piece */
#define LOAD      0.003f        /* what is added to the four antennas' own power before it is inverted, a share of it; */
#define LOAD_OLD  0.02f         /* more with a place of a moment ago, which would be nulled itself for the little it is off */
#define RATE      15360000u
#define MOMENT    (RATE * 3 / 1000)     /* no transmitter goes FAR in that time */
#define AGAIN     5000          /* three pieces */
#define LONGER    (RATE / 125)          /* 8 ms: for that long somebody has to be there beside ours who has a sync where ours has */
#define STAYS     (RATE / 50)           /* who is heard alone for so long, all in all, and is not known to be another one, is ours */
#define GONE      (RATE / 5)            /* the other one's place is forgotten after that much silence */
#define SHOW      RATE                  /* and it is shown after that much of ours */
#define OFF       1.0           /* samples the decoder tells a line's place off, */
#define UNSURE    4e-6          /* and at first the share its length is off */
#define WANDERS   8e-13         /* a camera's line length wanders: samples^2 a line. Measured on the recording: 1.7 samples after 2.5 s, 18 after 10 s; twice that here */
#define CLOSE     6.0           /* samples within which the lines must be known to say who is who: for 3 s after ours was last seen */
#define STALE     (10 * (int32_t)RATE)  /* then they are forgotten */
#define PROVEN    3             /* fields that go on from each other, before the lines count */
#define LOST      (RATE / 8)            /* our camera's lines are nowhere to be found for that long: some fields */
#define DOUBT     (RATE / 3)            /* at most, for the decoder to say whether the one that is tried is ours */
#define STRANGE   4             /* and so many of another camera, with ours not known by its lines any more, until the other one is tried */
#define JUMP      8             /* samples a line may be off where it is expected, besides what is not known better */
#define MISSED    (RATE / 50)   /* who is not heard for that long may be gone */
#define DEAF      30            /* fields for the decoder to find ours again after the other one's picture */
#define FIRST     9             /* the first line of a field with an ordinary sync, */
#define LAST      3             /* and so many before its end none has */
#define BEFORE    34            /* samples before a line's start that are looked at, */
#define LONG      62            /* and in one go */
#define FITS      0.35f         /* misfit() under which a line is our camera's, */
#define MISFITS   0.7f          /* and over which it is not */
#define VOTES     2             /* so many lines in a row for the other one turn them */
#define FEW       8             /* and so many are enough for one who is heard alone and is not known to be another one */
#define A_LINE    979.6         /* samples: 976.2 (NTSC) or 983.0 (PAL) */
#define TIP       16            /* a sync's tip, 72 samples, is looked for in so many, */
#define HOP       48            /* every so many: one of them is wholly in it */
#define NEXT      56            /* the next line's tip is there, give or take so many samples */
#define CAMERA    24            /* so many lines whose tips follow each other are a camera's, and no burst's; */
#define SURELY    48            /* more are not counted: a field sync takes up to 18 off */
#define SEEN      3             /* so many more that fitted than did not, lately: a camera's lines are seen. One alone fits in noise as well */
enum { OURS, NOW, THEIRS };     /* null4_t's cam */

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

/* How far off, in samples, a line of c may be L lines after the last field that told it */
static double vague(const null4_cam_t *c, double L) { return sqrt(c->v[0] + L * (2 * c->v[1] + L * (c->v[2] + WANDERS * L / 3))); }

/* The level (frequency, in radians a sample) of what W gives over n samples from s on */
static float level(const int8_t W[8], const int8_t *s, int n, int dc)
{
    int16_t yr[LONG], yi[LONG];
    float cr = 0, ci = 0;
    mrc4_sum(s, n, W, dc, yr, yi);
    for (int k = 1; k < n; k++) {
        const float ar = yr[k], ai = yi[k], br = yr[k - 1], bi = yi[k - 1];
        cr += ar * br + ai * bi; ci += ai * br - ar * bi;
    }
    return atan2f(ci, cr);
}
/* Are there lines in what w gives, any camera's? The lowest level of a line is the tip of its sync, and the next one's is a line later. Bursts have none */
static int tips(int so_far, uint32_t *tip, const n4_t *w, const int8_t *s, int n, uint32_t pos, int dc)
{
    int8_t W[8]; to_bytes(w, W);
    for (int at = 0; at + (int)A_LINE < n; at += (int)A_LINE) {          /* two in a piece, as the radio's frames are cut */
        float low = 9; int k = 0;
        for (int i = at; i < at + (int)A_LINE; i += HOP) { const float v = level(W, s + 8 * i, TIP, dc); if (v < low) { low = v; k = i; } }
        so_far += fabs(remainder((int32_t)(pos + (uint32_t)k - *tip), A_LINE)) < NEXT ? 1 : -2;
        so_far = so_far < 0 ? 0 : so_far > SURELY ? SURELY : so_far;
        *tip = pos + (uint32_t)k;
    }
    return so_far;
}
/* How badly what W gives fits a sync of c's at sample `at`: 0 as its own does, 1 not at all. The level before the pulse, at its tip and behind it: it falls
 * to the tip and rises by the sync's height; in the field sync, whose pulses are shorter or longer, it falls by that. Where on the scale says nothing: a
 * camera's levels move with the scene (AC coupling), and carriers are off. `slack`: samples `at` may be off */
static float misfit(const null4_cam_t *c, const int8_t W[8], const int8_t *s, int at, int dc, int vertical, int slack)
{
    /* A real one: blank from -24 (in the field sync -48) to -12, the tip from -8 to 60 (22), the porch from 64 to 125 */
    const float before = level(W, s + 8 * (at - BEFORE), 12, dc) / c->sync;
    const float tip = level(W, s + 8 * (at - 8 + slack), vertical ? 30 - slack - slack / 2 : 68 - 2 * slack, dc) / c->sync;
    const float fall = before - tip, high = vertical ? fall : level(W, s + 8 * (at + 65 + slack), 60 - 2 * slack, dc) / c->sync - tip;
    const float e = fmaxf(2 * fabsf(high - 1), 3 * (0.8f - fall));
    return e > 1 ? 1 : e;
}
/* A camera's lines in a piece, one after the other */
typedef struct { double line, field, since; int k, last, slack; } walk_t;
static int walk(walk_t *t, const null4_cam_t *c, uint32_t pos)          /* 0: they are not known well enough */
{
    t->line = c->line; t->field = c->field; t->since = (int32_t)(pos - c->line0) - c->over;
    if (c->told < PROVEN || t->since < 0) return 0;
    const double off = vague(c, t->since / c->line);
    t->k = (int)ceil((t->since + BEFORE) / c->line) - 1; t->last = (int)(c->field / c->line) - LAST; t->slack = (int)(3 + 1.5 * off);
    return off < CLOSE;
}
static int step(walk_t *t, int n, int *vertical)                        /* the next one that can be looked at: its sample; -1: none is left in n samples */
{
    for (;;) {
        /* They run on through the fields, and a field is half a line longer than a whole number of them */
        const double at = ++t->k * t->line - t->since;
        if (at >= n - 128) return -1;
        const int l = (int)(fmod(t->k * t->line, t->field) / t->line), i = (int)lrint(at);
        *vertical = l < FIRST;
        if (i >= BEFORE && l < t->last) return i;
    }
}
/* The lines of a piece on which of the two is camera c: 1 when it is the other one. Only what is plain counts: with both heard, one fits and the other does
 * not, in VOTES lines in a row. Two cameras' lines drift against each other, and while their syncs fall together both fit; then the lines round the other
 * one's field sync tell them apart, once a field. When the other one alone is heard, a whole field has to have fitted: another camera's never does, with a
 * field sync of its own in it; ours does, and so does an echo of it that has a place of its own. So it has to when c was not seen for some fields (`whole`): it may
 * have been switched on anew, and other cameras' lines run past where its lines were */
static int lines_say(null4_cam_t *c, int8_t W[2][8], const int h[2], int whole, const int8_t *s, int n, uint32_t pos, int dc)
{
    walk_t t;
    if (!walk(&t, c, pos)) { c->run = 0; return 0; }
    for (int i, v; (i = step(&t, n, &v)) >= 0; ) {
        if (c->votes < 0 && h[0] && !whole && t.k & 1) continue;        /* without a doubt every second one will do */
        const float e0 = h[0] ? misfit(c, W[0], s, i, dc, v, t.slack) : 0.5f, e1 = h[1] ? misfit(c, W[1], s, i, dc, v, t.slack) : 0.5f;
        if (e0 < FITS) { if (c->seen < SEEN) c->seen++; if (c->seen == SEEN) c->sight = 0; } else if (e0 > MISFITS && c->seen) c->seen--;
        c->unlike = e1 < FITS ? 0 : e1 > MISFITS ? c->unlike + (c->unlike < 1 << 20) : c->unlike;
        c->run = e1 < FITS ? c->run + (c->run < 1 << 20) : e1 > MISFITS ? 0 : c->run;
        c->votes = e1 < FITS && e0 > MISFITS ? c->votes + 1 : e0 < FITS || e1 > MISFITS ? -1 : c->votes;
        if (c->votes >= VOTES - 1 && !whole) { c->votes = -1; c->run = 0; return 1; }
        if ((!h[0] || whole) && c->run > t.last) { c->votes = -1; c->run = 0; return 1; }
    }
    return 0;
}
/* Ours is where our camera's lines are. With those nowhere for some fields: the other one is where its lines are, and ours where what was decoded last went.
 * The number of the camera that says the two are the wrong way round, or -1 */
static int by_the_lines(null4_t *m, const n4_t w[2][4], const int h[2], const int8_t *s, int n, uint32_t pos, int dc)
{
    int8_t W[2][8], V[2][8]; const int back[2] = { h[1], h[0] };
    for (int q = 0; q < 2; q++) if (h[q]) { to_bytes(w[q], W[q]); memcpy(V[!q], W[q], sizeof W[q]); }
    if (lines_say(&m->cam[OURS], W, h, m->cam[OURS].sight > LOST, s, n, pos, dc)) return OURS;
    if (m->cam[OURS].sight <= LOST) { m->cam[THEIRS].seen = 0; return -1; }
    if (h[1] && lines_say(&m->cam[THEIRS], V, back, 0, s, n, pos, dc)) return THEIRS;
    return !m->trying && lines_say(&m->cam[NOW], W, h, 0, s, n, pos, dc) ? NOW : -1;
}
/* c's lines are in the other one's name (by_the_lines has looked). Are they not in what w gives? By the lines of this piece, or the last one's when it has none */
static int only_there(null4_cam_t *c, const n4_t *w, const int8_t *s, int n, uint32_t pos, int dc)
{
    walk_t t; int8_t W[8]; float e = 0; int lines = 0;
    if (c->run < VOTES || !walk(&t, c, pos)) return c->there = 0;
    to_bytes(w, W);
    for (int i, v; (i = step(&t, n, &v)) >= 0; lines++) e += misfit(c, W, s, i, dc, v, t.slack);
    return lines ? c->there = e > FITS * lines : c->there;
}

static void forget(null4_cam_t *c) { memset(c, 0, sizeof *c); c->sight = UINT32_MAX; }
void null4_reset(null4_t *m) { memset(m, 0, sizeof *m); m->W[0] = 127; for (int k = 0; k < 3; k++) forget(&m->cam[k]); }

/* A field that was decoded: does it go on from those that told c? Then it tells c more. The first ones only have to go on from each other.
 * A camera's syncs do not jump, neither the line's nor the field's; the decoder counts whole lines, and every second field begins in the middle of one */
static int tells(null4_cam_t *c, uint32_t line0, float line, float field, float sync)
{
    if (c->told) {
        const double d = (int32_t)(line0 - c->line0) - c->over, L = rint(d / c->line), off = d - L * c->line, fields = d / c->field;
        if (L >= 1 && fabs(off) < JUMP + 3 * vague(c, L) && fabs(fields - rint(fields)) * c->field < 1.6 * c->line && fabsf(sync / c->sync - 1) < 0.2f) {
            /* A Kalman filter of the line's place and its length: one field says the length to 4 ppm, sixty to 0.03 */
            const double a = c->v[0] + L * (2 * c->v[1] + L * (c->v[2] + WANDERS * L / 3)), b = c->v[1] + L * (c->v[2] + WANDERS * L / 2), g = 1 / (a + OFF * OFF);
            c->over = -(1 - a * g) * off; c->line += b * g * off;
            c->v[0] = a * OFF * OFF * g; c->v[1] = b * OFF * OFF * g; c->v[2] += WANDERS * L - b * b * g;
            c->line0 = line0; c->field = field; c->sync += (sync - c->sync) / 8;
            if (c->told < PROVEN) c->told++;
            return 1;
        }
        if (c->told >= PROVEN) return 0;
    }
    forget(c);
    c->line0 = line0; c->line = line; c->field = field; c->sync = sync; c->told = 1;
    c->v[0] = OFF * OFF; c->v[2] = (UNSURE * line) * (UNSURE * line);
    return 1;
}

/* Somebody with a camera has q's name, and no burst. Down to 4.5 dB over all else that is seen all the time, at 3 dB every second time */
static int here(const null4_t *m, int q) { return m->tips[q] >= CAMERA; }
/* Our camera's lines were not seen for so long that they are not known well enough to see them */
static int lost(const null4_t *m, uint32_t pos)
{
    const null4_cam_t *const c = &m->cam[OURS];
    return c->told >= PROVEN && vague(c, (int32_t)(pos - c->line0) / c->line) > CLOSE;
}
/* Our lines were in the other one's name through a whole field: an echo of ours */
static int ours_too(const null4_t *m)
{
    const null4_cam_t *const c = &m->cam[OURS];
    return c->told >= PROVEN && c->run > c->field / c->line;
}
/* Who is in the other one's name now may be anybody, until it is seen beside ours or by its lines */
static void not_known(null4_t *m) { m->other = 0; m->cam[THEIRS].sight = UINT32_MAX; m->cam[THEIRS].seen = 0; }
/* What is decoded now is ours, from here on: its camera was switched on anew */
static void anew(null4_t *m)
{
    m->cam[OURS] = m->cam[NOW]; forget(&m->cam[NOW]);
    m->doubt = m->trying = m->tried = m->strange = 0;
}

void null4_lines(null4_t *m, uint32_t line0, float line, float field, float sync)
{
    if (!(sync > 0.05f && sync < 3) || !(line > 200 && line < 4000) || !(field > 100 * line && field < 1000 * line)) return;
    null4_cam_t *const ours = &m->cam[OURS], *const now = &m->cam[NOW], *const theirs = &m->cam[THEIRS];
    if (m->shown) {
        /* The other one's, if that is who it is: not when its lines are nowhere to be found and this field is not its either */
        if (m->other && !tells(theirs, line0, line, field, sync) && theirs->sight > LOST) { forget(theirs); m->other = 0; }
        m->deaf = DEAF;
        return;
    }
    if (m->known && !m->heard[0]) return;                               /* the decoder goes on by itself */
    if (ours->told < PROVEN && m->deaf) { m->deaf--; return; }
    if (ours->votes <= 0 && tells(ours, line0, line, field, sync)) { m->sure |= ours->told >= PROVEN; m->doubt = m->trying = m->tried = m->strange = 0; forget(now); return; }
    /* What is decoded is not ours: our camera runs on while it is not heard, and is where it was to be when it is back */
    if (ours->sight < LOST) return;
    if (!tells(now, line0, line, field, sync)) now->told--;
    if (m->trying) m->doubt = now->told >= PROVEN;                      /* nor is the one that is tried */
    else if (m->heard[1] && here(m, 1) && now->told >= PROVEN && ++m->strange >= STRANGE && lost(m, line0)) {
        if (theirs->told >= PROVEN && theirs->sight < LOST) anew(m);    /* the other one is the one it was */
        else if (!m->tried) m->doubt = 1;                               /* or is it ours? */
    }
}

/* One transmitter is there, of two that are known, at place p: 1 when it is the other one. Who was silent only for a moment is back sooner than who has been
 * gone for long, all the more when it is known to be no burst; when that says nothing, the one whose place it is nearer to */
static int whose(const null4_t *m, const n4_t *p)
{
    if (less(m->silent[0], here(m, 1) ? MOMENT : 8 * MOMENT) / 8 > m->silent[1]) return 1;
    if (less(m->silent[1], here(m, 0) ? MOMENT : 8 * MOMENT) / 8 > m->silent[0]) return 0;
    return near(p, m->p[1]) > near(p, m->p[0]);
}

void null4_weights(null4_t *m, const int8_t *s, int n, uint32_t pos, int dc, null4_log_t *log)
{
    if (n < LEAST) return;
    looks_t l; n4_t R[4][4];
    for (int k = THEIRS; k >= OURS; k--) {                              /* before the positions come round again, in 280 s */
        const int32_t ago = (int32_t)(pos - m->cam[k].line0);
        if (m->cam[k].told && (ago > STALE || ago < -STALE)) { if (k == OURS) anew(m); else forget(&m->cam[k]); }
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
            if (stands_out(R, h1 ? p[1] : NULL, u, h1 ? BACK * power(p[1]) : 0)) q = two && !h1 && !found[1] && whose(m, u);
        } else if (h0 && !h1 && !found[1]) {
            if (stands_out(R, p[0], u, BESIDE * power(p[0]))) q = two = 1; else alone = 1;
        }
        if (q >= 0) { copy(p[q], u); copy(w[q], u); found[q] = 1; if (turns < 5) turns = turns < TURNS ? TURNS + 1 : turns + 1; }
    }

    int h[2] = { flat[0] > HEARD, two && flat[1] > HEARD }, turn = 0;
    /* Who is who. Ours was there a moment ago and the other one was not, and only what stands in the other's name is there now, in ours' place: that is ours */
    if (known && h[1] && !h[0] && !m->silent[0] && m->silent[1] && like(p[1], was0) > SURE && (known < 2 || like(p[1], was0) > like(p[1], was1))) turn = 1;
    /* By where they were; when the other one alone is heard, the lines say it, and with ours silent for longer nobody does: it stays the other one */
    else if (known && two && (h[0] || (h[1] && m->cam[OURS].told < PROVEN && m->silent[0] < MISSED))) {
        const float keep = (h[0] ? near(p[0], was0) : 0) + (h[1] && known > 1 ? near(p[1], was1) : 0);
        const float change = (h[1] ? near(p[1], was0) : 0) + (h[0] && known > 1 ? near(p[0], was1) : 0);
        if (known > 1 && h[0] && !h[1] ? whose(m, p[0]) : change > keep) {
            swap(p[0], p[1]); swap(w[0], w[1]); swapf(&flat[0], &flat[1]); swapi(&found[0], &found[1]); swapi(&h[0], &h[1]);
            for (int k = 0; k < 3; k++) if (m->cam[k].votes < 0) m->cam[k].votes = 0;
            if (!h[0]) copy(p[0], was0);
            if (!h[1]) { if (known > 1) copy(p[1], was1); else two = 0; }
        }
    }
    /* No transmitter goes that far in a moment: what is heard in ours' name is another one */
    if (two && known && h[0] && !turn && m->silent[0] < MOMENT && like(p[0], was0) < FAR) { copy(p[0], was0); flat[0] = 0; h[0] = 0; }
    /* At the start, before our picture's lines were ever known: ours is the only one that is clear, or the stronger one, as without all this */
    if (!m->sure && h[1] && !turn) {
        if (!h[0]) turn = 1;
        else {
            const float e = power(p[1]) > power(p[0]) ? 1 : -1;
            m->edge = known ? 0.9f * m->edge + 0.1f * e : e;
            if (m->edge > 0.5f) { turn = 1; m->edge = -1; }
        }
    }
    int c = -1;
    if (!turn && (h[0] || h[1])) {              /* with ours alone as well: to know that it is there */
        c = by_the_lines(m, w, h, s, n, pos, dc);
        if (c >= 0) { turn = 1; if (log) log->turned++; }
        if (c == OURS && m->cam[NOW].told >= PROVEN) { m->cam[THEIRS] = m->cam[NOW]; forget(&m->cam[NOW]); }     /* that was the other one's all the time */
    }
    /* Heard alone for some time, or with our lines, and nobody has said that it is another one: a burst had ours' name when ours came back, or this is an echo of ours */
    if (h[1] && !h[0] && !m->other) m->stays = more(m->stays, n);
    else if (h[0] || m->other) m->stays = less(m->stays, 2 * n);
    if (!turn && known && h[1] && !h[0] && (m->stays > STAYS || (!m->other && m->cam[OURS].run >= FEW))) { turn = 1; if (log) log->turned++; }
    if (m->trying && (m->silent[0] > MISSED || (m->trial = more(m->trial, n)) > DOUBT)) m->doubt = 1;       /* it is gone again, or nothing a decoder can use */
    if (m->doubt && h[1] && (h[0] || m->trying)) {      /* the other one is tried; or it was, and was not ours, and the first one is shown again */
        const null4_cam_t was = m->cam[THEIRS];
        m->cam[THEIRS] = m->cam[NOW]; if (m->tried) m->cam[NOW] = was; else forget(&m->cam[NOW]);
        m->doubt = 0; m->trying = !m->tried; m->tried = 1; m->trial = 0;
        if (!turn && log) log->turned++;
        turn = 1;
    }
    if (turn) {
        swap(p[0], p[1]); swap(w[0], w[1]); swapf(&flat[0], &flat[1]); swapi(&h[0], &h[1]);
        found[0] = found[1] = 1;
        /* It was so for longer when ours is now where the other one was */
        const int long_ = known > 1 ? like(p[0], was1) > like(p[0], was0) : h[1];
        if (long_) { swapu(&m->silent[0], &m->silent[1]); swapu(&m->again[0], &m->again[1]); swapi(&m->tips[0], &m->tips[1]); swapu(&m->tip[0], &m->tip[1]); }
        if (!h[1]) { if (known > 1) copy(p[1], long_ ? was0 : was1); else two = 0; }
        m->other = c == OURS && h[1]; m->stays = 0;                        /* its lines were seen not to be ours */
        m->cam[OURS].unlike = 0;                                           /* `run` stays: what an echo of ours was has our lines wherever it is */
    }

    if (!two && known && !h[0]) {
        /* Nobody else there: the strongest direction is ours, clear or not, turned as it was. Slowly, as it may be weak */
        strongest(R, u);
        const n4_t d = dot(u, was0); const float g = 1 / sqrtf(d.r * d.r + d.i * d.i + 1e-12f);
        for (int a = 0; a < 4; a++) p[0][a] = (n4_t){ (u[a].r * d.r - u[a].i * d.i) * g, (u[a].r * d.i + u[a].i * d.r) * g };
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

    for (int k = 0; k < 3; k++) { m->cam[k].sight = more(m->cam[k].sight, n); if (!h[k == THEIRS] && m->cam[k].seen) m->cam[k].seen--; }
    for (int q = 0; q < 2; q++) {
        /* After some silence a piece that sounds like a transmitter is noise more often than one: AGAIN in a row are not. While ours is gone (none of its lines
         * was seen), what comes, in whose name ever, has to have a camera */
        const int gone = m->cam[OURS].told >= PROVEN ? m->cam[OURS].sight > MISSED : m->silent[0] > MISSED && m->silent[q] > MISSED;
        m->again[q] = h[q] ? more(m->again[q], n) : 0;
        if (!h[q]) m->tips[q] -= m->tips[q] > 0; else if (gone || m->tips[q] < SURELY) m->tips[q] = tips(m->tips[q], &m->tip[q], w[q], s, n, pos, dc);
        if (h[q] && (gone ? here(m, q) : m->silent[q] <= MOMENT || m->again[q] >= AGAIN)) {
            if (q && m->silent[1] > MOMENT) m->came = 1;
            if (q && m->silent[1] > MISSED) not_known(m);
            m->silent[q] = 0;
        } else m->silent[q] = more(m->silent[q], n);
        m->heard[q] = h[q];
    }
    if (m->silent[1] > MISSED) m->cam[OURS].run = m->cam[OURS].unlike = 0;                       /* those were somebody else's lines */
    if (!m->tips[1]) m->came = 0;
    /* Somebody has come while what is shown is another camera than ours was, and ours would not be known by its lines: it is tried at once */
    if (m->came && here(m, 1)) {
        if (!m->tried && m->cam[NOW].told >= PROVEN && lost(m, pos)) m->doubt = 1;
        m->came = 0;
    }
    /* The one in the other one's name is another one: it was there beside ours, and has lines that are not ours (an echo has ours), or its lines say so. As long as
     * it is not gone in between */
    const null4_cam_t *const ours = &m->cam[OURS];
    const int there = h[0] && (ours->told >= PROVEN ? ours->sight < LOST : here(m, 0)), not_ours = ours->unlike >= FEW || (m->again[1] >= LONGER && ours->run < VOTES);
    if (h[1] && here(m, 1) && ((there && not_ours) || m->cam[THEIRS].sight < LOST)) m->other = 1;
    if (ours_too(m)) m->other = 0;
    if (two && m->silent[1] > GONE) { two = 0; m->doubt = m->trying = m->tried = m->other = 0; }
    /* The other one's picture until ours is there again: until its lines are seen, or anybody's with a camera. So no burst takes it away from a pilot
     * who has the other one's name in spite of all this */
    m->without = h[0] && (m->cam[OURS].sight < MISSED || here(m, 0)) ? 0 : more(m->without, n);
    m->shown = h[1] && here(m, 1) && m->without > SHOW;
    if (m->shown) copy(w[0], w[1]);
    else if (h[0] && alone && !h[1]) copy(w[0], p[0]);
    else if (h[0] && (!h[1] || (!turn && ours_too(m)))) {
        /* What stands out beside ours is no transmitter, or has our lines: noise or an echo, which is better nulled; or what receivers unlike each other make of
         * ours, which is not. By strength when that is about as clear */
        if (look(&l, p[0], 0, u) > flat[0] - ALIKE) copy(w[0], p[0]);
    }
    else if (!h[0]) {
        /* Ours is not clear: these samples say too little of it to null all else by them. The other one alone is, where it is clear */
        n4_t C[4][4];
        for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++)
            C[i][j] = h[1] ? (n4_t){ p[1][i].r * p[1][j].r + p[1][i].i * p[1][j].i, p[1][i].i * p[1][j].r - p[1][i].r * p[1][j].i } : (n4_t){ 0, 0 };
        chol(&old, C, LOAD_OLD * mean);
        solve(&old, p[0], w[0]);
        /* Our lines are in the other one's name, and not in this: then that is ours after all, or one whose lines run past ours, and nothing better to show */
        if (h[1] && (only_there(&m->cam[OURS], w[0], s, n, pos, dc) || (m->cam[OURS].sight > LOST && only_there(&m->cam[NOW], w[0], s, n, pos, dc)))) copy(w[0], w[1]);
    }
    to_bytes(w[0], m->W);
    if (log) {
        log->pieces++; log->silent += !h[0]; log->shown += (unsigned)m->shown;
        if (h[0] && h[1]) { log->with++; log->level += 10 * log10f((power(p[1]) + 1e-9f) / (power(p[0]) + 1e-9f)); }
    }
    memcpy(m->p, p, sizeof p);
    m->known = 1 + two;
}

void null4_gap(null4_t *m, uint32_t lost)
{
    const int k = lost > INT32_MAX ? INT32_MAX : (int)lost;
    for (int q = 0; q < 2; q++) m->silent[q] = more(m->silent[q], k);
    for (int c = 0; c < 3; c++) m->cam[c].sight = more(m->cam[c].sight, k);
    m->without = more(m->without, k);
    if (lost > MOMENT) { m->again[0] = m->again[1] = m->stays = 0; m->tips[0] = m->tips[1] = m->came = 0; }       /* who was there before says nothing any more */
    if (lost > GONE) m->doubt = m->trying = m->tried = m->other = 0;
}

void null4_iq(null4_t *m, const int8_t *s, int n, uint32_t pos, int dc, int16_t *yi, int16_t *yq, null4_log_t *log)
{
    for (int at = 0, k; at < n; at += k) {
        k = n - at < PIECE * 3 / 2 ? n - at : PIECE;
        null4_weights(m, s + 8 * at, k, pos + (uint32_t)at, dc, log);
        mrc4_sum(s + 8 * at, k, m->W, dc, yi + at, yq + at);
    }
}
