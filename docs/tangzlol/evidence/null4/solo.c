// SPDX-License-Identifier: AGPL-3.0-or-later
/* solo.c: tries to take the picture away from a pilot who is ALONE on the channel. For any version of null4.c: it calls only null4_reset(), null4_gap() and
 * null4_iq(), in the viewer's order and with its frames (3966 samples), and looks at no field of null4_t. (With -DPEEK, for one.sh's PEEK=1, it prints some of b2's.)
 *
 *   gcc -O3 -march=native -std=gnu11 -Dmrc4_sum=tree_mrc4_sum -c mods/analog/view/mrc4.c -o m4.o        (a faster one with the same results stands in for it, see below)
 *   gcc -O3 -march=native -std=gnu11 -Wno-psabi -Imods/analog/view docs/tangzlol/evidence/null4/solo.c mods/analog/view/null4.c m4.o -lm -o solo
 *   solo -run <seconds> <first seed> <step> [scenarios]    runs seeds first, first + step, ... and prints a line "R ..." each
 *   solo -run @<file> <first> <step>                       the seeds in that file (one a line): its first-th (from 0), first + step-th, ...
 *   solo -sum <file> ...                                   the table, the ten worst and a line of JSON from such lines
 *   solo -one <seed> [from to]                             one scenario with its events and the stretches without a picture; from..to seconds: every piece
 *
 * The signal: tables of whole frames of five cameras (NTSC and PAL, with real field syncs), FM noise and Gaussian noise; Rician channels to four antennas; the radio's gain; 8 bits
 * with the dump engine's bias. All that is random in it comes from the seed alone, never from what null4.c answers. */
#include <immintrin.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "mrc4.h"
#include "null4.h"
#ifndef LINES_TOLD                    /* with -DLINES_TOLD: 0.4.0-b2 and before, whose null4.c is told the lines that the decoder sees */
#define null4_lines(m, line0, line, field, sync) ((void)(m))
#endif
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define RATE   15360000.0
#define MS     (RATE / 1000)
#define FRAME  3966             /* samples a call: the viewer's frames with four antennas */
#define PIECE  2048             /* null4_iq cuts them into 2048 and 1918; what is judged is cut the same way */
#define DC     3
#define SYNC   0.513            /* radians a sample */
#define FAIR   12.0             /* dB that the best four weights give, from which a piece counts */
#define DARK   8.0              /* dB of ours in the combined samples under which it is lost */
#define SETTLE (30 * MS)        /* after ours came on */
#define GRACE  (1500 * MS)      /* after the second pilot has left for good: counted apart */
enum { NW = 10, TABN = 1 << 17, GN = 1 << 18, PICS = 6, NEVER_S = 1 << 20 };
#define NEVER ((int64_t)1 << 60)

typedef struct { uint64_t s; } rng_t;
static double U(rng_t *r) { r->s ^= r->s << 13; r->s ^= r->s >> 7; r->s ^= r->s << 17; return (double)(r->s >> 11) / 9007199254740992.0; }
static void sow(rng_t *r, uint64_t a, uint64_t b) { r->s = (a + 1) * 0x9E3779B97F4A7C15ull ^ (b + 1) * 0xC2B2AE3D27D4EB4Full; if (!r->s) r->s = 1; for (int k = 0; k < 20; k++) U(r); }
static double G(rng_t *r) { double u = U(r), v = U(r); if (u < 1e-300) u = 1e-300; return sqrt(-2 * log(u)) * cos(2 * M_PI * v); }
static double LU(rng_t *r, double lo, double hi) { return lo * pow(hi / lo, U(r)); }
static double UU(rng_t *r, double lo, double hi) { return lo + (hi - lo) * U(r); }
static double now_s(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + 1e-9 * (double)t.tv_nsec; }

/* ---- tables */
typedef struct { int M, half, first2; double line, lines_field; float *r, *i; } pic_t;     /* a frame; half lines a field; where the second field's line 0 is */
static pic_t g_pic[PICS];
static float *g_gauss, *g_fm[2], *g_gn[2], g_cs[4096 + 1024];
static void pic_make(pic_t *p, int pal, int style)
{
    p->line = pal ? 983.04 : 976.0 + 4.0 / 21; p->half = pal ? 625 : 525; p->M = pal ? 614400 : 512500; p->lines_field = p->half / 2.0;
    p->first2 = (int)lrint(ceil(p->lines_field) * p->line);
    const int n = p->M, broad = pal ? 5 : 6, eq = pal ? 10 : 12, pre = p->half - (pal ? 5 : 6), blank_to = pal ? 46 : 34; const uint32_t seed = 11u + 977u * (uint32_t)style;
    static const double at[4] = { -0.70, -0.35, -0.62, -0.20 }; const double blank = at[style & 3];
    double *v = malloc(sizeof *v * (size_t)n);
    for (int k = 0; k < n; k++) {
        const double H = k / (p->line / 2); const int h = (int)H, hf = h >= p->half ? h - p->half : h, ln = h / 2; const double fh = H - h, frac = H / 2 - ln; double l = 0;
        if (hf < broad) l = fh < 0.854 ? -SYNC : 0;
        else if (hf < eq || hf >= pre) l = fh < 0.0724 ? -SYNC : 0;
        else if (frac < 0.0739) l = -SYNC;
        else if (frac >= 0.147 && frac <= 0.975 && hf >= blank_to) {
            const int lf = hf / 2; const uint32_t col = (uint32_t)(frac * 24), g = (seed + col * 2654435761u + (uint32_t)(lf / 7) * 40503u) * 2246822519u; const double c = (g >> 20 & 255) / 255.0;
            if (style == 0 || style == 3) l = SYNC * 2.4 * c;
            else if (style == 1) l = lf < 120 ? SYNC * (1.9 - 0.2 * frac) : SYNC * (0.3 + 0.8 * c);                /* sky over ground */
            else l = SYNC * (c > 0.97 ? 2.2 : 0.06 + 0.08 * c);                                                     /* dark, with some letters */
            if (style & 1) l += 0.12 * sin(1.46429 * k);                                                           /* colour */
        } else if ((style & 1) && frac > 0.085 && frac < 0.125 && hf >= 2 * 9) l = 0.12 * sin(1.46429 * k);
        v[k] = l;
    }
    double sum = 0; for (int k = 0; k < n; k++) sum += 0.25 * v[(k + n - 1) % n] + 0.5 * v[k] + 0.25 * v[(k + 1) % n] + blank;
    const double fix = (rint(sum / (2 * M_PI)) * 2 * M_PI - sum) / n;
    p->r = _mm_malloc(sizeof(float) * (size_t)(n + PIECE + 64), 64); p->i = _mm_malloc(sizeof(float) * (size_t)(n + PIECE + 64), 64);
    double ph = 0; for (int k = 0; k < n; k++) { p->r[k] = (float)cos(ph); p->i[k] = (float)sin(ph); ph += 0.25 * v[(k + n - 1) % n] + 0.5 * v[k] + 0.25 * v[(k + 1) % n] + blank + fix; if (ph > 1e3 || ph < -1e3) ph = fmod(ph, 2 * M_PI); }
    for (int k = 0; k < PIECE + 64; k++) { p->r[n + k] = p->r[k]; p->i[n + k] = p->i[k]; }
    free(v);
}
static void tables(void)
{
    rng_t r; sow(&r, 1, 1);
    for (int k = 0; k < 4096 + 1024; k++) g_cs[k] = (float)cos(2 * M_PI * k / 4096);
    g_gauss = _mm_malloc(sizeof(float) * (GN + 8 * PIECE + 64), 64);
    for (int k = 0; k < GN; k++) g_gauss[k] = (float)G(&r);
    memcpy(g_gauss + GN, g_gauss, sizeof(float) * (8 * PIECE + 64));
    for (int j = 0; j < 2; j++) { g_fm[j] = _mm_malloc(sizeof(float) * (TABN + PIECE + 64), 64); g_gn[j] = _mm_malloc(sizeof(float) * (TABN + PIECE + 64), 64); }
    double ph = 0; for (int k = 0; k < TABN; k++) { ph += (U(&r) - 0.5) * 1.4; g_fm[0][k] = (float)cos(ph); g_fm[1][k] = (float)sin(ph); }      /* as null4_test.c's `noise` */
    double h[2][3] = { { 0 } }, p = 0; for (int k = 0; k < TABN; k++) for (int j = 0; j < 2; j++) { h[j][2] = h[j][1]; h[j][1] = h[j][0]; h[j][0] = G(&r); g_gn[j][k] = (float)(0.7 * h[j][0] + 0.9 * h[j][1] + 0.7 * h[j][2]); p += g_gn[j][k] * (double)g_gn[j][k]; }
    const float g = (float)(1 / sqrt(p / TABN)); for (int j = 0; j < 2; j++) { for (int k = 0; k < TABN; k++) g_gn[j][k] *= g; memcpy(g_gn[j] + TABN, g_gn[j], sizeof(float) * (PIECE + 64)); memcpy(g_fm[j] + TABN, g_fm[j], sizeof(float) * (PIECE + 64)); }
    for (int k = 0; k < 4; k++) pic_make(&g_pic[k], 0, k);
    pic_make(&g_pic[4], 1, 0); pic_make(&g_pic[5], 1, 1);
}

