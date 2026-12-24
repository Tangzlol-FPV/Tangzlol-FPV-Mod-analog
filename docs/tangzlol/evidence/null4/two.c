// SPDX-License-Identifier: AGPL-3.0-or-later
/* TWO PILOTS: a program that tries to make null4.c take the picture away from the pilot who was on the channel first.
 * It uses only what the viewer uses: null4_reset(), null4_gap(), null4_iq(). No field of null4_t (except with -DINSIDE, for looking into 0.4.0-b2).
 *   gcc -O3 -march=native -std=gnu11 -Imods/analog/view docs/tangzlol/evidence/null4/two.c mods/analog/view/null4.c mods/analog/view/mrc4.c -lm -o two
 *
 *   two run <first seed> <step> <seconds of wall-clock time> <scenarios at most> <file>     scenarios first, first + step, ... ; one record each into the file
 *   two sum <file> ...                                                                      the table, the ten worst, one line of JSON
 *   two one <seed>                                                                          one scenario, told
 *
 * A scenario (30 s of signal): ours alone for 0.5 s or more, then ours and another one come and go. The signal: a frame (525 lines with NTSC's field syncs, picture of random greys) of each
 * camera's FM wave in a table, read at the camera's own clock; Rician channels to four antennas, straight lines between the gains at the ends of every piece, constant for 256 samples;
 * noise, the radio's gain, 8 bits with the dump engine's bias; sums of 16-bit numbers. */
#include <immintrin.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "null4.h"
#ifndef LINES_TOLD                    /* with -DLINES_TOLD: 0.4.0-b2 and before, whose null4.c is told the lines that the decoder sees */
#define null4_lines(m, line0, line, field, sync) ((void)(m))
#endif
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define FS    15360000.0
#define MS    (FS / 1000)
#define SECS  30                /* of signal in a scenario */
#define DC    3
#define SB    256               /* samples with the same gains */
#define LINES 525               /* a frame's */
#define TOP   55.0              /* the strongest antenna's level, of 127 */
#define EDGE  9                 /* the decoder's line begins so many samples behind the sync's edge (results_drift.txt) */
#define FREE_ (30 * MS)         /* not judged after ours has come on */
#define APART (20 * MS)         /* so much good picture ends a stretch */

typedef struct { float r, i; } cf;
typedef struct { uint64_t s; } rng;
static double uni(rng *r) { r->s ^= r->s << 13; r->s ^= r->s >> 7; r->s ^= r->s << 17; return (double)(r->s >> 11) / 9007199254740992.0; }
static rng mk(uint64_t seed, uint64_t stream)
{
    uint64_t z = seed * 0x9E3779B97F4A7C15ull + stream * 0xD1B54A32D192ED03ull + 0x632BE59BD9B4E019ull;
    z = (z ^ z >> 30) * 0xBF58476D1CE4E5B9ull; z = (z ^ z >> 27) * 0x94D049BB133111EBull; z ^= z >> 31;
    rng r = { z ? z : 1 }; for (int k = 0; k < 4; k++) uni(&r);
    return r;
}
static double gau(rng *r) { double u = uni(r), v = uni(r); if (u < 1e-12) u = 1e-12; return sqrt(-2 * log(u)) * cos(2 * M_PI * v); }
static double logu(rng *r, double a, double b) { return a * pow(b / a, uni(r)); }

/* tables */
static int16_t g_sin[4096 + 1024];              /* 16384 = 1; cosine 1024 further on */
static float g_sinf[4096 + 1024];
static int16_t g_noise[65536 + 8192];           /* gaussian, 8192 rms */
enum { BURST = 1 << 18 };
static int16_t g_burst[2][2][BURST + 8192];     /* [0] noise on a carrier, of constant size; [1] gaussian noise as wide as a picture's signal, 5461 rms */
static void tables(void)
{
    rng r = mk(1, 99);
    for (int k = 0; k < 4096 + 1024; k++) { g_sinf[k] = (float)sin(2 * M_PI * k / 4096); g_sin[k] = (int16_t)lrint(16384 * sin(2 * M_PI * k / 4096)); }
    for (int k = 0; k < 65536; k++) { double v = 8192 * gau(&r); g_noise[k] = (int16_t)(v > 32000 ? 32000 : v < -32000 ? -32000 : v); }
    memcpy(g_noise + 65536, g_noise, 8192 * sizeof *g_noise);
    double ph = 0, h[2][3] = { { 0 } };
    for (int k = 0; k < BURST; k++) {
        ph += (uni(&r) - 0.5) * 1.4; g_burst[0][0][k] = (int16_t)lrint(16384 * cos(ph)); g_burst[0][1][k] = (int16_t)lrint(16384 * sin(ph));
        for (int q = 0; q < 2; q++) { h[q][2] = h[q][1]; h[q][1] = h[q][0]; h[q][0] = gau(&r); double v = 5461 / 1.414 * (0.7 * h[q][0] + 0.9 * h[q][1] + 0.7 * h[q][2]) / 1.338; g_burst[1][q][k] = (int16_t)(v > 32000 ? 32000 : v < -32000 ? -32000 : v); }
    }
    for (int j = 0; j < 2; j++) for (int q = 0; q < 2; q++) memcpy(g_burst[j][q] + BURST, g_burst[j][q], 8192 * sizeof(int16_t));
}