/* ---- a way to the four antennas: a steady part and ten waves from all round, as nullsim.c's */
typedef struct { double K, fd, los, losd; double amp[4], ph[4], w[4][NW], dir[4][NW]; float hr[4], hi[4]; } chan_t;
static float cs(double turns) { return g_cs[(int)((turns - floor(turns)) * 4096) & 4095]; }
static float sn(double turns) { return g_cs[(((int)((turns - floor(turns)) * 4096) & 4095) + 3072) & 4095]; }
static void chan_at(chan_t *c)
{
    const float los = (float)sqrt(c->K / (c->K + 1)), sc = (float)sqrt(1 / (c->K + 1) / NW);
    for (int a = 0; a < 4; a++) {
        float r = 0, i = 0; for (int j = 0; j < NW; j++) { r += cs(c->w[a][j]); i += sn(c->w[a][j]); }
        c->hr[a] = (float)c->amp[a] * (los * cs(c->ph[a] + c->los) + sc * r); c->hi[a] = (float)c->amp[a] * (los * sn(c->ph[a] + c->los) + sc * i);
    }
}
static void chan_new(chan_t *c, rng_t *r, double kdb, double fd, double spread, int geo)
{
    static const double X[4] = { -0.080, -0.004, 0.004, 0.080 }; const double deg = UU(r, -60, 60), base = U(r); double p = 0;
    c->K = pow(10, kdb / 10); c->fd = fd; c->los = 0; c->losd = 2 * U(r) - 1;
    for (int a = 0; a < 4; a++) { c->amp[a] = pow(10, spread * G(r) / 20); p += c->amp[a] * c->amp[a]; }
    for (int a = 0; a < 4; a++) {
        const double e = 0.6 * G(r) / (2 * M_PI), q = U(r); c->amp[a] /= sqrt(p / 4);
        c->ph[a] = geo ? base + X[a] * sin(deg * M_PI / 180) / 0.0517 + (a == 1 || a == 2 ? 0 : e) + (a == 2 ? q : 0) : q;
        for (int j = 0; j < NW; j++) { c->w[a][j] = U(r); c->dir[a][j] = cos(2 * M_PI * (j + U(r)) / NW); }
    }
    chan_at(c);
}
static void chan_go(chan_t *c, double n)
{
    if (c->fd <= 0) return;
    const double q = c->fd * n / RATE;
    c->los += c->losd * q; c->los -= floor(c->los);
    for (int a = 0; a < 4; a++) for (int j = 0; j < NW; j++) { c->w[a][j] += c->dir[a][j] * q; c->w[a][j] -= floor(c->w[a][j]); }
    chan_at(c);
}

/* ---- a transmitter with its camera */
typedef struct {
    const pic_t *p; double u, e, e0;            /* where in its frame it is; its lines are longer by e */
    float Rr, Ri; int idx, n;                   /* a rotation that keeps its phase going where a sample of the table is left out; the last piece's place */
    chan_t ch; int on; int64_t toggle, since, gone; int anew, elsewhere; double a, to, rate;
    int good, all, runs;                        /* the decoder: this field's samples, and fields that were good in a row */
} tx_t;
static void tx_wave(tx_t *x)                    /* before a piece: the place in the table, the phase going on */
{
    const int M = x->p->M; int k = (int)x->u; if (k >= M) k -= M; if (k < 0) k = 0;
    if (x->n) {
        const int e = (x->idx + x->n) % M;
        if (e != k) { const float ar = x->p->r[e], ai = x->p->i[e], br = x->p->r[k], bi = x->p->i[k], cr = ar * br + ai * bi, ci = ai * br - ar * bi, r = x->Rr * cr - x->Ri * ci, i = x->Rr * ci + x->Ri * cr, g = 1 / sqrtf(r * r + i * i); x->Rr = r * g; x->Ri = i * g; }
    }
    x->idx = k;
}
typedef struct { int64_t due; uint32_t line0; float line, field, sync; } tell_t;

/* ---- bursts */
typedef struct { double duty, lo, hi, db, dbs, fd; int type, dirs; } regime_t;        /* type 0 FM noise, 1 Gaussian, 2 either; dirs 0: each from its own direction, 1, 2: from one, or two */
typedef struct { int64_t from, to; float a; double db; int gauss, off, which; chan_t ch[2], own; } burst_t;

typedef struct {
    uint64_t seed; int second, early, bad; double sig_s, fair_s, lost_s, longest, dark50, grace, grace_longest, taken_s, plain_s, with_s[3]; int n50, n200, n1000, fields, flost, t50, t1000; unsigned turned, pieces, silent, shown; double wall;
} res_t;

/* ---- the sum of what is on the air, in 8 bits: s0 <= k < s1 of a piece */
typedef struct { __m256 p0, dp, q0, dq; const float *r, *i; } src_t;
static inline __attribute__((always_inline)) void mix_n(int8_t *x, const float *nz, float sg, int s0, int s1, const int ns, const src_t *src, float per)
{
    const __m256 vs = _mm256_set1_ps(sg), off = _mm256_set1_ps(-DC * 0.25f);
    for (int b = s0; b < s1; b += 8) {
        const int e = b + 8 < s1 ? b + 8 : s1; const __m256 u = _mm256_set1_ps(((float)b + 4) * per); __m256 P[3], Q[3];
        for (int s = 0; s < ns; s++) { P[s] = src[s].p0 + u * src[s].dp; Q[s] = src[s].q0 + u * src[s].dq; }
        for (int k = b; k < e; k++) {
            __m256 v = off + vs * _mm256_loadu_ps(nz + 8 * k);
            for (int s = 0; s < ns; s++) { v += _mm256_broadcast_ss(src[s].r + k) * P[s]; v += _mm256_broadcast_ss(src[s].i + k) * Q[s]; }
            const __m256i q = _mm256_cvtps_epi32(v); const __m128i w = _mm_packs_epi32(_mm256_castsi256_si128(q), _mm256_extractf128_si256(q, 1));
            _mm_storel_epi64((__m128i *)(void *)(x + 8 * k), _mm_packs_epi16(w, w));
        }
    }
}
static void mix(int8_t *x, const float *nz, float sg, int s0, int s1, int ns, const src_t *src, float per)
{
    switch (ns) { case 0: mix_n(x, nz, sg, s0, s1, 0, src, per); break; case 1: mix_n(x, nz, sg, s0, s1, 1, src, per); break; case 2: mix_n(x, nz, sg, s0, s1, 2, src, per); break; default: mix_n(x, nz, sg, s0, s1, 3, src, per); }
}
static float add8(__m256 v) { float x[8]; _mm256_storeu_ps(x, v); return x[0] + x[1] + x[2] + x[3] + x[4] + x[5] + x[6] + x[7]; }
static __m256 load16(const int16_t *p) { const __m128i x = _mm_loadu_si128((const __m128i *)(const void *)p); return _mm256_cvtepi32_ps(_mm256_insertf128_si256(_mm256_castsi128_si256(_mm_cvtepi16_epi32(x)), _mm_cvtepi16_epi32(_mm_srli_si128(x, 8)), 1)); }
static double energy(const int16_t *yi, const int16_t *yq, int n)
{
    __m256 s = _mm256_setzero_ps(); int k = 0; double d = 0;
    for (; k + 8 <= n; k += 8) { const __m256 a = load16(yi + k), b = load16(yq + k); s += a * a + b * b; }
    for (; k < n; k++) d += (double)yi[k] * yi[k] + (double)yq[k] * yq[k];
    return d + add8(s);
}
/* the energy in y of what is like wave r, i (of size 1) */
static double own(const int16_t *yi, const int16_t *yq, const float *r, const float *i, int n)
{
    __m256 cr = _mm256_setzero_ps(), ci = cr; int k = 0; double dr = 0, di = 0;
    for (; k + 8 <= n; k += 8) { const __m256 a = load16(yi + k), b = load16(yq + k), p = _mm256_loadu_ps(r + k), q = _mm256_loadu_ps(i + k); cr += a * p + b * q; ci += b * p - a * q; }
    for (; k < n; k++) { dr += yi[k] * r[k] + yq[k] * i[k]; di += yq[k] * r[k] - yi[k] * i[k]; }
    dr += add8(cr); di += add8(ci); return n ? (dr * dr + di * di) / n : 0;
}
static double db_of(double o, double all) { const double rest = all - o; return 10 * log10((o + 1e-9) / ((rest > all * 1e-5 ? rest : all * 1e-5) + 1e-9)); }

/* what the best four weights give of h over noise N and up to two others */
typedef struct { float r[4], i[4]; } vec_t;
static void ip(const vec_t *u, const vec_t *v, double N, double *r, double *i) { double a = 0, b = 0; for (int k = 0; k < 4; k++) { a += u->r[k] * v->r[k] + u->i[k] * v->i[k]; b += u->r[k] * v->i[k] - u->i[k] * v->r[k]; } *r = a / N; *i = b / N; }
static double best(const vec_t *h, const vec_t *o, int no, double N)
{
    double hh, x; ip(h, h, N, &hh, &x); if (!no) return 10 * log10(hh + 1e-9);
    double hpr, hpi, pp; ip(h, &o[0], N, &hpr, &hpi); ip(&o[0], &o[0], N, &pp, &x); double b = hh - (hpr * hpr + hpi * hpi) / (1 + pp);
    if (no > 1) {
        double hqr, hqi, pqr, pqi, qq; ip(h, &o[1], N, &hqr, &hqi); ip(&o[0], &o[1], N, &pqr, &pqi); ip(&o[1], &o[1], N, &qq, &x);
        const double r = hqr - (hpr * pqr - hpi * pqi) / (1 + pp), i = hqi - (hpr * pqi + hpi * pqr) / (1 + pp), q = qq - (pqr * pqr + pqi * pqi) / (1 + pp);
        b -= (r * r + i * i) / (1 + q);
    }
    return 10 * log10(b + 1e-9);
}

/* The tree's mrc4_sum (build.sh renames it), and one with the same result, bit for bit, that takes a quarter of the time: null4.c spends most of its time there. At the start both are
 * compared, and if they ever differ the tree's is used */
void tree_mrc4_sum(const int8_t *s, int n, const int8_t W[8], int dc, int16_t *yi, int16_t *yq);
static int g_slow;
void mrc4_sum(const int8_t *s, int n, const int8_t W[8], int dc, int16_t *yi, int16_t *yq)
{
    if (g_slow) { tree_mrc4_sum(s, n, W, dc, yi, yq); return; }
    int sr = 0, si = 0, k = 0; for (int a = 0; a < 4; a++) { sr += W[2 * a] - W[2 * a + 1]; si += W[2 * a] + W[2 * a + 1]; }
    const int bi = (sr * dc + (sr >= 0 ? 2 : -2)) / 4, bq = (si * dc + (si >= 0 ? 2 : -2)) / 4;
    const __m128i wi = _mm_setr_epi16(W[0], (short)-W[1], W[2], (short)-W[3], W[4], (short)-W[5], W[6], (short)-W[7]), wq = _mm_setr_epi16(W[1], W[0], W[3], W[2], W[5], W[4], W[7], W[6]), vi = _mm_set1_epi32(bi), vq = _mm_set1_epi32(bq);
    for (; k + 4 <= n; k += 4) {
        const __m128i x0 = _mm_cvtepi8_epi16(_mm_loadl_epi64((const __m128i *)(const void *)(s + 8 * k))), x1 = _mm_cvtepi8_epi16(_mm_loadl_epi64((const __m128i *)(const void *)(s + 8 * k + 8))), x2 = _mm_cvtepi8_epi16(_mm_loadl_epi64((const __m128i *)(const void *)(s + 8 * k + 16))), x3 = _mm_cvtepi8_epi16(_mm_loadl_epi64((const __m128i *)(const void *)(s + 8 * k + 24)));
        const __m128i i = _mm_hadd_epi32(_mm_hadd_epi32(_mm_madd_epi16(x0, wi), _mm_madd_epi16(x1, wi)), _mm_hadd_epi32(_mm_madd_epi16(x2, wi), _mm_madd_epi16(x3, wi)));
        const __m128i q = _mm_hadd_epi32(_mm_hadd_epi32(_mm_madd_epi16(x0, wq), _mm_madd_epi16(x1, wq)), _mm_hadd_epi32(_mm_madd_epi16(x2, wq), _mm_madd_epi16(x3, wq)));
        const __m128i y = _mm_packs_epi32(_mm_add_epi32(i, vi), _mm_add_epi32(q, vq));
        _mm_storel_epi64((__m128i *)(void *)(yi + k), y); _mm_storeh_pi((__m64 *)(void *)(yq + k), _mm_castsi128_ps(y));
    }
    for (; k < n; k++) { const int8_t *x = s + 8 * k; int i = bi, q = bq; for (int a = 0; a < 4; a++) { i += W[2 * a] * x[2 * a] - W[2 * a + 1] * x[2 * a + 1]; q += W[2 * a] * x[2 * a + 1] + W[2 * a + 1] * x[2 * a]; } yi[k] = (int16_t)i; yq[k] = (int16_t)q; }
}
static void sums_alike(void)
{
    static int8_t x[8 * 400]; int16_t a[400], b[400], c[400], d[400]; rng_t r; sow(&r, 5, 5);
    for (int t = 0; t < 3000 && !g_slow; t++) {
        int8_t W[8]; int left = 254; for (int j = 0; j < 8; j++) { int v = (int)(U(&r) * (left < 127 ? left + 1 : 128)); left -= v; W[j] = (int8_t)(U(&r) < 0.5 ? -v : v); }
        const int n = 1 + (int)(U(&r) * 399), dc = (int)(4 * U(&r)); for (int j = 0; j < 8 * n; j++) x[j] = (int8_t)(t % 7 ? (int)(U(&r) * 256) - 128 : U(&r) < 0.5 ? -128 : 127);
        mrc4_sum(x, n, W, dc, a, b); tree_mrc4_sum(x, n, W, dc, c, d); if (memcmp(a, c, 2 * (size_t)n) || memcmp(b, d, 2 * (size_t)n)) { g_slow = 1; fprintf(stderr, "this tree's mrc4_sum is another one: it is used as it is, and all takes longer\n"); }
    }
}

/* By strength, as with the setting off: mrc4.c's weights, from every 16th sample, smoothed over frames. What they give of ours is reckoned from the ways, like best() */
typedef struct { float cr[4], ci[4], p[4]; int have, ref; double wr[4], wi[4]; } strength_t;
static void strength(strength_t *m, const int8_t *s, int n)
{
    for (;;) {
        const int r = m->ref; __m256 A = _mm256_setzero_ps(), B = A, C = A;
        for (int k = 0; k < n; k += 16) { const __m128i w = _mm_cvtepi8_epi16(_mm_loadl_epi64((const __m128i *)(const void *)(s + 8 * k))); const __m256 v = _mm256_cvtepi32_ps(_mm256_insertf128_si256(_mm256_castsi128_si256(_mm_cvtepi16_epi32(w)), _mm_cvtepi16_epi32(_mm_srli_si128(w, 8)), 1)); A += v * _mm256_set1_ps(s[8 * k + 2 * r]); B += v * _mm256_set1_ps(s[8 * k + 2 * r + 1]); C += v * v; }
        float a[8], b[8], c[8]; _mm256_storeu_ps(a, A); _mm256_storeu_ps(b, B); _mm256_storeu_ps(c, C); const float g = m->have ? 0.25f : 1;
        for (int j = 0; j < 4; j++) { m->p[j] += g * (c[2 * j] + c[2 * j + 1] - m->p[j]); m->cr[j] += g * (a[2 * j] + b[2 * j + 1] - m->cr[j]); m->ci[j] += g * (a[2 * j + 1] - b[2 * j] - m->ci[j]); }
        m->have = 1; int top = 0; for (int j = 1; j < 4; j++) if (m->p[j] > m->p[top]) top = j;
        if (m->p[top] <= 2 * m->p[r]) break;
        m->ref = top; m->have = 0;
    }
    for (int a = 0; a < 4; a++) { m->wr[a] = m->cr[a]; m->wi[a] = -m->ci[a]; }
}
static double gives(const strength_t *w, const vec_t *h, const vec_t *o, int no, double N)
{
    double own_ = 0, rest = 0, ww = 0; for (int a = 0; a < 4; a++) ww += w->wr[a] * w->wr[a] + w->wi[a] * w->wi[a];
    for (int k = -1; k < no; k++) { const vec_t *v = k < 0 ? h : o + k; double r = 0, i = 0; for (int a = 0; a < 4; a++) { r += w->wr[a] * v->r[a] - w->wi[a] * v->i[a]; i += w->wr[a] * v->i[a] + w->wi[a] * v->r[a]; } if (k < 0) own_ = r * r + i * i; else rest += r * r + i * i; }
    return 10 * log10((own_ + 1e-30) / (rest + N * ww + 1e-30));
}