/* A camera and its transmitter's wave */
typedef struct {
    double L; float blank, sync;                /* a line by its crystal, warm; radians a sample */
    int16_t *re, *im; int n;                    /* a frame */
    double at, line;                            /* where the present frame began; a line's length now */
    double walk, warm, on;                      /* ppm; ppm at `on` */
    int half; double next;                      /* the field that runs; its end */
    int good, all, streak, pend;                /* the decoder's */
    uint32_t line0; float tl, tf, ts;
    rng w, d;
} cam_t;
static uint32_t hash(uint32_t a, uint32_t b, uint32_t c) { uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u) * 2246822519u ^ (c + 77u) * 3266489917u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; return h; }
static void cam_table(cam_t *c, rng *r)
{
    static float lev[520000]; const double H = c->L / 2; c->n = (int)lrint(LINES * c->L);
    const uint32_t seed = (uint32_t)(uni(r) * 4294967295.0); static const int cols[] = { 6, 12, 24, 24, 48 }, rows[] = { 3, 7, 7, 20 };
    const int nc = cols[(int)(uni(r) * 5)], nr = rows[(int)(uni(r) * 4)]; const float white = (float)(1.2 + 1.2 * uni(r)), black = (float)(0.02 + 0.15 * uni(r));
    for (int h = 0; h < 2 * LINES; h++) {
        const int from = (int)ceil(h * H), to = h + 1 < 2 * LINES ? (int)ceil((h + 1) * H) : c->n, rel = h % LINES, l = h / 2, odd = h & 1;
        for (int k = from; k < to; k++) lev[k] = 0;
        if (rel < 6 || rel < 12 || rel >= 519) { const int low = rel < 6 ? 416 : 35; for (int k = from; k < to && k < from + low; k++) lev[k] = -1; continue; }
        if (!odd) for (int k = from; k < from + 72; k++) lev[k] = -1;
        if (rel < 40) continue;                 /* lines without a picture */
        const int base = odd ? from - (int)ceil(H) : from;
        for (int k = from; k < to; k++) {
            const int pos = k - base; if (pos < 138 || pos > c->L - 22) continue;
            const uint32_t v = hash(seed, (uint32_t)(pos * nc / 976), (uint32_t)(l % 263 / nr)); const float u = (float)(v >> 20) / 4096.0f; lev[k] = black + white * u;
        }
    }
    float s = 0; uint32_t ph = 0; const float to = (float)(4294967296.0 / (2 * M_PI));
    float hist[5] = { 0 };
    for (int k = 0; k < c->n; k++) {            /* edges of 5 samples */
        s += lev[k] - hist[k % 5]; hist[k % 5] = lev[k]; if (k % 4096 == 0) { s = 0; for (int j = 0; j < 5; j++) s += hist[j]; }
        ph += (uint32_t)(int32_t)((c->blank + c->sync * s * 0.2f) * to); const uint32_t i = ph >> 20; c->re[k] = g_sin[i + 1024]; c->im[k] = g_sin[i];
    }
    memcpy(c->re + c->n, c->re, 1024 * sizeof *c->re); memcpy(c->im + c->n, c->im, 1024 * sizeof *c->im);
}
static void cam_line(cam_t *c, double t) { c->line = c->L * (1 + 1e-6 * (c->walk + (t > c->on ? c->warm * exp(-(t - c->on) / (30 * FS)) : c->warm))); }
static void cam_begin(cam_t *c, double at, double t) { c->at = at; cam_line(c, t); while (c->at + LINES * c->line <= t) c->at += LINES * c->line; c->half = t >= c->at + 262 * c->line; c->next = c->at + (c->half ? LINES : 262) * c->line; c->good = c->all = c->streak = 0; }
static int cam_index(const cam_t *c, double t) { int i = (int)((t - c->at) * (c->L / c->line) + 0.5); while (i >= c->n) i -= c->n; return i < 0 ? 0 : i; }

/* A channel to four antennas */
enum { NW = 8 };
typedef struct { float amp[4], kl, ks; double om[4], wom[4][NW]; uint32_t ph[4], wph[4][NW]; int still; cf g[4]; } chan_t;
static cf turn(double om, uint32_t ph, double t) { const uint32_t p = (ph + (uint32_t)(int64_t)(om * t)) >> 20; return (cf){ g_sinf[p + 1024], g_sinf[p] }; }
static void chan_at(const chan_t *c, double t, cf g[4])
{
    if (c->still) { memcpy(g, c->g, sizeof c->g); return; }
    for (int a = 0; a < 4; a++) {
        const cf l = turn(c->om[a], c->ph[a], t); float r = 0, i = 0;
        for (int j = 0; j < NW; j++) { const cf w = turn(c->wom[a][j], c->wph[a][j], t); r += w.r; i += w.i; }
        g[a] = (cf){ c->amp[a] * (c->kl * l.r + c->ks * r), c->amp[a] * (c->kl * l.i + c->ks * i) };
    }
}
static void chan_new(chan_t *c, rng *r, double fd, double kdb, double spread)
{
    const double K = pow(10, kdb / 10), hz = 4294967296.0 / FS, los = fd * (2 * uni(r) - 1); double p = 0;
    c->kl = (float)sqrt(K / (K + 1)); c->ks = (float)sqrt(1 / (K + 1) / NW);
    for (int a = 0; a < 4; a++) { c->amp[a] = (float)pow(10, spread * gau(r) / 20); p += c->amp[a] * c->amp[a]; }
    for (int a = 0; a < 4; a++) {
        c->amp[a] /= (float)sqrt(p / 4); c->ph[a] = (uint32_t)(uni(r) * 4294967295.0); c->om[a] = (los + (fd > 0 ? 0.3 * gau(r) : 0)) * hz;       /* its direction changes by some radians a second */
        for (int j = 0; j < NW; j++) { c->wph[a][j] = (uint32_t)(uni(r) * 4294967295.0); c->wom[a][j] = fd * cos(2 * M_PI * (j + uni(r)) / NW) * hz; }
    }
    c->still = 0; if (fd == 0) { cf g[4]; chan_at(c, 0, g); memcpy(c->g, g, sizeof g); c->still = 1; }
}

/* The four antennas' samples: up to three waves, each by a gain an antenna, noise, 8 bits */
typedef struct { const int16_t *re, *im; int16_t gr[4], gi[4]; } src_t;
static inline __attribute__((always_inline)) void mix_(int8_t *x, int n, const src_t *S, const int16_t *const nz[8], int16_t ng, const int A, const int B, const int C)
{
    const __m128i off = _mm_set1_epi16(128 - 64 * DC), NG = _mm_set1_epi16(ng); __m128i G[3][4][2];
    for (int q = 0; q < 3; q++) for (int a = 0; a < 4; a++) { G[q][a][0] = _mm_set1_epi16(S[q].gr[a]); G[q][a][1] = _mm_set1_epi16(S[q].gi[a]); }
#define LD(p) _mm_loadu_si128((const __m128i *)(const void *)(p))
#define ADD(q) { const __m128i wr = LD(S[q].re + k), wi = LD(S[q].im + k); \
        re = _mm_adds_epi16(re, _mm_sub_epi16(_mm_mulhrs_epi16(wr, G[q][a][0]), _mm_mulhrs_epi16(wi, G[q][a][1]))); \
        im = _mm_adds_epi16(im, _mm_add_epi16(_mm_mulhrs_epi16(wi, G[q][a][0]), _mm_mulhrs_epi16(wr, G[q][a][1]))); }
    for (int k = 0; k < n; k += 8) {
        __m128i w[4];
        for (int a = 0; a < 4; a++) {
            __m128i re = _mm_mulhrs_epi16(LD(nz[2 * a] + k), NG), im = _mm_mulhrs_epi16(LD(nz[2 * a + 1] + k), NG);
            if (A) ADD(0)
            if (B) ADD(1)
            if (C) ADD(2)
            const __m128i p = _mm_packs_epi16(_mm_srai_epi16(_mm_adds_epi16(re, off), 8), _mm_srai_epi16(_mm_adds_epi16(im, off), 8));
            w[a] = _mm_unpacklo_epi8(p, _mm_srli_si128(p, 8));
        }
        const __m128i t0 = _mm_unpacklo_epi16(w[0], w[1]), t1 = _mm_unpackhi_epi16(w[0], w[1]), t2 = _mm_unpacklo_epi16(w[2], w[3]), t3 = _mm_unpackhi_epi16(w[2], w[3]);
        __m128i *o = (__m128i *)(void *)(x + 8 * k);
        _mm_storeu_si128(o, _mm_unpacklo_epi32(t0, t2)); _mm_storeu_si128(o + 1, _mm_unpackhi_epi32(t0, t2)); _mm_storeu_si128(o + 2, _mm_unpacklo_epi32(t1, t3)); _mm_storeu_si128(o + 3, _mm_unpackhi_epi32(t1, t3));
    }
}
static void mix(int8_t *x, int n, const src_t *S, const int16_t *const nz[8], int16_t ng, int on)
{
    switch (on) {
    case 0: mix_(x, n, S, nz, ng, 0, 0, 0); break; case 1: mix_(x, n, S, nz, ng, 1, 0, 0); break; case 2: mix_(x, n, S, nz, ng, 0, 1, 0); break; case 3: mix_(x, n, S, nz, ng, 1, 1, 0); break;
    case 4: mix_(x, n, S, nz, ng, 0, 0, 1); break; case 5: mix_(x, n, S, nz, ng, 1, 0, 1); break; case 6: mix_(x, n, S, nz, ng, 0, 1, 1); break; default: mix_(x, n, S, nz, ng, 1, 1, 1);
    }
}
/* Products of the combined samples and the two waves, each sum / 64 */
typedef struct { double yy, ar, ai, br, bi, rr, ri; int n; } sums_t;
static double hsum(__m128i v) { int32_t x[4]; _mm_storeu_si128((__m128i *)(void *)x, v); return (double)x[0] + x[1] + x[2] + x[3]; }
static void sums(sums_t *s, const int16_t *yi, const int16_t *yq, const int16_t *ar, const int16_t *ai, const int16_t *br, const int16_t *bi, int n)
{
    __m128i t[7]; for (int k = 0; k < 7; k++) t[k] = _mm_setzero_si128();
#define MA(p, q) _mm_srai_epi32(_mm_madd_epi16(p, q), 6)
    for (int k = 0; k + 8 <= n; k += 8) {
        const __m128i I = LD(yi + k), Q = LD(yq + k), Ar = LD(ar + k), Ai = LD(ai + k), Br = LD(br + k), Bi = LD(bi + k);
        t[0] = _mm_add_epi32(t[0], _mm_add_epi32(MA(I, I), MA(Q, Q)));
        t[1] = _mm_add_epi32(t[1], _mm_add_epi32(MA(I, Ar), MA(Q, Ai))); t[2] = _mm_add_epi32(t[2], _mm_sub_epi32(MA(Q, Ar), MA(I, Ai)));
        t[3] = _mm_add_epi32(t[3], _mm_add_epi32(MA(I, Br), MA(Q, Bi))); t[4] = _mm_add_epi32(t[4], _mm_sub_epi32(MA(Q, Br), MA(I, Bi)));
        t[5] = _mm_add_epi32(t[5], _mm_add_epi32(MA(Ar, Br), MA(Ai, Bi))); t[6] = _mm_add_epi32(t[6], _mm_sub_epi32(MA(Ai, Br), MA(Ar, Bi)));      /* A conj(B) */
    }
    s->yy += hsum(t[0]); s->ar += hsum(t[1]); s->ai += hsum(t[2]); s->br += hsum(t[3]); s->bi += hsum(t[4]); s->rr += hsum(t[5]); s->ri += hsum(t[6]); s->n += n & ~7;
}
/* dB of ours and of the other one over all else; a wave that is not there: -99 */
static void judge(const sums_t *s, int A, int B, double db[2])
{
    const double n = s->n * (16384.0 * 16384.0 / 64), yy = s->yy; double ar = 0, ai = 0, br = 0, bi = 0; db[0] = db[1] = -99;
    if (A && B) {
        double det = n * n - s->rr * s->rr - s->ri * s->ri; if (det < 0.05 * n * n) det = 0.05 * n * n;
        /* a = (n cA - conj(r) cB) / det, b = (n cB - r cA) / det */
        ar = (n * s->ar - (s->rr * s->br + s->ri * s->bi)) / det; ai = (n * s->ai - (s->rr * s->bi - s->ri * s->br)) / det;
        br = (n * s->br - (s->rr * s->ar - s->ri * s->ai)) / det; bi = (n * s->bi - (s->rr * s->ai + s->ri * s->ar)) / det;
    } else if (A) { ar = s->ar / n; ai = s->ai / n; } else if (B) { br = s->br / n; bi = s->bi / n; }
    /* the scale: yy is / 64 of its true value, the products too; a in units of y / 16384 */
    if (A) { const double p = (ar * ar + ai * ai) * n, rest = yy - 2 * (ar * s->ar + ai * s->ai) + p; db[0] = 10 * log10((p + 1e-9) / (rest > yy * 1e-6 ? rest : yy * 1e-6 + 1e-9)); }
    if (B) { const double p = (br * br + bi * bi) * n, rest = yy - 2 * (br * s->br + bi * s->bi) + p; db[1] = 10 * log10((p + 1e-9) / (rest > yy * 1e-6 ? rest : yy * 1e-6 + 1e-9)); }
}
/* What the best four weights would give of h over q[] and noise: h^H (N + sum q q^H)^-1 h, in dB */
static double best4(const cf *h, const cf q[][4], const double *qw, int nq, double N)
{
    double Lr[4][4], Li[4][4], zr[4], zi[4], sum = 0;
    for (int i = 0; i < 4; i++) for (int j = 0; j <= i; j++) {
        double r = i == j ? N : 0, im = 0;
        for (int k = 0; k < nq; k++) { r += qw[k] * ((double)q[k][i].r * q[k][j].r + (double)q[k][i].i * q[k][j].i); im += qw[k] * ((double)q[k][i].i * q[k][j].r - (double)q[k][i].r * q[k][j].i); }
        for (int k = 0; k < j; k++) { r -= Lr[i][k] * Lr[j][k] + Li[i][k] * Li[j][k]; im -= Li[i][k] * Lr[j][k] - Lr[i][k] * Li[j][k]; }
        if (i == j) { Lr[i][i] = sqrt(r > N * 1e-6 ? r : N * 1e-6); Li[i][i] = 0; } else { Lr[i][j] = r / Lr[j][j]; Li[i][j] = im / Lr[j][j]; }
    }
    for (int i = 0; i < 4; i++) { double r = h[i].r, im = h[i].i; for (int k = 0; k < i; k++) { r -= Lr[i][k] * zr[k] - Li[i][k] * zi[k]; im -= Lr[i][k] * zi[k] + Li[i][k] * zr[k]; } zr[i] = r / Lr[i][i]; zi[i] = im / Lr[i][i]; sum += zr[i] * zr[i] + zi[i] * zi[i]; }
    return 10 * log10(sum + 1e-9);
}

/* What happens */
typedef struct { double s, e, ramp, amp; int anew, place; } visit_t;            /* on from s to e */
typedef struct { visit_t v[400]; int n, i, told; cam_t cam; chan_t ch; double fd, k, spread; cf g0[4], g1[4]; double l0, l1, last_e; } tx_t;
static double level(const visit_t *v, double t) { if (t < v->s || t >= v->e) return 0; double a = (t - v->s) / v->ramp, b = (v->e - t) / v->ramp; a = a < b ? a : b; return v->amp * (a > 1 ? 1 : a); }