#ifdef WHY
extern int null4_dbg, null4_nwhy; extern char null4_why[8][200]; extern double null4_t0; extern char null4_tpath[80];
#endif
#ifdef PEEK
static void peek(const null4_t *m)
{
    printf("  heard %d%d known %d silent %.2f %.2f ms tips %d %d other %d stays %.1f without %.1f shown %d", m->heard[0], m->heard[1], m->known, m->silent[0] / MS, m->silent[1] / MS, m->tips[0], m->tips[1], m->other, m->stays / MS, m->without / MS, m->shown);
    printf(" sure %d deaf %d", m->sure, m->deaf);
    for (int c = 0; c < 3; c++) printf(" | %s told %d sight %.1f run %d unl %d votes %d seen %d", c == 0 ? "O" : c == 1 ? "N" : "T", m->cam[c].told, m->cam[c].sight > 4e9 ? -1 : m->cam[c].sight / MS, m->cam[c].run, m->cam[c].unlike, m->cam[c].votes, m->cam[c].seen);
    if (m->doubt || m->trying || m->tried) printf(" | doubt %d trying %d tried %d", m->doubt, m->trying, m->tried);
}
#endif
#ifdef WHY
/* whose lines a record of null4_t's holds: the camera's that is on now (o), or nobody's any more (x); - none. By where a line would begin now */
static char whose_lines(const null4_cam_t *c, uint32_t pos, double u, double line) { if (c->told < 3) return '-'; const double a = remainder((int32_t)(pos - c->line0) - c->over, c->line), b = remainder(u, line), d = remainder(a - b, line); return fabs(d) < 20 ? 'o' : 'x'; }
static int g_causes;
#endif
static uint64_t g_cyc[2];                /* what the signal with its judge and null4.c took */
static int g_mrc;                       /* by strength instead (mrc4_iq), to compare */

static void scenario(uint64_t seed, int say, double pf, double pt, res_t *R)
{
    static null4_t m; static mrc4_t mrc; static int8_t x[8 * FRAME + 64]; static int16_t yi[FRAME + 16], yq[FRAME + 16]; static strength_t by; memset(&by, 0, sizeof by);
    rng_t rp, rc, rn, rd; sow(&rp, seed, 11); sow(&rc, seed, 22); sow(&rn, seed, 33); sow(&rd, seed, 44);      /* the plan; the ways; the noise; the decoder's errors */
    memset(R, 0, sizeof *R); R->seed = seed; const double w0 = now_s();
    #define SAY(...) do { if (say) { printf("%10.4f s  ", (double)t / RATE); printf(__VA_ARGS__); printf("\n"); } } while (0)
    /* What kind of scenario */
    const int second = U(&rp) < 0.5, early = U(&rp) < 0.1, pal = U(&rp) < 0.25, geo = U(&rp) < 0.5;
    const double chaos = second ? UU(&rp, 1.5, 6) * RATE : 0, secs = UU(&rp, 8, 30) + (second ? 1.5 : 0), top = UU(&rp, 25, 70), spread = UU(&rp, 1, 4);
    const double snr = U(&rp) < 0.2 ? UU(&rp, 6, 14) : UU(&rp, 14, 30), sg = pow(10, -(snr - 6) / 20) / sqrt(2);               /* dB of ours over the noise with all four; noise a part, ours being 1 an antenna */
    const int slowgain = U(&rp) < 0.3; const double every = LU(&rp, 0.4, 4) * RATE;       /* from one event to the next, on the average */
    double kdb, fd; { const double v = U(&rp); kdb = v < 0.2 ? UU(&rp, 0, 3) : v < 0.7 ? UU(&rp, 3, 12) : UU(&rp, 12, 40); } fd = U(&rp) < 0.25 ? 0 : LU(&rp, 1, 200);
    const double w_off = U(&rp) < 0.9 ? 0.5 : 0, w_gap = U(&rp) < 0.6 ? 0.1 : 0, w_gain = U(&rp) < 0.5 ? 0.1 : 0, w_weak = U(&rp) < 0.5 ? 0.12 : 0, w_burst = U(&rp) < 0.7 ? 0.15 : 0, w_move = U(&rp) < 0.5 ? 0.1 : 0;
    const uint32_t pos0 = (uint32_t)(U(&rp) * 4294967296.0); const int64_t end = (int64_t)(chaos + secs * RATE), left = (int64_t)chaos, count = second ? left + (int64_t)GRACE : 0;
    R->second = second; R->early = early;
    static tx_t o, b; memset(&o, 0, sizeof o); memset(&b, 0, sizeof b);
    for (int q = 0; q < 2; q++) {
        tx_t *const c = q ? &b : &o; c->p = &g_pic[pal ? 4 + (int)(2 * U(&rp)) : (int)(4 * U(&rp))]; if (q && U(&rp) < 0.15) c->p = &g_pic[(int)(PICS * U(&rp))];
        c->u = U(&rp) * c->p->M; c->e0 = c->e = UU(&rp, -50e-6, 50e-6); c->Rr = 1; c->toggle = NEVER; c->a = c->to = 1; c->rate = 0.05;
    }
    const double fd_main = fd, fdc = LU(&rp, 20, 200);
    chan_new(&o.ch, &rc, second ? UU(&rp, 0, 10) : kdb, second ? fdc : fd, spread, geo); chan_new(&b.ch, &rc, UU(&rp, 0, 10), fdc, spread, geo);
    int64_t t = 0, next = second ? left + (int64_t)(LU(&rp, 0.05, 2) * RATE) : (int64_t)(LU(&rp, 0.02, 2) * RATE); int main_ = !second;
    if (early) { o.toggle = (int64_t)(LU(&rp, 30, 2000) * MS); }
    else o.on = 1;
    if (second) { b.a = b.to = pow(10, UU(&rp, -10, 10) / 20); if (U(&rp) < 0.3) b.on = 1; else b.toggle = (int64_t)(LU(&rp, 5, 1000) * MS); if (b.on) b.toggle = (int64_t)(LU(&rp, 20, 2000) * MS); if (!early) o.toggle = (int64_t)(LU(&rp, 50, 3000) * MS); }
    regime_t g; burst_t B; memset(&B, 0, sizeof B); B.from = B.to = NEVER;
    #define REGIME(must) do { const double v_ = U(&rp), c_ = LU(&rp, 0.1, 200), s_ = LU(&rp, 1, 10); g.duty = v_ < 0.2 && !(must) ? 0 : LU(&rp, 0.01, 0.6); g.lo = fmax(0.1, c_ / s_); g.hi = fmin(200, c_ * s_); g.db = UU(&rp, -10, 15); g.dbs = U(&rp) < 0.5 ? 0 : UU(&rp, 0, 5); \
        g.type = U(&rp) < 0.55 ? 0 : U(&rp) < 0.6 ? 1 : 2; g.dirs = U(&rp) < 0.4 ? 0 : U(&rp) < 0.5 ? 1 : 2; g.fd = U(&rp) < 0.5 ? 0 : LU(&rp, 0.5, 50); \
        if (g.duty > 0) SAY("bursts: %s, %.2f to %.1f ms, %.0f %% of the time, %+.0f +- %.0f dB, from %s, %.1f Hz", g.type == 0 ? "FM noise" : g.type == 1 ? "Gaussian noise" : "FM or Gaussian noise", g.lo, g.hi, 100 * g.duty, g.db, g.dbs, g.dirs == 0 ? "anywhere" : g.dirs == 1 ? "one place" : "two places", g.fd); else SAY("no bursts"); } while (0)
    #define BURST_NEXT(at) do { if (g.duty > 0) { const double l_ = LU(&rn, g.lo, g.hi) * MS, w_ = fmax(0.16 * MS, l_ * (1 / g.duty - 1) * 2 * U(&rn)); B.from = (at) + (int64_t)w_; B.to = B.from + (int64_t)l_; B.db = fmax(-10, fmin(15, g.db + g.dbs * (2 * U(&rn) - 1))); B.a = (float)pow(10, B.db / 20); \
        B.gauss = g.type == 1 || (g.type == 2 && U(&rn) < 0.5); B.off = (int)(U(&rn) * TABN); B.which = g.dirs == 2 ? U(&rn) < 0.5 : 0; if (g.dirs == 0) { chan_new(&B.own, &rc, 10, g.fd, spread, geo); } } else B.from = B.to = NEVER; } while (0)
    if (say) printf("seed %llu: %s%s, %s, %.0f dB over the noise, K %.0f dB, %.0f Hz, the strongest antenna to %.0f of 127%s, %.1f s\n", (unsigned long long)seed, second ? "a second pilot for the first seconds" : "alone from the start", early ? ", bursts before ours is ever there" : "", pal ? "PAL" : "NTSC", snr, kdb, fd, top, slowgain ? ", the gain comes down slowly" : "", (double)end / RATE);
    REGIME(early); for (int k = 0; k < 2; k++) chan_new(&B.ch[k], &rc, 10, g.fd, spread, geo);
    BURST_NEXT(t); if (early && U(&rp) < 0.5) { const int64_t l = B.to - B.from; B.from = 0; B.to = l; }
    double agc = 0, gs = 1, gain_was = 0; null4_reset(&m); mrc4_reset(&mrc); mrc.dc = DC; null4_log_t nlog; memset(&nlog, 0, sizeof nlog);
    tell_t q[8]; int nq = 0; const double wander = sqrt(2.5e-13);                          /* the recording's camera: a line's length wanders by that a line (samples) */
    /* a stretch without a picture: from its first lost piece on, until 2 ms of pieces in a row more were good than lost */
    int level = 0; int64_t from = 0, last = 0; double dark = 0, fair_in = 0; int npc = 0, nburst = 0, nplain = 0; null4_log_t lg0 = { 0 }; double sum_got = 0; double chaos_dark = 0; int fair_f = 0, lost_f = 0, all_f = 0, clean_f = 1; int64_t came_dbg = 0; struct { int64_t f, t; double db; int g; } hist[4] = { { 0 } };
    #define STRETCH_END() do { if (npc) { CAUSE(); if (from >= count) { R->longest = fmax(R->longest, dark); if (dark > 0.05) { R->n50++; R->dark50 += dark; R->t50 += 2 * nplain > npc; } R->n200 += dark > 0.2; R->n1000 += dark > 1; R->t1000 += dark > 1 && 2 * nplain > npc; } else { chaos_dark = fmax(chaos_dark, dark); } \
        if (say && dark > 0.003) { printf("%10.4f s  %s%.4f s to %.4f s, %.1f ms in all: %.1f dB on the average, bursts in %.0f %% of it, by strength ours was there in %.0f %%; ours on since %.4f s; the log: silent %u, with %u, shown %u of %u pieces, turned %u", (double)t / RATE, from >= count ? "NO PICTURE from " : "(no picture, not counted: the second pilot has just left) ", (double)from / RATE, (double)last / RATE, dark * 1e3, sum_got / npc, 100.0 * nburst / npc, 100.0 * nplain / npc, (double)came_dbg / RATE, nlog.silent - lg0.silent, nlog.with - lg0.with, nlog.shown - lg0.shown, nlog.pieces - lg0.pieces, nlog.turned - lg0.turned); \
          PRINT_WHY(); printf("; bursts:"); for (int k_ = 0; k_ < 4; k_++) if (hist[k_].t) printf(" %.4f+%.1fms %+.0fdB%s", (double)hist[k_].f / RATE, (double)(hist[k_].t - hist[k_].f) / MS, hist[k_].db, hist[k_].g ? "G" : ""); printf("\n"); } } npc = 0; level = 0; dark = 0; } while (0)

#ifdef WHY
    #define CAUSE() do { if (g_causes && dark > 0.05 && from >= count) { char a_[200] = "none", e_[200] = "none"; for (int k_ = 8; k_ > 0; k_--) if (nwhy0 - k_ >= 0 && nwhy0 - k_ >= null4_nwhy - 1000000) { const char *w_ = why0[(nwhy0 - k_) & 7]; if (!strstr(w_, "forgotten") && !strstr(w_, "told:") && atof(w_) > (double)from / RATE - 0.0008) snprintf(a_, sizeof a_, "%s", strchr(w_, ' ') + 1); } \
        for (int k_ = 8; k_ > 0; k_--) if (null4_nwhy - k_ >= nwhy0) { const char *w_ = null4_why[(null4_nwhy - k_) & 7]; if (!strstr(w_, "forgotten") && !strstr(w_, "told:") && atof(w_) > (double)last / RATE - 0.0008) snprintf(e_, sizeof e_, "%s", strchr(w_, ' ') + 1); } \
        a_[strcspn(a_, ":(")] = 0; e_[strcspn(e_, ":(")] = 0; printf("CAUSE\t%llu\t%d\t%.4f\t%.3f\t%s\t%s\t%.0f\t%.0f\t%s\t%s\n", (unsigned long long)seed, second, (double)from / RATE, dark, a_, st0, 100.0 * nburst / npc, 100.0 * nplain / npc, br0 ? "burst" : "no burst", e_); } } while (0)
    int nwhy0 = 0, br0 = 0; char why0[8][200], st0[160] = "", st1[160] = "";
    #define PRINT_WHY() do { printf("\n              before it:"); for (int k_ = 5; k_ > 0; k_--) if (nwhy0 - k_ >= 0) printf(" [%s]", why0[(nwhy0 - k_) & 7]); printf("\n              by now:"); for (int k_ = 5; k_ > 0; k_--) if (null4_nwhy - k_ >= nwhy0) printf(" [%s]", null4_why[(null4_nwhy - k_) & 7]); printf("\n             "); } while (0)
#else
    #define PRINT_WHY() do { } while (0)
    #define CAUSE() do { } while (0)