/* Kinds of events. Returns of ours while the other one is on: 0 to 11: after under 1 s, 1 to 3 s, longer; camera going on / anew; standing / moving */
enum { ALONE_GOING = 12, ALONE_ANEW, LOST_BEFORE, COMES, COMES_ANEW, GOES, CLOSE_, GAP_, START, KINDS };
static const char *const KIND[KINDS] = { "<1 s, camera on, standing", "<1 s, camera on, moving", "<1 s, anew, standing", "<1 s, anew, moving", "1-3 s, camera on, standing", "1-3 s, camera on, moving", "1-3 s, anew, standing", "1-3 s, anew, moving",
    ">3 s, camera on, standing", ">3 s, camera on, moving", ">3 s, anew, standing", ">3 s, anew, moving", "ours back alone, camera on", "ours back alone, anew", "ours back, was lost before", "the other one comes back", "the other one comes, new", "the other one goes", "places close", "samples missing", "(start)" };
typedef struct { int seed; double secs, judged, lost, theirs, show, shown, und, und_lost; int n50, n200, n1000; int ev[KINDS], s50[KINDS], s200[KINDS], s1000[KINDS]; double evl[KINDS]; int und_ev, meanwhile[4]; double longest, longest_at; int longest_kind; } res_t;

typedef struct { int in, kind; double first, last, lost, theirs, good, event; int meanwhile; } stretch_t;
static void end_stretch(stretch_t *s, res_t *R, int say)
{
    if (!s->in) return;
    s->in = 0; const double ms = s->lost / MS;
    R->n50 += ms > 50; R->n200 += ms > 200; R->n1000 += ms > 1000; R->s50[s->kind] += ms > 50; R->s200[s->kind] += ms > 200; R->s1000[s->kind] += ms > 1000; R->evl[s->kind] += s->lost / FS;
    if (s->meanwhile) { R->meanwhile[1] += ms > 50; R->meanwhile[2] += ms > 200; R->meanwhile[3] += ms > 1000; }
    if (ms > R->longest) { R->longest = ms; R->longest_at = s->first / FS; R->longest_kind = s->kind; }
    if (say && (ms > 5 || say > 1)) printf("%9.4f to %8.4f s  NOT THERE for %.1f ms, %.0f %% of it the other one's picture; %.1f ms after: %s\n", s->first / FS, s->last / FS, ms, 100 * s->theirs / (s->lost + 1e-9), (s->first - s->event) / MS, KIND[s->kind]);
}

static double g_from = 1e9, g_to = -1; static int g_every = 1;      /* INSIDE's trace */
static void scenario(int seed, res_t *R, int say)
{
    static tx_t X[2]; static int8_t x[8 * 4096 + 64] __attribute__((aligned(64))); static int16_t yi[4096 + 16], yq[4096 + 16]; static null4_t m; null4_log_t log;
    tx_t *const O = &X[0], *const T = &X[1]; memset(R, 0, sizeof *R); R->seed = seed; memset(&log, 0, sizeof log);
    for (int q = 0; q < 2; q++) { int16_t *a = X[q].cam.re, *b = X[q].cam.im; memset(&X[q], 0, sizeof X[q]); if (!a) { a = malloc(2 * 521000); b = malloc(2 * 521000); } X[q].cam.re = a; X[q].cam.im = b; }
    rng s = mk((uint64_t)seed, 1), c = mk((uint64_t)seed, 2), z = mk((uint64_t)seed, 3), bu = mk((uint64_t)seed, 5), al = mk((uint64_t)seed, 7);
    const double END = SECS * FS; double u = uni(&s); const int N = u < 0.85 ? 3966 : u < 0.95 ? 2016 : 4032;
    const double snr = 10 + 18 * uni(&s), sg = pow(10, -snr / 20) / sqrt(2);
    for (int q = 0; q < 2; q++) { X[q].fd = uni(&s) < 0.35 ? 0 : logu(&s, 5, 200); X[q].k = 15 * uni(&s); X[q].spread = 3; }
    const int moving = O->fd > 10 || T->fd > 10;
    /* cameras */
    const double off = uni(&s) < 0.3 ? logu(&s, 0.05, 2) : logu(&s, 2, 100), sign = uni(&s) < 0.5 ? -1 : 1;
    O->cam.L = 976.19 * (1 + 1e-6 * (100 * uni(&s) - 50)); T->cam.L = O->cam.L * (1 + 1e-6 * off * sign);
    for (int q = 0; q < 2; q++) { cam_t *k = &X[q].cam; k->blank = (float)(-0.70 + 0.3 * (uni(&s) - 0.5)); k->sync = (float)(0.513 * (0.9 + 0.2 * uni(&s))); k->w = mk((uint64_t)seed, 20 + (uint64_t)q); k->d = mk((uint64_t)seed, 30 + (uint64_t)q); cam_table(k, &s); }
    /* ours comes and goes */
    double t = 0;
    for (O->n = 0; t < END && O->n < 399; ) {
        visit_t *v = &O->v[O->n]; v->s = t; v->amp = 1; if (!O->n) { v->s = -1e6; v->ramp = 1; v->anew = 0; }
        v->e = t + (O->n ? logu(&s, 0.15, 5) : 0.5 + logu(&s, 0.3, 4)) * FS;
        const double d = uni(&s) < 0.1 ? logu(&s, 5, 20) : logu(&s, 0.005, 5); const int anew = d > 0.2 && uni(&s) < 0.5;
        const double ramp = anew ? 0.02 * MS : logu(&s, 0.05, 3) * MS;
        v[1].anew = anew; v[1].place = anew && d > 1 && uni(&s) < 0.5; v[1].ramp = ramp; if (O->n) { if (v->ramp < 1) v->ramp = 1; }
        t = v->e + d * FS; O->n++;
    }
    /* the other one */
    t = (0.5 + logu(&s, 0.02, 2)) * FS; double db = 30 * uni(&s) - 15; int fresh = 1;
    for (T->n = 0; t < END && T->n < 399; ) {
        visit_t *v = &T->v[T->n++]; if (fresh) db = 30 * uni(&s) - 15; else db += 3 * (uni(&s) - 0.5);
        v->s = t; v->e = t + logu(&s, 0.05, 30) * FS; v->amp = pow(10, db / 20); v->anew = fresh; v->place = fresh && uni(&s) < 0.7; v->ramp = uni(&s) < 0.8 ? logu(&s, 0.02, 1) * MS : logu(&s, 100, 1000) * MS;
        if (v->ramp > 0.4 * (v->e - v->s)) v->ramp = 0.4 * (v->e - v->s);
        double d = logu(&s, 0.02, 5) * FS;
        /* now and then both go: with ours' next going */
        if (uni(&s) < 0.3) for (int k = 0; k + 1 < O->n; k++) if (O->v[k].e > v->s + 0.05 * FS && O->v[k].e < v->e) { v->e = O->v[k].e + 5 * MS * uni(&s); d = O->v[k + 1].s - v->e + (uni(&s) - 0.5) * FS; if (d < 0.02 * FS) d = 0.02 * FS; break; }
        fresh = d > 0.2 * FS && uni(&s) < 0.5; t = v->e + d;
    }
    /* places close to each other, bursts, missing samples */
    const double near_every = uni(&s) < 0.5 ? 0 : logu(&s, 0.3, 3) * FS; double near_at = near_every ? near_every * uni(&s) : 1e18, near_d = logu(&s, 1, 60) * MS, near_c = 0.8 + 0.2 * uni(&s), near_ph = 2 * M_PI * uni(&s);
    const int bursts = uni(&bu) < 0.35, bkind = uni(&bu) < 0.5, bfew = uni(&bu) < 0.5; const double bper = logu(&bu, 5, 500) * MS, bdur = fmin(logu(&bu, 0.2, 10) * MS, 0.3 * bper), bamp = pow(10, (17 * uni(&bu) - 5) / 20);
    double bat = bursts ? uni(&bu) * bper : 1e18, bend = 0; cf bg[4], bplace[3][4]; uint32_t bfrom = 0;
    for (int j = 0; j < 3; j++) for (int a = 0; a < 4; a++) { const double g = bamp * pow(10, 3 * gau(&bu) / 20), ph = 2 * M_PI * uni(&bu); bplace[j][a] = (cf){ (float)(g * cos(ph)), (float)(g * sin(ph)) }; }
    memcpy(bg, bplace[0], sizeof bg);
    const double gap_every = uni(&s) < 0.25 ? logu(&s, 0.3, 10) * FS : 0; double gap_at = gap_every ? gap_every * 2 * uni(&s) : 1e18;
    const uint32_t pos0 = (uint32_t)(uni(&s) * 4294967295.0);
    for (int q = 0; q < 2; q++) { chan_new(&X[q].ch, &c, X[q].fd, X[q].k, X[q].spread); cam_begin(&X[q].cam, -uni(&al) * LINES * X[q].cam.L, 0); chan_at(&X[q].ch, 0, X[q].g0); X[q].last_e = -1e18; }
    if (say) {
        printf("seed %d: frames of %d; %.1f dB an antenna; ours %.0f Hz K %.0f dB, the other one %.0f Hz K %.0f dB; its line %.4f samples for ours' %.4f (%+.2f ppm); %s; %s; %s\n", seed, N, snr, O->fd, O->k, T->fd, T->k, T->cam.L, O->cam.L, off * sign,
               bursts ? "bursts" : "no bursts", near_every ? "places close now and then" : "places as they come", gap_every ? "samples missing now and then" : "no samples missing");
        if (bursts) printf("  bursts: every %.1f ms for %.2f ms, %+.1f dB, %s, from %s\n", bper / MS, bdur / MS, 20 * log10(bamp), bkind ? "gaussian" : "of constant size", bfew ? "three places" : "anywhere");
    }
    null4_reset(&m);
    double agc = 0; int was_lost = 0; int o_known = 1, t_known = 0, t_been = 0; double beside = 0, meanwhile = 0; stretch_t st; memset(&st, 0, sizeof st);
    int kind = START, last_mean = 0; double when = 0, now = 0; cf zero[4]; memset(zero, 0, sizeof zero); long np = 0;
    while (now < END) {
        if (now >= gap_at) {
            const double len = uni(&s) < 0.05 ? logu(&s, 50, 1500) : logu(&s, 0.13, 50); const uint32_t lost = (uint32_t)(ceil(len * MS / 2016) * 2016);
            null4_gap(&m, lost); if (say) printf("%9.4f s  %.1f ms of samples missing\n", now / FS, lost / MS);
            now += lost; gap_at = now + gap_every * 2 * uni(&s); kind = GAP_; when = now; last_mean = 0; R->ev[GAP_]++;
            for (int q = 0; q < 2; q++) { X[q].cam.all += (int)(lost / 2016); chan_at(&X[q].ch, now, X[q].g0); X[q].l0 = level(&X[q].v[X[q].i], now); }
        }
        /* the pieces of a frame, cut as null4.c cuts them */
        struct { int at, k, on, nsb, ia[16], ib[16], judge, und, show, C; double best, bestt; } P[4]; int np_ = 0;
        for (int at = 0, k; at < N; at += k) {
            k = N - at < 3072 ? N - at : 2048; const double t0 = now + at, t1 = t0 + k; const int p = np_++;
            P[p].at = at; P[p].k = k;
            /* who comes, who goes */
            for (int q = 0; q < 2; q++) {
                tx_t *const X_ = &X[q];
                while (X_->i + 1 < X_->n && t0 >= X_->v[X_->i].e) {
                    X_->last_e = X_->v[X_->i].e; X_->i++; X_->told = 0; const visit_t *v = &X_->v[X_->i];
                    if (say) printf("%9.4f s  %s goes, for %.3f s\n", X_->last_e / FS, q ? "the other one" : "OURS", (v->s - X_->last_e) / FS);
                    if (q) { kind = GOES; when = X_->last_e; last_mean = 0; R->ev[GOES]++; } else { was_lost = st.in && st.lost > 5 * MS; end_stretch(&st, R, say); }
                    if (v->place) chan_new(&X_->ch, &c, X_->fd, X_->k, X_->spread);
                    if (v->anew) {
                        const double was = X_->cam.L * uni(&al) * LINES, o_ = 80 * uni(&al) - 40; const int with = uni(&al) < 0.18; const cam_t *const y = &X[!q].cam;
                        X_->cam.walk = 0.3 * gau(&al); X_->cam.warm = gau(&al) * (1 - exp(-(v->s - X_->last_e) / (30 * FS))); X_->cam.on = v->s;
                        cam_begin(&X_->cam, t0 - was, t0);
                        if (with) { cam_line(&X_->cam, t0); const double a = fmod(t0 - y->at, y->line); cam_begin(&X_->cam, t0 - a + o_ - floor(uni(&al) * LINES) * X_->cam.line - X_->cam.line, t0); }
                    }
                    X_->l0 = 0; chan_at(&X_->ch, t0, X_->g0);
                }
                const visit_t *v = &X_->v[X_->i];
                if (!X_->told && t1 > v->s) {
                    X_->told = 1; if (v->s < 0) continue;
                    if (q) {
                        if (v->anew) { t_known = 0; t_been = 1; beside = 0; if (O->told && t0 > O->v[O->i].s + 100 * MS && t0 < O->v[O->i].e) o_known = 1; }
                        kind = v->anew ? COMES_ANEW : COMES; when = v->s; last_mean = 0; meanwhile = v->s; R->ev[kind]++;
                        if (say) { const double a = fmod(v->s - O->cam.at, O->cam.line) - fmod(v->s - T->cam.at, T->cam.line); printf("%9.4f s  the other one comes, %+.1f dB%s%s, until %.3f s; its line syncs %+.0f samples from ours\n", v->s / FS, 20 * log10(v->amp), v->anew ? ", camera new" : "", v->place ? ", elsewhere" : "", v->e / FS, remainder(a, O->cam.line)); }
                    } else {
                        const double d = (v->s - O->last_e) / FS; const int there = T->told && v->s >= T->v[T->i].s && v->s < T->v[T->i].e; if (v->anew) o_known = t_known || !t_been;
                        kind = was_lost && there ? LOST_BEFORE : there ? 4 * (d < 1 ? 0 : d < 3 ? 1 : 2) + 2 * v->anew + moving : v->anew ? ALONE_ANEW : ALONE_GOING; when = v->s; last_mean = there && v->anew && o_known && !was_lost && meanwhile > O->last_e; if (last_mean) R->meanwhile[0]++;
                        if (there && !o_known && !t_known) R->und_ev++; else R->ev[kind]++;
                        if (say) { const double a = fmod(v->s - O->cam.at, O->cam.line) - fmod(v->s - T->cam.at, T->cam.line); printf("%9.4f s  OURS is back after %.3f s%s%s, until %.3f s; %s%s", v->s / FS, d, v->anew ? ", camera anew" : ", camera went on", v->place ? ", elsewhere" : "", v->e / FS, there ? "the other one is on" : "alone", there && !o_known && !t_known ? "; UNDECIDABLE who is who" : last_mean ? ", and had gone and come meanwhile" : ""); printf(there ? "; line syncs %+.0f samples apart\n" : "\n", remainder(a, O->cam.line)); }
                    }
                }
                X_->l1 = level(v, t1); chan_at(&X_->ch, t1, X_->g1);
            }
            /* two places close to each other */
            if (t0 > near_at + near_d) { near_at += near_every * 2 * uni(&s) + near_d; near_d = logu(&s, 1, 60) * MS; near_c = 0.8 + 0.2 * uni(&s); near_ph = 2 * M_PI * uni(&s); }
            cf h[2][2][4];                      /* [who][at t0, t1]: with their levels */
            for (int e = 0; e < 2; e++) {
                const cf *a = e ? O->g1 : O->g0; cf b[4]; memcpy(b, e ? T->g1 : T->g0, sizeof b); const double te = e ? t1 : t0;
                if (te > near_at && te < near_at + near_d) {
                    float pa = 0, pb = 0; for (int j = 0; j < 4; j++) { pa += a[j].r * a[j].r + a[j].i * a[j].i; pb += b[j].r * b[j].r + b[j].i * b[j].i; }
                    const float w = (float)(near_c * pow(sin(M_PI * (te - near_at) / near_d), 2)), g = w * sqrtf(pb / (pa + 1e-9f)), gr = g * (float)cos(near_ph), gi = g * (float)sin(near_ph);
                    for (int j = 0; j < 4; j++) b[j] = (cf){ (1 - w) * b[j].r + gr * a[j].r - gi * a[j].i, (1 - w) * b[j].i + gr * a[j].i + gi * a[j].r };
                }
                const float la = (float)(e ? O->l1 : O->l0), lb = (float)(e ? T->l1 : T->l0);
                for (int j = 0; j < 4; j++) { h[0][e][j] = (cf){ la * a[j].r, la * a[j].i }; h[1][e][j] = (cf){ lb * b[j].r, lb * b[j].i }; }
            }
            if (t0 <= near_at && t1 > near_at && O->l1 > 0 && T->l1 > 0) { kind = CLOSE_; when = near_at; last_mean = 0; R->ev[CLOSE_]++; if (say) printf("%9.4f s  the two places come close (%.2f) for %.1f ms\n", near_at / FS, near_c, near_d / MS); }
            /* bursts, the radio's gain */
            int con = 0; if (t1 > bat) con = 1;
            double lev = 0; for (int a = 0; a < 4; a++) for (int e = 0; e < 2; e++) { const double v = hypot(h[0][e][a].r, h[0][e][a].i) + hypot(h[1][e][a].r, h[1][e][a].i) + (con ? hypot(bg[a].r, bg[a].i) * (bkind ? 1.6 : 1) : 0) + 1.5 * sg; if (v > lev) lev = v; }
            if (agc == 0 || lev > agc) agc = lev; else agc += 0.02 * (lev - agc);
            double gain = TOP / agc; if (gain * sg > 20) gain = 20 / sg;
            P[p].on = (O->l0 > 0 || O->l1 > 0) | (T->l0 > 0 || T->l1 > 0) << 1; P[p].nsb = 0;
            const int16_t *nz[8]; for (int j = 0; j < 8; j++) nz[j] = g_noise + ((uint32_t)(z.s >> 13) & 65535u), uni(&z);
            const float to = (float)(gain * 512); double cshare = 0;
            for (int b = 0; b < k; b += SB) {
                const int n = k - b < SB ? (k - b + 7) & ~7 : SB; const float w = (float)(b + n / 2) / (float)k; src_t S[3]; int on = P[p].on;
                const int ia = cam_index(&O->cam, t0 + b), ib = cam_index(&T->cam, t0 + b); P[p].ia[P[p].nsb] = ia; P[p].ib[P[p].nsb++] = ib;
                S[0].re = O->cam.re + ia; S[0].im = O->cam.im + ia; S[1].re = T->cam.re + ib; S[1].im = T->cam.im + ib; S[2].re = g_burst[bkind][0]; S[2].im = g_burst[bkind][1];
                for (int q = 0; q < 2; q++) for (int a = 0; a < 4; a++) {
                    const float r = to * (h[q][0][a].r + w * (h[q][1][a].r - h[q][0][a].r)), i = to * (h[q][0][a].i + w * (h[q][1][a].i - h[q][0][a].i));
                    S[q].gr[a] = (int16_t)(r > 32767 ? 32767 : r < -32767 ? -32767 : r); S[q].gi[a] = (int16_t)(i > 32767 ? 32767 : i < -32767 ? -32767 : i);
                }
                memset(S[2].gr, 0, sizeof S[2].gr); memset(S[2].gi, 0, sizeof S[2].gi);
                if (t0 + b >= bat && bend <= bat) { bend = bat + bdur; bfrom = (uint32_t)(uni(&bu) * (BURST - 1)); if (!bfew) for (int a = 0; a < 4; a++) { const double g = bamp * pow(10, 3 * gau(&bu) / 20), ph = 2 * M_PI * uni(&bu); bg[a] = (cf){ (float)(g * cos(ph)), (float)(g * sin(ph)) }; } else memcpy(bg, bplace[(int)(uni(&bu) * 3)], sizeof bg); }
                if (t0 + b >= bat) {
                    if (t0 + b < bend) {
                        const uint32_t f = (bfrom + (uint32_t)(int64_t)(t0 + b - bat)) & (BURST - 1); S[2].re += f; S[2].im += f; on |= 4; cshare += (double)n / k; const float t2 = to * (bkind ? 3.0f : 1);
                        for (int a = 0; a < 4; a++) { const float r = t2 * bg[a].r, i = t2 * bg[a].i; S[2].gr[a] = (int16_t)(r > 32767 ? 32767 : r < -32767 ? -32767 : r); S[2].gi[a] = (int16_t)(i > 32767 ? 32767 : i < -32767 ? -32767 : i); }
                    } else { while (bat <= t0 + b) bat += bdur + (bper - bdur) * 2 * uni(&bu); }
                }
                const int16_t *nb[8]; for (int j = 0; j < 8; j++) nb[j] = nz[j] + b;
                mix(x + 8 * (at + b), n, S, nb, (int16_t)(gain * sg * 1024), on);
            }
            /* what is to be judged */
            const visit_t *ov = &O->v[O->i], *tv = &T->v[T->i]; const int oon = O->told && t0 >= ov->s + FREE_ && t1 <= ov->e - ov->ramp, both = O->told && T->told && t0 >= ov->s && t1 <= ov->e && t0 >= tv->s + tv->ramp && t1 <= tv->e;
            if (both) { beside += k; if (o_known && beside > FREE_) t_known = 1; }
            P[p].C = cshare > 0; P[p].und = (P[p].on & 2) && !o_known && !t_known; P[p].judge = 0; P[p].show = 0; P[p].best = P[p].bestt = -99;
            const int oshow = !(P[p].on & 1) && t0 > O->last_e + 1.2 * FS && O->i > 0 && t0 < ov->s && T->told && t0 >= tv->s + tv->ramp + 0.2 * FS && t1 <= tv->e - tv->ramp;
            if (oon || oshow) {
                cf mid[2][4], q[4][4]; double w[4]; int nq = 0; const double Nn = 2 * sg * sg + 1 / (6 * gain * gain); const int me = oshow;
                for (int j = 0; j < 2; j++) for (int a = 0; a < 4; a++) { mid[j][a] = (cf){ (h[j][0][a].r + h[j][1][a].r) / 2, (h[j][0][a].i + h[j][1][a].i) / 2 }; }
                for (int j = 0; j < 2; j++) if (P[p].on >> j & 1) { for (int a = 0; a < 4; a++) q[nq][a] = (cf){ h[j][1][a].r - h[j][0][a].r, h[j][1][a].i - h[j][0][a].i }; w[nq++] = 1.0 / 12; }       /* what they change in the piece no weights can follow */
                if (P[p].on >> !me & 1) { memcpy(q[nq], mid[!me], sizeof q[0]); w[nq++] = 1; }
                if (cshare > 0) { memcpy(q[nq], bg, sizeof q[0]); w[nq++] = cshare; }
                const double b = best4(mid[me], (const cf (*)[4])q, w, nq, Nn); if (me) P[p].bestt = b; else P[p].best = b;
                if (me) P[p].show = b > 12; else P[p].judge = b > 12;
            }
            for (int q = 0; q < 2; q++) { memcpy(X[q].g0, X[q].g1, sizeof X[q].g0); X[q].l0 = X[q].l1; }
        }
        null4_iq(&m, x, N, pos0 + (uint32_t)(int64_t)now, DC, yi, yq, &log);
        for (int p = 0; p < np_; p++) {
            const int k = P[p].k, at = P[p].at; const double t0 = now + at, t1 = t0 + k; sums_t w; memset(&w, 0, sizeof w); double dbs[2];
            for (int b = 0, j = 0; b < k; b += SB, j++) sums(&w, yi + at + b, yq + at + b, O->cam.re + P[p].ia[j], O->cam.im + P[p].ia[j], T->cam.re + P[p].ib[j], T->cam.im + P[p].ib[j], k - b < SB ? k - b : SB);
            judge(&w, P[p].on & 1, P[p].on >> 1 & 1, dbs); np++;
#ifdef INSIDE
            if (say && t0 >= g_from * FS && t0 < g_to * FS && np % g_every == 0) {
                float pw[2], nr = 0; for (int q = 0; q < 2; q++) { pw[q] = 0; for (int a = 0; a < 4; a++) pw[q] += m.p[q][a].r * m.p[q][a].r + m.p[q][a].i * m.p[q][a].i; }
                { float r = 0, i = 0; for (int a = 0; a < 4; a++) { r += m.p[0][a].r * m.p[1][a].r + m.p[0][a].i * m.p[1][a].i; i += m.p[0][a].r * m.p[1][a].i - m.p[0][a].i * m.p[1][a].r; } nr = (r * r + i * i) / (pw[0] * pw[1] + 1e-9f); }
                printf(" %9.5f %d%s b%5.1f o%5.1f t%5.1f|k%d h%d%d s%6.1f %6.1f|tp %2d %2d oth%d st%6u sh%d ca%d|0: t%d v%2d r%3d u%3d n%d si%7.1f|1: t%d r%3d n%d|2: t%d r%3d n%d si%7.1f|d%d%d%d st%d wo%4.0f tu%u|P %4.0f %4.0f n%.2f\n", t0 / FS, P[p].on, P[p].C ? "B" : " ", P[p].best, dbs[0], dbs[1], m.known, m.heard[0], m.heard[1], m.silent[0] / MS, m.silent[1] / MS, m.tips[0], m.tips[1], m.other, m.stays, m.shown, m.came,
                       m.cam[0].told, m.cam[0].votes, m.cam[0].run, m.cam[0].unlike, m.cam[0].seen, m.cam[0].sight / MS, m.cam[1].told, m.cam[1].run, m.cam[1].seen, m.cam[2].told, m.cam[2].run, m.cam[2].seen, m.cam[2].sight / MS, m.doubt, m.trying, m.tried, m.strange, m.without / MS, log.turned, pw[0], pw[1], nr);
            }
#endif
            for (int q = 0; q < 2; q++) { X[q].cam.all++; X[q].cam.good += dbs[q] > 10; }
            if (P[p].judge && P[p].und) { R->und += k; R->und_lost += dbs[0] < 8 ? k : 0; }
            else if (P[p].judge) {
                R->judged += k;
                if (dbs[0] < 8) {
                    if (!st.in) { memset(&st, 0, sizeof st); st.in = 1; st.first = t0; st.kind = kind; st.event = when; st.meanwhile = last_mean; }
                    R->lost += k; st.lost += k; st.last = t1; st.good = 0; if (dbs[1] > 8) { R->theirs += k; st.theirs += k; }
                } else if (st.in && (st.good += k) > APART) end_stretch(&st, R, say);
            }
            if (P[p].show) { R->show += k; R->shown += dbs[1] > 8 ? k : 0; }
            /* the decoder: at the end of each camera's field, what it said at the end of the last one is told */
            for (int q = 0; q < 2; q++) {
                cam_t *const y = &X[q].cam;
                while (t1 >= y->next) {
                    if (y->pend) { null4_lines(&m, y->line0, y->tl, y->tf, y->ts); if (say > 2) printf("%9.4f s  told: %s\n", t1 / FS, q ? "the other one's lines" : "our lines"); y->pend = 0; }
                    const double e0 = gau(&y->d), e1 = gau(&y->d), e2 = gau(&y->d), skip = uni(&y->d);
                    y->streak = y->good > 0.8 * y->all && y->all > 90 * 2048 / k * 9 / 10 ? y->streak + 1 : 0; y->good = y->all = 0;
                    if (y->streak >= 3 && skip > 0.04) { y->pend = 1; y->line0 = pos0 + (uint32_t)(int64_t)llround(y->next + EDGE + e0); y->tl = (float)(y->line * (1 + 1.5e-6 * e1)); y->tf = 262.5f * y->tl; y->ts = (float)(y->sync * (1 + 0.003 * e2)); }
                    if (!y->half) { y->half = 1; y->next = y->at + LINES * y->line; }
                    else { y->half = 0; y->at += LINES * y->line; y->walk += 0.0105 * gau(&y->w); cam_line(y, y->at); y->next = y->at + 262 * y->line; }
                }
            }
        }
        now += N;
    }
    end_stretch(&st, R, say); R->secs = SECS; R->judged /= FS; R->lost /= FS; R->theirs /= FS; R->show /= FS; R->shown /= FS; R->und /= FS; R->und_lost /= FS;
}