#endif
    uint64_t c0 = __rdtsc();
    while (t < end) {
        /* the plan */
        if (!main_ && t >= left) { main_ = 1; if (b.on) SAY("the second pilot leaves for good"); b.on = 0; b.toggle = NEVER; o.ch.fd = fd_main; o.ch.K = pow(10, kdb / 10); chan_at(&o.ch); SAY("from here on alone: K %.0f dB, %.0f Hz; it counts from %.4f s", kdb, fd_main, (double)count / RATE); if (o.on) o.toggle = NEVER; }
        uint32_t lost = 0;
        if (main_ && t >= next) {
            next = t + (int64_t)(every * -log(1 - 0.999 * U(&rp)));
            double v = U(&rp) * (w_off + w_gap + w_gain + w_weak + w_burst + w_move + 1e-9);
            const double dur = LU(&rp, 1, 15000), z1 = U(&rp), z2 = U(&rp), z3 = U(&rp), z4 = U(&rp);
            if ((v -= w_off) < 0) { if (o.on && o.toggle == NEVER) { o.toggle = t + (int64_t)(z1 * FRAME); o.anew = z2 < 0.5; o.elsewhere = z3 < 0.5; o.gone = (int64_t)(dur * MS); SAY("ours goes off for %.1f ms, and comes back %s, %s", dur, o.anew ? "switched on anew" : "with its camera going on", o.elsewhere ? "elsewhere" : "where it is then"); } }
            else if ((v -= w_gap) < 0) { lost = (uint32_t)(LU(&rp, 1, 1000) * MS); SAY("%.1f ms of samples are missing", lost / MS); }
            else if ((v -= w_gain) < 0) { gs = pow(10, UU(&rp, -6, fmin(6, 20 * log10(110 / top))) / 20); SAY("the gain steps to %+.1f dB", 20 * log10(gs)); }
            else if ((v -= w_weak) < 0) { if (o.to < 1 || !o.on) { o.to = 1; } else o.to = pow(10, -UU(&rp, 3, 20) / 20); o.rate = 2048 / (LU(&rp, 1, 500) * MS); SAY("ours is to be %.1f dB weaker", -20 * log10(o.to)); if (o.to < 1 && z4 < 0.8) next = t + (int64_t)(LU(&rp, 20, 1500) * MS); }
            else if ((v -= w_burst) < 0) { REGIME(0); for (int k = 0; k < 2; k++) chan_new(&B.ch[k], &rc, 10, g.fd, spread, geo); if (t < B.from || B.from == NEVER) BURST_NEXT(t); }
            else { o.ch.fd = U(&rp) < 0.25 ? 0 : LU(&rp, 1, 200); o.ch.K = pow(10, (z1 < 0.2 ? UU(&rp, 0, 3) : z1 < 0.7 ? UU(&rp, 3, 12) : UU(&rp, 12, 40)) / 10); chan_at(&o.ch); SAY("it moves: K %.0f dB, %.0f Hz", 10 * log10(o.ch.K), o.ch.fd); }
        }
        /* what the decoder told, one field late: the viewer hands it on before the samples */
        for (int k = 0; k < nq; ) if (q[k].due <= t) { if (!g_mrc) null4_lines(&m, q[k].line0, q[k].line, q[k].field, q[k].sync); q[k] = q[--nq]; } else k++;
        if (lost) {
            if (!g_mrc) null4_gap(&m, lost);
            tx_t *const c[2] = { &o, &b };
            for (int k = 0; k < 2; k++) {
                c[k]->u += lost / (1 + c[k]->e); c[k]->n = 0; c[k]->all += (int)lost; if (lost > 0.2 * c[k]->p->M / 2) c[k]->runs = 0; while (c[k]->u >= c[k]->p->M) { c[k]->u -= c[k]->p->M; c[k]->runs = 0; }
                chan_go(&c[k]->ch, lost); if (c[k]->on && c[k]->toggle != NEVER) c[k]->toggle += 0;
            }
            t += lost; clean_f = 0; chan_go(&B.ch[0], lost); chan_go(&B.ch[1], lost); chan_go(&B.own, lost);
            while (B.to <= t) BURST_NEXT(B.to);
        }
        double fair[2], pu[2][2], pe[2][2], kN[2]; vec_t kh[2], koth[2][2]; int kno[2], cnt[2], brs[2], part_o[2]; const float *wo[2][2], *wb[2][2]; int at = 0;
        for (int pc = 0; pc < 2; pc++) {
            const int n = pc ? FRAME - PIECE : PIECE; const float per = 1.0f / (float)n; const int64_t t0 = t + at; int8_t *const xx = x + 8 * at;
            /* who is on, and from which sample to which */
            int cut[10], nc = 0; cut[nc++] = 0; int on0[2], on1[2]; tx_t *const c[2] = { &o, &b };
            for (int k = 0; k < 2; k++) {
                tx_t *const z = c[k]; on0[k] = z->on ? 0 : n; on1[k] = z->on ? n : 0;
                if (z->toggle < t0 + n) {
                    const int s = (int)(z->toggle > t0 ? z->toggle - t0 : 0); cut[nc++] = s;
                    if (z->on) {
                        on1[k] = s; z->on = 0;
                        if (k == 0 && main_) { z->toggle += z->gone; }
                        else { z->toggle += (int64_t)(LU(&rp, 1, 2000) * MS); z->anew = U(&rp) < 0.5; z->elsewhere = U(&rp) < 0.4; if (say) { printf("%10.4f s  %s goes off, until %.4f s, and comes back %s, %s\n", (double)(t0 + s) / RATE, k ? "the second pilot" : "ours", (double)z->toggle / RATE, z->anew ? "switched on anew" : "with its camera going on", z->elsewhere ? "elsewhere" : "where it is then"); } }
                    } else {
                        on0[k] = s; on1[k] = n; z->on = 1; z->since = t0 + s; z->n = 0;
                        if (z->anew) { z->u = U(&rc) * z->p->M; z->e = z->e0 + 5e-6 * G(&rc); const double f = U(&rc); z->Rr = cs(f); z->Ri = sn(f); z->runs = z->good = z->all = 0; }
                        if (z->elsewhere) chan_new(&z->ch, &rc, 10 * log10(z->ch.K), z->ch.fd, spread, geo);
                        if (say) printf("%10.4f s  %s is on%s%s\n", (double)(t0 + s) / RATE, k ? "the second pilot" : "ours", z->anew ? ", switched on anew" : "", z->elsewhere ? ", elsewhere" : "");
                        z->anew = z->elsewhere = 0;
                        if (main_ || (k == 0 && !second)) z->toggle = NEVER; else z->toggle = z->since + (int64_t)(LU(&rp, 20, 3000) * MS);
                    }
                }
            }
            int b0 = n, b1 = 0;
            if (B.from < t0 + n && B.to > t0) { b0 = (int)(B.from > t0 ? B.from - t0 : 0); b1 = (int)(B.to < t0 + n ? B.to - t0 : n); if (b0) cut[nc++] = b0; if (b1 < n) cut[nc++] = b1; }
            chan_t *const bc = g.dirs == 0 ? &B.own : &B.ch[B.which];
            /* the ways at both ends of the piece */
            vec_t h0[3], h1[3]; memset(h0, 0, sizeof h0); memset(h1, 0, sizeof h1);
            for (int k = 0; k < 2; k++) {
                tx_t *const z = c[k]; const double a0 = z->a; z->a += (z->to - z->a) * fmin(1, z->rate); const double a1 = z->a;
                if (on1[k] > on0[k]) tx_wave(z);
                for (int a = 0; a < 4; a++) { h0[k].r[a] = (float)a0 * z->ch.hr[a]; h0[k].i[a] = (float)a0 * z->ch.hi[a]; }
                chan_go(&z->ch, n);
                for (int a = 0; a < 4; a++) { h1[k].r[a] = (float)a1 * z->ch.hr[a]; h1[k].i[a] = (float)a1 * z->ch.hi[a]; }
            }
            if (b1 > b0) { for (int a = 0; a < 4; a++) { h0[2].r[a] = B.a * bc->hr[a]; h0[2].i[a] = B.a * bc->hi[a]; } chan_go(bc, n); for (int a = 0; a < 4; a++) { h1[2].r[a] = B.a * bc->hr[a]; h1[2].i[a] = B.a * bc->hi[a]; } }
            /* the radio's gain: down at once, or within a millisecond; up slowly */
            double lev = 0; for (int a = 0; a < 4; a++) { double v = 2 * sg; if (on1[0] > on0[0]) v += hypot(h0[0].r[a], h0[0].i[a]); if (on1[1] > on0[1]) v += hypot(h0[1].r[a], h0[1].i[a]); if (b1 > b0) v += hypot(h0[2].r[a], h0[2].i[a]); if (v > lev) lev = v; }
            if (agc == 0) agc = lev; else if (lev > agc) agc = slowgain ? agc + 0.2 * (lev - agc) : lev; else agc += 0.02 * (lev - agc);
            double gain = top / agc * gs; if (gain * sg > 12) gain = 12 / sg;
            const int step = gain_was > 0 && fabs(gain / gain_was - 1) > 0.3 && !slowgain ? (int)(U(&rn) * n) : 0; if (step) cut[nc++] = step;       /* a jump of the gain comes somewhere in a piece */
            cut[nc++] = n; for (int i = 1; i < nc; i++) for (int j = i; j > 0 && cut[j] < cut[j - 1]; j--) { const int v = cut[j]; cut[j] = cut[j - 1]; cut[j - 1] = v; }
            const float *const nz = g_gauss + ((int)(U(&rn) * (GN / 8)) * 8);
            const float *wr[3] = { o.p->r + o.idx, b.p->r + b.idx, (B.gauss ? g_gn[0] : g_fm[0]) + ((B.off + (t0 > B.from ? t0 - B.from : 0)) & (TABN - 1)) }, *wi[3] = { o.p->i + o.idx, b.p->i + b.idx, (B.gauss ? g_gn[1] : g_fm[1]) + ((B.off + (t0 > B.from ? t0 - B.from : 0)) & (TABN - 1)) };
            for (int s = 0; s + 1 < nc; s++) if (cut[s + 1] > cut[s]) {
                const int s0 = cut[s], s1 = cut[s + 1]; const float gg = (float)(s0 < step ? gain_was : gain); src_t src[3]; int ns = 0;
                for (int k = 0; k < 3; k++) if (k < 2 ? on0[k] <= s0 && on1[k] >= s1 : b0 <= s0 && b1 >= s1 && b1 > b0) {
                    float P0[8], P1[8], Q0[8], Q1[8]; const float Rr = k < 2 ? c[k]->Rr : 1, Ri = k < 2 ? c[k]->Ri : 0;
                    for (int a = 0; a < 4; a++) {
                        const float r0 = gg * (h0[k].r[a] * Rr - h0[k].i[a] * Ri), i0 = gg * (h0[k].r[a] * Ri + h0[k].i[a] * Rr), r1 = gg * (h1[k].r[a] * Rr - h1[k].i[a] * Ri), i1 = gg * (h1[k].r[a] * Ri + h1[k].i[a] * Rr);
                        P0[2 * a] = r0; P0[2 * a + 1] = i0; Q0[2 * a] = -i0; Q0[2 * a + 1] = r0; P1[2 * a] = r1 - r0; P1[2 * a + 1] = i1 - i0; Q1[2 * a] = i0 - i1; Q1[2 * a + 1] = r1 - r0;
                    }
                    src[ns++] = (src_t){ _mm256_loadu_ps(P0), _mm256_loadu_ps(P1), _mm256_loadu_ps(Q0), _mm256_loadu_ps(Q1), wr[k], wi[k] };
                }
                mix(xx, nz, (float)(gg * sg), s0, s1, ns, src, per);
            }
            /* what the best weights would give, and whether it counts */
            vec_t h, *const oth = koth[pc]; int no = 0; const double fb = (double)(b1 - b0) / n, f2 = (double)(on1[1] - on0[1]) / n, N = 2 * sg * sg + (1.0 / 6) / (gain * gain);
            for (int a = 0; a < 4; a++) { h.r[a] = (h0[0].r[a] + h1[0].r[a]) / 2; h.i[a] = (h0[0].i[a] + h1[0].i[a]) / 2; }
            if (f2 > 0) { for (int a = 0; a < 4; a++) { oth[no].r[a] = (float)sqrt(f2) * (h0[1].r[a] + h1[1].r[a]) / 2; oth[no].i[a] = (float)sqrt(f2) * (h0[1].i[a] + h1[1].i[a]) / 2; } no++; }
            if (b1 > b0) { for (int a = 0; a < 4; a++) { oth[no].r[a] = (float)sqrt(fb) * (h0[2].r[a] + h1[2].r[a]) / 2; oth[no].i[a] = (float)sqrt(fb) * (h0[2].i[a] + h1[2].i[a]) / 2; } no++; }
            const int whole = on0[0] == 0 && on1[0] == n; kh[pc] = h; kno[pc] = no; kN[pc] = N; fair[pc] = whole ? best(&h, oth, no, N) : -99; cnt[pc] = whole && t0 >= o.since + (int64_t)SETTLE && fair[pc] > FAIR && lev * gain < 125; brs[pc] = b1 > b0 ? 1 + B.gauss : 0;      /* 1: FM noise, 2: Gaussian */ part_o[pc] = whole;
            wo[pc][0] = wr[0]; wo[pc][1] = wi[0]; wb[pc][0] = f2 >= 1 ? wr[1] : NULL; wb[pc][1] = wi[1];
            gain_was = gain;
            for (int k = 0; k < 2; k++) {                                                   /* the cameras go on */
                tx_t *const z = c[k]; pu[k][pc] = z->u; pe[k][pc] = z->e; z->n = on1[k] == n ? n : 0;
                z->u += n / (1 + z->e); if (z->u >= z->p->M) z->u -= z->p->M; z->e += wander * sqrt(n / z->p->line) / z->p->line * G(&rc);
            }
            if (B.to <= t0 + n) { memmove(hist + 1, hist, sizeof hist - sizeof hist[0]); hist[0].f = B.from; hist[0].t = B.to; hist[0].db = B.db; hist[0].g = B.gauss; const int64_t e = B.to; BURST_NEXT(e); }
            at += n;
        }
        const uint32_t pos = pos0 + (uint32_t)t;
        strength(&by, x, FRAME); const uint64_t c1 = __rdtsc();
#ifdef WHY
        if (g_causes || say) snprintf(st1, sizeof st1, "O%c N%c T%c%s%s%s\t%s", whose_lines(&m.cam[0], pos, pu[0][0], o.p->line), whose_lines(&m.cam[1], pos, pu[0][0], o.p->line), whose_lines(&m.cam[2], pos, pu[0][0], o.p->line), m.other ? " other" : "", m.shown ? " shown" : "", m.trying ? " trying" : m.tried ? " tried" : "", m.cam[2].told >= 3 ? null4_tpath : "-");
        null4_t0 = (double)t / RATE; null4_dbg = say && null4_t0 >= pf && null4_t0 < pt;
#endif
        if (g_mrc) mrc4_iq(&mrc, x, FRAME, yi, yq); else null4_iq(&m, x, FRAME, pos, DC, yi, yq, &nlog);
        const uint64_t c2 = __rdtsc(); g_cyc[0] += c1 - c0; g_cyc[1] += c2 - c1; c0 = c2;
        at = 0;
        for (int pc = 0; pc < 2; pc++) {
            const int n = pc ? FRAME - PIECE : PIECE; const int64_t t0 = t + at; const double all = energy(yi + at, yq + at, n), got = part_o[pc] ? db_of(own(yi + at, yq + at, wo[pc][0], wo[pc][1], n), all) : -99, his = wb[pc][0] ? db_of(own(yi + at, yq + at, wb[pc][0], wb[pc][1], n), all) : -99, plain = part_o[pc] ? gives(&by, &kh[pc], koth[pc], kno[pc], kN[pc]) : -99;
            if (say && (double)t0 / RATE >= pf && (double)t0 / RATE < pt) {
                printf("%10.4f s  best %5.1f got %5.1f by strength %5.1f%s%s%s", (double)t0 / RATE, fair[pc], got, plain, brs[pc] ? " burst" : "", !cnt[pc] ? " (does not count)" : got < DARK ? " LOST" : "", his > 0 ? " HIS" : "");
#ifdef PEEK
                if (pc) peek(&m);
#endif
                printf("\n");
            }
            /* the decoder, for both cameras: a field that was good in 80 % of its samples; three of them in a row tell where the next one's line 0 is, a field later */
            for (int k = 0; k < 2; k++) {
                tx_t *const z = k ? &b : &o; const double u0 = pu[k][pc], ee = pe[k][pc], u1 = u0 + n / (1 + ee); z->all += n; if ((k ? his : got) > 10) z->good += n;
                const double B1 = u0 < z->p->first2 ? z->p->first2 : z->p->M;
                if (u1 >= B1) {
                    const int good = z->all > 0.9 * z->p->M / 2 && z->good > 0.8 * z->all; z->runs = good ? z->runs + 1 : 0; z->good = z->all = 0;
                    if (z->runs >= 3) {
                        const double miss = U(&rd), e1 = G(&rd), e2 = G(&rd), e3 = G(&rd);
                        if (miss > 0.03 && nq < 8) {
                            const double line = z->p->line * (1 + ee), at0 = (double)t0 + (B1 - u0) * (1 + ee) + e1; const float told = (float)(line * (1 + 4e-6 * e2));
                            q[nq++] = (tell_t){ t0 + (int64_t)(z->p->M / 2) + n, pos0 + (uint32_t)(int64_t)llrint(at0), told, (float)(z->p->lines_field * told), (float)(SYNC * (1 + 0.02 * e3)) };
                        }
                    }
                    if (k == 0) { if (clean_f && all_f > 0.9 * z->p->M / 2 && fair_f > 0.95 * all_f) { R->fields++; R->flost += lost_f > 0.2 * all_f; } fair_f = lost_f = all_f = 0; clean_f = t0 >= count; }
                }
            }
            /* is it lost? */
            all_f += n; fair_f += cnt[pc] ? n : 0;
            if (part_o[pc]) came_dbg = o.since;
            const int c = cnt[pc] && t0 >= left + (second ? (int64_t)SETTLE : 0);
            if (!part_o[pc] && npc) STRETCH_END();
            if (c && npc && from < count && t0 >= count) STRETCH_END();
            if (c) {
                const double s = n / RATE; const int lost_ = got < DARK; if (t0 >= count) { R->fair_s += s; R->lost_s += lost_ ? s : 0; R->taken_s += lost_ && plain >= DARK ? s : 0; R->with_s[brs[pc]] += lost_ ? s : 0; R->plain_s += plain < DARK ? s : 0; } else { R->grace += lost_ ? s : 0; }
                if (lost_) { lost_f += n; if (!npc) { from = t0; dark = fair_in = 0; nburst = 0; sum_got = 0; nplain = 0; lg0 = nlog;
#ifdef WHY
                    if (say || g_causes) { nwhy0 = null4_nwhy; memcpy(why0, null4_why, sizeof why0); snprintf(st0, sizeof st0, "%s", st1); br0 = brs[pc]; }
#endif
                } fair_in += s; dark = fair_in; last = t0 + n; npc++; nburst += brs[pc] > 0; sum_got += got; nplain += plain >= DARK; level += level < 15; }
                else if (npc) { fair_in += s; if (--level <= 0) STRETCH_END(); }
            }
            at += n;
        }
        t += FRAME;
    }
    STRETCH_END();
    R->sig_s = (double)t / RATE; R->grace_longest = chaos_dark; R->turned = nlog.turned; R->pieces = nlog.pieces; R->silent = nlog.silent; R->shown = nlog.shown; R->wall = now_s() - w0;
}