static int worse(const void *a, const void *b) { const double x = ((const res_t *)a)->lost, y = ((const res_t *)b)->lost; return x < y ? 1 : x > y ? -1 : ((const res_t *)a)->seed - ((const res_t *)b)->seed; }
static int sum(int n, char **file)
{
    res_t *r = NULL, S; size_t have = 0, cap = 0; memset(&S, 0, sizeof S);
    for (int k = 0; k < n; k++) { FILE *f = fopen(file[k], "rb"); if (!f) continue; for (;;) { if (have == cap) r = realloc(r, sizeof *r * (cap = cap ? 2 * cap : 256)); if (fread(&r[have], sizeof *r, 1, f) != 1) break; have++; } fclose(f); }
    if (!have) { printf("nothing\n{}\n"); return 1; }
    for (size_t k = 0; k < have; k++) {
        const res_t *a = &r[k]; S.secs += a->secs; S.judged += a->judged; S.lost += a->lost; S.theirs += a->theirs; S.show += a->show; S.shown += a->shown; S.und += a->und; S.und_lost += a->und_lost; S.n50 += a->n50; S.n200 += a->n200; S.n1000 += a->n1000; S.und_ev += a->und_ev;
        for (int j = 0; j < KINDS; j++) { S.ev[j] += a->ev[j]; S.s50[j] += a->s50[j]; S.s200[j] += a->s200[j]; S.s1000[j] += a->s1000[j]; S.evl[j] += a->evl[j]; }
        for (int j = 0; j < 4; j++) S.meanwhile[j] += a->meanwhile[j];
    }
    const double h = S.judged / 3600;
    printf("%zu scenarios, %.2f hours of signal, %.2f hours judged\n", have, S.secs / 3600, h);
    printf("the picture was not there in %.3f %% of the judged time, %.3f %% with the other one's instead\n", 100 * S.lost / S.judged, 100 * S.theirs / S.judged);
    printf("stretches an hour judged: over 50 ms %.1f, over 200 ms %.1f, over 1 s %.1f\n", S.n50 / h, S.n200 / h, S.n1000 / h);
    printf("ours off for more than 1.2 s: the other one's picture in %.1f %% of the time it could be there (%.2f hours)\n", 100 * S.shown / (S.show + 1e-9), S.show / 3600);
    printf("undecidable who is who: %d returns, %.2f hours, ours not there in %.1f %%\n", S.und_ev, S.und / 3600, 100 * S.und_lost / (S.und + 1e-9));
    printf("\n%-32s %7s %9s %9s %9s %14s\n", "the event before", "events", ">50 ms", ">200 ms", ">1 s", "lost s an event");
    for (int j = 0; j < KINDS; j++) if (S.ev[j] || S.s50[j]) {
        if (j == 0) printf("ours is back, the other one is on:\n");
        if (j == ALONE_GOING) printf("\n");
        if (S.ev[j]) printf("%-32s %7d %7.2f %% %7.2f %% %7.2f %% %14.4f\n", KIND[j], S.ev[j], 100.0 * S.s50[j] / S.ev[j], 100.0 * S.s200[j] / S.ev[j], 100.0 * S.s1000[j] / S.ev[j], S.evl[j] / S.ev[j]);
        else printf("%-32s %7s %7d   %7d   %7d   %12.2f s\n", KIND[j], "", S.s50[j], S.s200[j], S.s1000[j], S.evl[j]);
    }
    if (S.meanwhile[0]) printf("%-32s %7d %7.2f %% %7.2f %% %7.2f %%   (in the above: the other one had gone and come while ours was away)\n", "anew, the other one gone too", S.meanwhile[0], 100.0 * S.meanwhile[1] / S.meanwhile[0], 100.0 * S.meanwhile[2] / S.meanwhile[0], 100.0 * S.meanwhile[3] / S.meanwhile[0]);
    qsort(r, have, sizeof *r, worse);
    printf("\nthe worst scenarios:   seed  lost s  of judged  the other one's   longest stretch, and the event before it\n");
    for (size_t k = 0; k < have && k < 10; k++) printf("                    %7d  %6.2f     %6.2f           %6.2f   %6.0f ms at %7.3f s: %s\n", r[k].seed, r[k].lost, r[k].judged, r[k].theirs, r[k].longest, r[k].longest_at, KIND[r[k].longest_kind]);
    int ra = 0, r50 = 0, r200 = 0, r1000 = 0, ga = 0, g200 = 0; for (int j = 0; j < 12; j++) { if (j & 2) { ra += S.ev[j]; r50 += S.s50[j]; r200 += S.s200[j]; r1000 += S.s1000[j]; } else { ga += S.ev[j]; g200 += S.s200[j]; } }
    printf("{\"scenarios\":%zu,\"hours\":%.3f,\"judged_h\":%.3f,\"lost_pct\":%.4f,\"theirs_pct\":%.4f,\"per_h_50ms\":%.2f,\"per_h_200ms\":%.2f,\"per_h_1s\":%.2f,\"other_shown_pct\":%.2f,\"und_returns\":%d,\"und_lost_pct\":%.2f,\"anew_returns\":%d,\"anew_50ms_pct\":%.2f,\"anew_200ms_pct\":%.2f,\"anew_1s_pct\":%.2f,\"going_returns\":%d,\"going_200ms_pct\":%.3f,\"worst_seed\":%d,\"worst_lost_s\":%.2f}\n",
           have, S.secs / 3600, h, 100 * S.lost / S.judged, 100 * S.theirs / S.judged, S.n50 / h, S.n200 / h, S.n1000 / h, 100 * S.shown / (S.show + 1e-9), S.und_ev, 100 * S.und_lost / (S.und + 1e-9), ra, 100.0 * r50 / (ra ? ra : 1), 100.0 * r200 / (ra ? ra : 1), 100.0 * r1000 / (ra ? ra : 1), ga, 100.0 * g200 / (ga ? ga : 1), r[0].seed, r[0].lost);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc > 2 && !strcmp(argv[1], "sum")) return sum(argc - 2, argv + 2);
    tables(); res_t R;
    if (argc > 6 && !strcmp(argv[1], "run")) {
        const time_t begin = time(NULL), end = begin + atoi(argv[4]); const int first = atoi(argv[2]), step = atoi(argv[3]), most = atoi(argv[5]); FILE *f = fopen(argv[6], "wb"); if (!f) return 1;
        for (int k = 0; k < most && time(NULL) + (k ? (time(NULL) - begin) / k : 0) <= end; k++) { scenario(first + k * step, &R, 0); fwrite(&R, sizeof R, 1, f); fflush(f); }
        fclose(f); return 0;
    }
    if (argc > 2 && !strcmp(argv[1], "one")) {
        if (argc > 4) { g_from = atof(argv[3]); g_to = atof(argv[4]); } if (argc > 5) g_every = atoi(argv[5]);
        scenario(atoi(argv[2]), &R, argc > 6 ? atoi(argv[6]) : 1);
        printf("judged %.2f s, not there %.3f s (%.2f s with the other one's picture); the other one's while ours was off: %.2f of %.2f s; undecidable %.2f s\n", R.judged, R.lost, R.theirs, R.shown, R.show, R.und);
        return 0;
    }
    fprintf(stderr, "two run <first> <step> <seconds> <most> <file> | two sum <file> ... | two one <seed>\n"); return 2;
}