static int by_dark(const void *a, const void *b) { const res_t *x = a, *y = b; return x->dark50 != y->dark50 ? (x->dark50 < y->dark50 ? 1 : -1) : x->lost_s < y->lost_s ? 1 : x->lost_s > y->lost_s ? -1 : 0; }
typedef struct { int n; double sig, fair, lost, longest, dark50, grace, gl, taken, plain, with[3]; int n50, n200, n1000, fields, flost, t50, t1000; } sum_t;
static void add(sum_t *s, const res_t *r) { s->n++; s->sig += r->sig_s; s->fair += r->fair_s; s->lost += r->lost_s; s->longest = fmax(s->longest, r->longest); s->dark50 += r->dark50; s->grace += r->grace; s->gl = fmax(s->gl, r->grace_longest); s->n50 += r->n50; s->n200 += r->n200; s->n1000 += r->n1000; s->fields += r->fields; s->flost += r->flost; s->taken += r->taken_s; s->plain += r->plain_s; s->t50 += r->t50; s->t1000 += r->t1000; for (int k = 0; k < 3; k++) s->with[k] += r->with_s[k]; }
static void row(const char *name, const sum_t *s)
{
    const double h = s->fair / 3600 + 1e-12;
    printf("%-34s %5d %7.2f h %7.2f h %8.3f %% %8.3f %% %8.3f %% %8.3f %% %8.2f s %7.1f %7.1f %7.1f %7.1f\n", name, s->n, s->sig / 3600, s->fair / 3600, 100 * s->lost / (s->fair + 1e-9), 100 * s->taken / (s->fair + 1e-9), 100 * s->plain / (s->fair + 1e-9), 100.0 * s->flost / (s->fields + 1e-9), s->longest, s->n50 / h, s->t50 / h, s->n200 / h, s->n1000 / h);
}
int main(int argc, char **argv)
{
    if (getenv("MRC")) g_mrc = 1;
    if (argc > 4 && !strcmp(argv[1], "-run")) {
        const double lim = atof(argv[2]), t0 = now_s(); const uint64_t first = strtoull(argv[3], NULL, 10); const int step = atoi(argv[4]), most = argc > 5 ? atoi(argv[5]) : 0; tables(); sums_alike(); double avg = 0; res_t r;
        static uint64_t list[100000]; int nl = 0; if (argv[2][0] == '@') { FILE *f = fopen(argv[2] + 1, "r"); unsigned long long v; if (!f) { perror(argv[2] + 1); return 1; } while (nl < 100000 && fscanf(f, "%llu", &v) == 1) list[nl++] = v; fclose(f); }
        for (int k = 0; argv[2][0] == '@' ? (int)first + k * step < nl : most ? k < most : now_s() - t0 + avg / 2 < lim; k++) {
            scenario(nl ? list[(int)first + k * step] : first + (uint64_t)k * (uint64_t)step, 0, 0, 0, &r); avg = (now_s() - t0) / (k + 1);
            printf("R %llu %d %d %.4f %.4f %.5f %.5f %.5f %d %d %d %d %d %.5f %.5f %u %u %u %u %.3f %.5f %.5f %d %d %.5f %.5f %.5f\n", (unsigned long long)r.seed, r.second, r.early, r.sig_s, r.fair_s, r.lost_s, r.longest, r.dark50, r.n50, r.n200, r.n1000, r.fields, r.flost, r.grace, r.grace_longest, r.turned, r.pieces, r.silent, r.shown, r.wall, r.taken_s, r.plain_s, r.t50, r.t1000, r.with_s[0], r.with_s[1], r.with_s[2]); fflush(stdout);
        }
        return 0;
    }
    if (argc > 2 && !strcmp(argv[1], "-one")) { res_t r; tables(); sums_alike(); scenario(strtoull(argv[2], NULL, 10), 1, argc > 4 ? atof(argv[3]) : 1, argc > 4 ? atof(argv[4]) : 0, &r);
        printf("seed %llu: %.2f s of signal, %.2f s in which there could have been a picture, %.3f s of it lost (%.2f %%), the longest stretch %.3f s; over 50 ms: %d, 200 ms: %d, 1 s: %d; fields lost %d of %d; just after the second pilot left %.3f s; %.1f s of work (the signal and its judge %.0f %%, null4 %.0f %%)\n", (unsigned long long)r.seed, r.sig_s, r.fair_s, r.lost_s, 100 * r.lost_s / (r.fair_s + 1e-9), r.longest, r.n50, r.n200, r.n1000, r.flost, r.fields, r.grace, r.wall, 100.0 * g_cyc[0] / (g_cyc[0] + g_cyc[1]), 100.0 * g_cyc[1] / (g_cyc[0] + g_cyc[1])); return 0; }
#ifdef WHY
    if (argc > 2 && !strcmp(argv[1], "-why")) { res_t r; tables(); sums_alike(); g_causes = 1; for (int k = 2; k < argc; k++) scenario(strtoull(argv[k], NULL, 10), 0, 0, 0, &r); return 0; }
#endif
    if (argc > 2 && !strcmp(argv[1], "-sum")) {
        static res_t r[200000]; int n = 0; char l[1024];
        for (int k = 2; k < argc; k++) { FILE *f = fopen(argv[k], "r"); if (!f) continue; while (fgets(l, sizeof l, f) && n < 200000) { res_t z; memset(&z, 0, sizeof z); unsigned long long s; if (sscanf(l, "R %llu %d %d %lf %lf %lf %lf %lf %d %d %d %d %d %lf %lf %u %u %u %u %lf %lf %lf %d %d %lf %lf %lf", &s, &z.second, &z.early, &z.sig_s, &z.fair_s, &z.lost_s, &z.longest, &z.dark50, &z.n50, &z.n200, &z.n1000, &z.fields, &z.flost, &z.grace, &z.grace_longest, &z.turned, &z.pieces, &z.silent, &z.shown, &z.wall, &z.taken_s, &z.plain_s, &z.t50, &z.t1000, &z.with_s[0], &z.with_s[1], &z.with_s[2]) >= 24) { z.seed = s; r[n++] = z; } } fclose(f); }
        if (!n) { printf("no results\n"); return 1; }
        sum_t all = { 0 }, a = { 0 }, s = { 0 }, e = { 0 }; int with = 0, over1 = 0; double wall = 0; for (int k = 0; k < n; k++) { add(&all, &r[k]); add(r[k].second ? &s : &a, &r[k]); if (r[k].early) add(&e, &r[k]); with += r[k].n50 > 0; over1 += r[k].n1000 > 0; wall += r[k].wall; }
        printf("%-34s %5s %9s %9s %10s %10s %10s %10s %10s %31s\n", "", "runs", "signal", "counted", "time lost", "taken (*)", "by", "fields", "longest", "stretches an hour over"); printf("%-34s %5s %9s %9s %10s %10s %10s %10s %10s %7s %7s %7s %7s\n", "", "", "", "", "", "", "strength", "lost", "", "50 ms", "taken", "200 ms", "1 s");
        row("all", &all); row("alone from the start", &a); row("a second pilot at the beginning", &s); row("bursts before ours was ever there", &e);
        printf("(*) lost, although it is there when the antennas are weighed by strength, as with the setting off; \"by strength\": what that loses. In a stretch that is \"taken\" it was there for more than half of it\n"); { const double w = all.with[0] + all.with[1] + all.with[2] + 1e-9; printf("of the time lost, %.0f %% with nobody but ours on the air, %.0f %% during a burst of FM noise, %.0f %% during one of Gaussian noise\n", 100 * all.with[0] / w, 100 * all.with[1] / w, 100 * all.with[2] / w); } printf("scenarios with a stretch over 50 ms: %d of %d, over 1 s: %d. In the 1.5 s after the second pilot left (not in the above): %.2f s lost in all, the longest %.2f s\n", with, n, over1, all.grace, all.gl);
        qsort(r, (size_t)n, sizeof *r, by_dark); printf("the ten worst:\n"); for (int k = 0; k < n && k < 10; k++) printf("  seed %-8llu %s%s  %6.2f s lost of %6.2f s, longest %6.2f s, over 50 ms %d, 200 ms %d, 1 s %d\n", (unsigned long long)r[k].seed, r[k].second ? "second" : "alone ", r[k].early ? " early" : "      ", r[k].lost_s, r[k].fair_s, r[k].longest, r[k].n50, r[k].n200, r[k].n1000);
        const double h = all.fair / 3600 + 1e-12;
        printf("{\"harness\":\"h_solo\",\"scenarios\":%d,\"signal_h\":%.4f,\"counted_h\":%.4f,\"lost_pct\":%.4f,\"fields_lost_pct\":%.4f,\"longest_s\":%.3f,\"per_h_50ms\":%.2f,\"per_h_200ms\":%.2f,\"per_h_1s\":%.2f,\"dark_s_per_h\":%.2f,\"runs_with_50ms\":%d,\"runs_with_1s\":%d,\"taken_pct\":%.4f,\"by_strength_lost_pct\":%.4f,\"per_h_50ms_taken\":%.2f,\"per_h_1s_taken\":%.2f,\"alone_lost_pct\":%.4f,\"second_lost_pct\":%.4f,\"lost_no_burst_pct\":%.4f,\"lost_fm_burst_pct\":%.4f,\"lost_gauss_burst_pct\":%.4f,\"after_second_left_longest_s\":%.3f,\"speed\":%.2f,\"worst\":[", n, all.sig / 3600, all.fair / 3600, 100 * all.lost / (all.fair + 1e-9), 100.0 * all.flost / (all.fields + 1e-9), all.longest, all.n50 / h, all.n200 / h, all.n1000 / h, all.dark50 / h, with, over1, 100 * all.taken / (all.fair + 1e-9), 100 * all.plain / (all.fair + 1e-9), all.t50 / h, all.t1000 / h, 100 * a.lost / (a.fair + 1e-9), 100 * s.lost / (s.fair + 1e-9), 100 * all.with[0] / (all.fair + 1e-9), 100 * all.with[1] / (all.fair + 1e-9), 100 * all.with[2] / (all.fair + 1e-9), all.gl, all.sig / (wall + 1e-9));
        for (int k = 0; k < n && k < 10; k++) printf("%s[%llu,%.3f,%.3f]", k ? "," : "", (unsigned long long)r[k].seed, r[k].dark50, r[k].longest); printf("]}\n"); return 0;
    }
    fprintf(stderr, "solo -run <seconds> <first seed> <step> [scenarios] | -sum <file> ... | -one <seed> [from to]\n"); return 1;
}
