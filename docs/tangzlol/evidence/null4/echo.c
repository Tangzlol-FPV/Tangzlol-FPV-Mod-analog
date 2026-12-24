// SPDX-License-Identifier: AGPL-3.0-or-later
/* echo.c: a pilot whose signal comes over echoes, against any version of null4.c. Only what the viewer uses is used: null4_reset, null4_gap, null4_iq.
 *   gcc -O3 -march=native -ffast-math -std=gnu11 -Imods/analog/view docs/tangzlol/evidence/null4/echo.c mods/analog/view/null4.c mods/analog/view/mrc4.c -lm -o echo
 *   echo run <first seed> <step> <seconds of wall-clock time> <the seed to stop before, 0: none>      a line of numbers a scenario
 *   echo one <seed>                                          its events, and every stretch without a picture that could have been there
 * Options (before the command): -trace <ms from> <ms to>     every piece in between, or with -every n two of 2 n;  -strength: mrc4 (by strength) instead of null4;  -kappa x;  -noother;  -only <us late> <dB> <ms> <dB>: nobody else, one echo, the
 * direct path blocked once, at 0.6 s;  -real (only when built with -DREAL)
 *
 * The signal: cameras (NTSC, some PAL) with field sync, line syncs, burst, chroma and a scene, as FM, held as one byte of phase a sample over a whole frame, a table a path, late by a
 * fraction of a sample where it has to be. Each path has four gains of its own that move (a line of sight with its Doppler, and six scattered waves). Noise, the radio's gain, 8 bits, bias.
 * How it is judged: see judge(). */
#include <complex.h>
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
#include "mrc4.h"
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define FS      15360000.0
#define RATE_   15360000u
#define FRAME   3966            /* samples: as radio.h's RADIO_FRAME_MAX gives for four antennas */
#define PIECE   2048            /* the unit of judgement; the second one of a frame has 1918 */
#define SUB     128             /* samples with constant gains */
#define DEC     4               /* every so many samples are looked at to judge */
#define SYNC    0.513
#define TOLD    9.05            /* samples behind the middle of a line sync's leading edge: there the real decoder, with its filters, says that a line begins (calib jump) */
#define NW      6
#define OWN     4               /* the direct path and three echoes */
#define PATHS   6
typedef double complex cd;
typedef float complex cf;

static double KAPPA = 0.25;     /* what is ours but of another lateness counts so much against the picture; found with the real decoder, see calib */
static double GOOD = 8, COULD = 12, FULL = 10;
static int STRENGTH, NOOTHER, REALDEC, FIELDS; static double TR0 = -1, TR1 = -1; static int EVERY = 1; static double ONLY[4]; static int ONE;

typedef struct { uint64_t s; } rng_t;
static uint64_t nx(rng_t *r) { uint64_t z = (r->s += 0x9E3779B97F4A7C15ull); z = (z ^ z >> 30) * 0xBF58476D1CE4E5B9ull; z = (z ^ z >> 27) * 0x94D049BB133111EBull; return z ^ z >> 31; }
static double U(rng_t *r) { return (double)(nx(r) >> 11) * 0x1p-53; }
static double G(rng_t *r) { double u = U(r), v = U(r); if (u < 1e-300) u = 1e-300; return sqrt(-2 * log(u)) * cos(2 * M_PI * v); }

static float COS[256], SIN[256], *NOISE;
#define NN (1 << 16)

/* ---- a camera ---- */
typedef struct { int pal, lines, nf; double line; uint32_t *phi; } cam_t;
/* one frame's levels in radians a sample, summed up into phases (2^32: a turn), a whole number of turns a frame */
static cam_t camera(rng_t *r, int pal, int extra, double blank)
{
    cam_t c; c.pal = pal; c.lines = pal ? 625 : 525; c.nf = (pal ? 614400 : 512500) + extra; c.line = (double)c.nf / c.lines; c.phi = malloc(sizeof(uint32_t) * (size_t)c.nf);
    const double us = 1 / (pal ? 64.0 : 63.556), half = c.lines / 2.0, broad = pal ? 2.5 : 3, fsc = pal ? 283.75 : 227.5;
    const int style = (int)(U(r) * 5), nb = 6 + (int)(U(r) * 14); const uint32_t seed = (uint32_t)nx(r);
    struct { float x0, x1, y0, y1, v, c; } box[24];
    for (int i = 0; i < nb; i++) { const float w = (float)(0.02 + 0.3 * U(r) * U(r)), h = (float)(0.05 + 0.6 * U(r)); box[i].x0 = (float)(U(r) - w / 2); box[i].x1 = box[i].x0 + w; box[i].y0 = (float)(U(r) - h / 2); box[i].y1 = box[i].y0 + h; box[i].v = (float)(U(r) < 0.25 ? 0.02 : U(r)); box[i].c = (float)(0.35 * U(r) * U(r)); }
    const double top = 0.3 + 0.7 * U(r), low = 0.3 * U(r), ph0 = 2 * M_PI * U(r);
    float *lv = malloc(sizeof(float) * (size_t)(c.nf + 8)); uint32_t ph = 0; static float SC[4096]; static int have; if (!have) { have = 1; for (int i = 0; i < 4096; i++) SC[i] = (float)sin(2 * M_PI * i / 4096); }
    float *cr = calloc((size_t)c.nf + 8, sizeof(float));
    int li = -1, nact = 0, act[24]; float yy = 0;
    for (int k = 0; k < c.nf; k++) {
        const double x = k / c.line; const int l = (int)x; const float f = (float)(x - l); const double v = x >= half ? x - half : x;
        double y = 0;                                       /* over blank, 1: white */
        if (v < 3 * broad - broad || v >= half - broad) {   /* the field sync: broad pulses, then short ones; short ones before */
            const double h2 = fmod(v * 2, 1.0) * 0.5 / us;  /* us in the half line */
            y = h2 < (v < broad ? 27.1 : 2.35) ? -0.4 : 0;
        } else if (f < 4.7 * us) y = -0.4;
        else if (f < 9.4 * us || f > 1 - 1.5 * us || v < 3 * broad || v < (pal ? 22 : 17)) { y = 0; if (f > 5.4 * us && f < 7.9 * us && v >= 3 * broad) cr[k] = 0.2f; }
        else {
            const float px = (f - (float)(9.4 * us)) / (float)(1 - 10.9 * us);
            if (l != li) { li = l; yy = (float)((v - 17) / (half - 20)); nact = 0; for (int i = 0; i < nb; i++) if (yy >= box[i].y0 && yy < box[i].y1) act[nact++] = i; }
            double g;
            if (style == 0) { const uint32_t col = (uint32_t)(f * 24), h = (seed + col * 2654435761u + (uint32_t)(v / 7) * 40503u) * 2246822519u; g = (h >> 20 & 255) / 255.0; }
            else if (style == 1) g = low + (top - low) * px;
            else if (style == 2) g = 0.04 + 0.1 * low + 0.05 * yy;                                  /* night */
            else { const uint32_t h = ((uint32_t)(px * 60) * 2654435761u + (uint32_t)(yy * 70) * 40503u + seed) * 2246822519u; g = yy < 0.45f ? top : low + 0.3 * (h >> 20 & 255) / 255.0; }      /* sky and ground */
            float cc = style == 3 ? 0.08f : 0.03f;
            for (int i = 0; i < nact; i++) { const int b = act[i]; if (px >= box[b].x0 && px < box[b].x1) { g = box[b].v; cc = box[b].c; } }
            if ((yy > 0.06f && yy < 0.10f) || (yy > 0.88f && yy < 0.93f)) { const uint32_t h = ((uint32_t)(px * 110) * 2654435761u + (uint32_t)(yy * 240) * 40503u + seed) * 2246822519u; if (px > 0.05f && px < 0.4f && (h >> 24 & 1)) { g = h >> 25 & 1 ? 1 : 0.0; cc = 0; } }     /* text */
            y = g; cr[k] = cc;
        }
        lv[k] = (float)y;
    }
    /* what a camera's and a transmitter's low-pass leaves of the edges: some 0.2 us */
    for (int t = 0; t < 2; t++) { float a = lv[c.nf - 1]; for (int k = 0; k < c.nf; k++) { const float b = lv[k], n = k + 1 < c.nf ? lv[k + 1] : lv[0]; lv[k] = 0.25f * a + 0.5f * b + 0.25f * n; a = b; } }
    const double q = 4294967296.0 / (2 * M_PI); uint32_t sum = 0;
    uint32_t *step = malloc(sizeof(uint32_t) * (size_t)c.nf);
    for (int k = 0; k < c.nf; k++) {
        const double s = cr[k] > 0 ? cr[k] * SC[(int)((k / c.line * fsc + ph0) * 4096) & 4095] : 0;
        step[k] = (uint32_t)(int32_t)lrint((blank + (lv[k] + s) * (SYNC / 0.4)) * q); sum += step[k];
    }
    const double rem = (double)(int32_t)sum / c.nf; double carry = 0;
    for (int k = 0; k < c.nf; k++) { carry += rem; const int32_t w = (int32_t)carry; carry -= w; ph += step[k] - (uint32_t)w; c.phi[k] = ph; }
    free(step); free(lv); free(cr);
    return c;
}
/* its phases `late` samples later, a byte each; the beginning again behind the end */
static uint8_t *path_table(const cam_t *c, double late)
{
    uint8_t *t = malloc((size_t)c->nf + FRAME + 64); const int d = (int)late; const float f = (float)(late - d);
    for (int k = 0; k < c->nf; k++) {
        int i = k - d; if (i < 0) i += c->nf; const uint32_t a = c->phi[i], b = c->phi[i ? i - 1 : c->nf - 1];
        t[k] = (uint8_t)((a - (uint32_t)(int32_t)(f * (float)(int32_t)(a - b)) + (1u << 23)) >> 24);
    }
    memcpy(t + c->nf, t, FRAME + 64);
    return t;
}

/* ---- a path's four gains ---- */
typedef struct { cd g[4], los, dlos[2], w[4][NW], dw[4][NW][2]; double kl, ks; } chan_t;
static void chan_new(rng_t *r, chan_t *c, double amp, double fd, double kdb, double spread)
{
    double p = 0, a_[4]; for (int a = 0; a < 4; a++) { a_[a] = pow(10, spread * G(r) / 20); p += a_[a] * a_[a]; }
    const double K = pow(10, kdb / 10); c->kl = sqrt(K / (K + 1)); c->ks = sqrt(1 / (K + 1) / NW);
    const double wl = 2 * M_PI * fd * (2 * U(r) - 1) / FS; c->los = 1; c->dlos[0] = cexp(I * wl * PIECE); c->dlos[1] = cexp(I * wl * (FRAME - PIECE));
    for (int a = 0; a < 4; a++) {
        c->g[a] = amp * a_[a] / sqrt(p / 4) * cexp(2 * I * M_PI * U(r));
        for (int j = 0; j < NW; j++) { const double w = 2 * M_PI * fd * cos(2 * M_PI * (j + U(r)) / NW) / FS; c->w[a][j] = cexp(2 * I * M_PI * U(r)); c->dw[a][j][0] = cexp(I * w * PIECE); c->dw[a][j][1] = cexp(I * w * (FRAME - PIECE)); }
    }
}
static void chan_at(const chan_t *c, cd h[4]) { for (int a = 0; a < 4; a++) { cd s = 0; for (int j = 0; j < NW; j++) s += c->w[a][j]; h[a] = c->g[a] * (c->kl * c->los + c->ks * s); } }
static void chan_go(chan_t *c, int which) { c->los *= c->dlos[which]; for (int a = 0; a < 4; a++) for (int j = 0; j < NW; j++) c->w[a][j] *= c->dw[a][j][which]; }

/* ---- a scenario ---- */
typedef struct { double at, len, db, ramp; } block_t;
typedef struct {
    double secs, snr, fd; int pal, ne, nb, other, close, oe, gaps, from; double late[OWN], db[OWN], k[PATHS]; block_t b[8];
    double sir, on, off, olate, odb, blank[2]; int extra[2]; double at[2]; uint32_t pos;
} scen_t;
static scen_t scenario(uint64_t seed, rng_t *r)
{
    static const double KS[4] = { 60, 10, 3, 0 };
    scen_t s; memset(&s, 0, sizeof s); r->s = seed * 0xD1342543DE82EF95ull + 77; for (int i = 0; i < 4; i++) nx(r);
    s.pal = U(r) < 0.15; s.snr = 10 + 20 * U(r);
    { const double u = U(r), v = U(r); s.fd = u < 0.2 ? 0 : u < 0.5 ? 2 * pow(10, v) : 20 * pow(10, v); }
    s.ne = 1 + (int)(U(r) * 3); s.late[0] = 0; s.db[0] = 0;
    for (int e = 1; e <= 3; e++) { s.late[e] = 0.020 * pow(250, U(r)) * FS / 1e6; s.db[e] = -12 + 15 * U(r); }
    for (int p = 0; p < PATHS; p++) s.k[p] = KS[(int)(U(r) * 4)];
    double t = 0.35 + 0.25 * U(r);
    for (int i = 0; i < 8; i++) {
        const double u = U(r), d = U(r), q = U(r), w = U(r), g = U(r), stop = U(r);
        if (t > 4.5 || s.nb < i) continue;
        block_t b = { t, 0.005 * pow(600, u), -(15 + 25 * d), q < 0.5 ? 0.0002 + 0.0008 * w : 0.001 + 0.049 * w };
        s.b[s.nb++] = b; t += b.len + 0.02 * pow(50, g); if (stop < 0.35) t = 9;
    }
    const block_t *l = &s.b[s.nb - 1]; s.secs = l->at + l->len + 0.6;
    s.other = U(r) < 0.5; { const double u = U(r), v = U(r), w = U(r), x = U(r), y = U(r); s.from = u < 0.4; s.sir = s.from ? 6 + 14 * v : -10 + 30 * v; s.on = s.from ? 0 : 0.3 + 1.7 * w; s.off = x < 0.25 ? s.on + 0.3 + 2.7 * y : 1e9; }
    s.oe = U(r) < 0.35; s.olate = 0.020 * pow(250, U(r)) * FS / 1e6; s.odb = -12 + 9 * U(r);
    s.close = U(r) < 0.12; s.gaps = U(r) < 0.1;
    s.blank[0] = -0.70 + 0.3 * (U(r) - 0.5); s.blank[1] = -0.70 + 0.6 * (U(r) - 0.5);
    s.extra[0] = (int)(50 * (U(r) - 0.5)); s.extra[1] = s.close ? s.extra[0] + (int)(3 * U(r)) - 1 : (int)(50 * (U(r) - 0.5));
    s.at[0] = U(r); s.at[1] = U(r); s.pos = (uint32_t)nx(r);
    if (NOOTHER) s.other = 0;
    if (!s.other) s.on = s.off = 1e9;
    if (ONE) { s.other = s.gaps = 0; s.ne = 1; s.late[1] = ONLY[0] * FS / 1e6; s.db[1] = ONLY[1]; s.nb = 1; s.b[0] = (block_t){ 0.6, ONLY[2] / 1e3, -fabs(ONLY[3]), 0.001 }; s.secs = 0.6 + ONLY[2] / 1e3 + 0.2; s.on = s.off = 1e9; s.k[0] = 10; s.k[1] = 10; }
    return s;
}
/* the direct path's amplitude, a share of what it is unblocked */
static double through(const scen_t *s, double t)
{
    double g = 1;
    for (int i = 0; i < s->nb; i++) { const block_t *b = &s->b[i]; if (t < b->at || t > b->at + b->len + b->ramp) continue; const double q = t < b->at + b->ramp ? (t - b->at) / b->ramp : t > b->at + b->len ? 1 - (t - b->at - b->len) / b->ramp : 1; g *= pow(10, b->db * (q < 0 ? 0 : q > 1 ? 1 : q) / 20); }
    return g;
}

/* ---- the four antennas' samples ---- */
static inline __attribute__((always_inline)) void gen_(const int P, int8_t *x, int n, const uint8_t *const *t, const __m256 *A, const __m256 *B, const float *noise, __m256 ng, __m256 off)
{
    for (int k = 0; k < n; k++) {
        __m256 z = _mm256_add_ps(_mm256_mul_ps(_mm256_loadu_ps(noise + 8 * k), ng), off);
        for (int p = 0; p < P; p++) { const unsigned b = t[p][k]; z = _mm256_add_ps(z, _mm256_mul_ps(A[p], _mm256_broadcast_ss(&COS[b]))); z = _mm256_add_ps(z, _mm256_mul_ps(B[p], _mm256_broadcast_ss(&SIN[b]))); }
        const __m256i q = _mm256_cvtps_epi32(z); const __m128i w = _mm_packs_epi32(_mm256_castsi256_si128(q), _mm256_extractf128_si256(q, 1));
        _mm_storel_epi64((__m128i *)(void *)(x + 8 * k), _mm_packs_epi16(w, w));
    }
}
static void gen(int P, int8_t *x, int n, const uint8_t *const *t, const __m256 *A, const __m256 *B, const float *noise, __m256 ng, __m256 off)
{
    switch (P) { case 1: gen_(1, x, n, t, A, B, noise, ng, off); break; case 2: gen_(2, x, n, t, A, B, noise, ng, off); break; case 3: gen_(3, x, n, t, A, B, noise, ng, off); break;
        case 4: gen_(4, x, n, t, A, B, noise, ng, off); break; case 5: gen_(5, x, n, t, A, B, noise, ng, off); break; default: gen_(6, x, n, t, A, B, noise, ng, off); }
}

/* ---- the judgement ---- */
/* (M) x = b, M Hermitian and positive, n <= 4 */
static void hsolve(int n, cd M[4][4], const cd *b, cd *x)
{
    cd L[4][4]; cd z[4];
    for (int i = 0; i < n; i++) for (int j = 0; j <= i; j++) { cd v = M[i][j]; for (int k = 0; k < j; k++) v -= L[i][k] * conj(L[j][k]); L[i][j] = i == j ? sqrt(fmax(creal(v), 1e-12)) : v / creal(L[j][j]); }
    for (int i = 0; i < n; i++) { cd v = b[i]; for (int k = 0; k < i; k++) v -= L[i][k] * z[k]; z[i] = v / creal(L[i][i]); }
    for (int i = n - 1; i >= 0; i--) { cd v = z[i]; for (int k = i + 1; k < n; k++) v -= conj(L[k][i]) * x[k]; x[i] = v / creal(L[i][i]); }
}
typedef struct { double ours, best, theirs, dir, pr, pe, frac[OWN]; int path, bestpath; } judge_t;    /* pr, pe: dB of the picture over what is not ours, and over the other paths */
/* n combined samples y. The part of each of our paths' waves in them is a correlation: what is alike in two waves (a short echo's is nearly the direct one's) counts for both. The
 * strongest path is the picture, P. What a fit of all our paths together explains besides P is ours but comes at another time: the decoder's FM discriminator goes with the strongest
 * wave, and the weaker ones do less harm than as much noise does: they count KAPPA of their power. All the rest, R, is the other pilot and noise: ours = P / (R + KAPPA * echoes).
 * The best four weights could do: the same number from the known gains, maximised (for each path as the picture, the four antennas' covariance of all else inverted). */
static void judge(judge_t *j, int n, const int16_t *yi, const int16_t *yq, int no, const uint8_t *const *to, int nt, const uint8_t *const *tt, cd g[PATHS][4], double nn)
{
    enum { M = PIECE / DEC }; static float yr[M], ym[M], sr[PATHS][M], si[PATHS][M]; const int m = n / DEC, np = no + nt;
    for (int i = 0; i < m; i++) { yr[i] = yi[i * DEC]; ym[i] = yq[i * DEC]; }
    for (int p = 0; p < np; p++) { const uint8_t *t = p < no ? to[p] : tt[p - no]; for (int i = 0; i < m; i++) { const unsigned b = t[i * DEC]; sr[p][i] = COS[b]; si[p][i] = SIN[b]; } }
    double all = 0, own = 0, es[PATHS] = { 0 }; cd Q[4][4] = { { 0 } };
    const int B = 512 / DEC;
    for (int at = 0; at < m; at += B) {
        const int k = m - at < B ? m - at : B; if (k < 32) break;
        cd c[PATHS], g_[4][4], a[4];
        float e = 0; for (int i = at; i < at + k; i++) e += yr[i] * yr[i] + ym[i] * ym[i];
        all += e;
        for (int p = 0; p < np; p++) { float x = 0, y = 0; for (int i = at; i < at + k; i++) { x += yr[i] * sr[p][i] + ym[i] * si[p][i]; y += ym[i] * sr[p][i] - yr[i] * si[p][i]; } c[p] = x + I * y; es[p] += (double)(x * x + y * y) / k; }
        for (int p = 0; p < no; p++) for (int q = 0; q <= p; q++) {         /* g_[p][q] = sum of conj(s_p) s_q */
            if (p == q) { g_[p][p] = k * 1.002; Q[p][p] += k; continue; }
            float x = 0, y = 0; for (int i = at; i < at + k; i++) { x += sr[p][i] * sr[q][i] + si[p][i] * si[q][i]; y += sr[p][i] * si[q][i] - si[p][i] * sr[q][i]; }
            g_[p][q] = x + I * y; g_[q][p] = x - I * y; Q[p][q] += g_[p][q]; Q[q][p] += g_[q][p];
        }
        hsolve(no, g_, c, a);
        for (int p = 0; p < no; p++) own += creal(conj(c[p]) * a[p]);
    }
    int b = 0; for (int p = 1; p < no; p++) if (es[p] > es[b]) b = p;
    const double P = es[b], echoes = fmax(own - P, 0), rest = fmax(all - fmax(own, P), all * 1e-5);
    j->pr = 10 * log10((P + 1e-9) / (rest + 1e-9)); j->pe = 10 * log10((P + 1e-9) / (echoes + 1e-6 * all + 1e-9));
    j->path = b; j->ours = 10 * log10((P + 1e-9) / (rest + KAPPA * echoes + 1e-9)); j->dir = 10 * log10((es[0] + 1e-9) / (all + 1e-9));
    for (int p = 0; p < OWN; p++) j->frac[p] = p < no ? 10 * log10((es[p] + 1e-9) / (all + 1e-9)) : -99;
    double t = 0; for (int p = no; p < np; p++) t = fmax(t, es[p]);
    j->theirs = np > no ? 10 * log10((t + 1e-9) / (fmax(all - t, all * 1e-5) + 1e-9)) : -99;
    /* the best */
    cd R0[4][4] = { { 0 } }, S[4][4] = { { 0 } }; double top = -99; const double w = creal(Q[0][0]) + 1e-9;
    for (int p = 0; p < no; p++) for (int q = 0; q < no; q++) Q[p][q] /= w;
    for (int a = 0; a < 4; a++) { R0[a][a] = nn; for (int d = 0; d < 4; d++) { for (int p = no; p < np; p++) R0[a][d] += g[p][a] * conj(g[p][d]); for (int p = 0; p < no; p++) for (int q = 0; q < no; q++) S[a][d] += g[p][a] * conj(g[q][d]) * Q[q][p]; } }
    for (int p = 0; p < no; p++) {
        cd h[4], M_[4][4], x[4]; for (int a = 0; a < 4; a++) { h[a] = 0; for (int q = 0; q < no; q++) h[a] += g[q][a] * Q[p][q]; }    /* s_q = Q[p][q] s_p + what is not like it */
        for (int a = 0; a < 4; a++) for (int d = 0; d < 4; d++) M_[a][d] = R0[a][d] + KAPPA * (S[a][d] - h[a] * conj(h[d])) + (a == d ? 1e-9 : 0);
        hsolve(4, M_, h, x); double v = 0; for (int a = 0; a < 4; a++) v += creal(conj(h[a]) * x[a]);
        const double dB = 10 * log10(v + 1e-9); if (dB > top) { top = dB; j->bestpath = p; }
    }
    j->best = top;
}

/* ---- the decoder, as it behaves towards null4.c ---- */
/* It tells a camera's lines at the end of a field when the last three fields were good (over FULL dB in more than 80 % of the pieces), a field late, 1 sample rms off, one time in 20 not at all.
 * Its lines are those of the strongest path: the flywheel goes there within some lines when they are less than 1 us off; else 6 lines have to agree, and it says nothing at the end
 * of that field (calib jump: the picture stays, the place is told again at the end of the next one). */
typedef struct { double next; int half, all, good, run; } fields_t;            /* a camera's fields as they come */
typedef struct { double when; uint32_t line0; float line, field, sync; int whose; } tell_t;
typedef struct { fields_t f[2]; double lat; int cand; double cand_lat; tell_t q[4]; int nq, hold; uint64_t seed; int told, jumps; } dec_t;

#ifdef REAL
#include "real.h"
#endif

#define WIN     128             /* pieces, 17 ms */
typedef struct { double from, to; int lost, all, wrong, blocked, other; double best, ours, theirs; } stretch_t;
typedef struct { double secs, judged, lost, wrong; int n100, n1000, ns, told, jumps; double longest, at; stretch_t s[256]; null4_log_t log; double lost_alone, judged_alone; } result_t;

static void run(uint64_t seed, int verbose, result_t *res)
{
    rng_t r; const scen_t s = scenario(seed, &r); memset(res, 0, sizeof *res);
    static const char *const kn[] = { "still", "K10", "K3", "K0" };
    cam_t cam[2]; memset(cam, 0, sizeof cam); cam[0] = camera(&r, s.pal, s.extra[0], s.blank[0]); if (s.other) cam[1] = camera(&r, s.pal, s.extra[1], s.blank[1]);
    const int no = 1 + s.ne, nt = s.other ? 1 + s.oe : 0, np = no + nt; uint8_t *tab[PATHS]; chan_t ch[PATHS];
    rng_t rc = { seed * 0xA0761D6478BD642Full + 5 }, rn = { seed * 0xE7037ED1A0B428DBull + 9 };
    for (int p = 0; p < no; p++) { tab[p] = path_table(&cam[0], s.late[p]); chan_new(&rc, &ch[p], pow(10, s.db[p] / 20), s.fd, s.k[p], 3); }
    const double go = pow(10, -s.sir / 20);
    for (int p = 0; p < nt; p++) { tab[no + p] = path_table(&cam[1], p ? s.olate : 0); chan_new(&rc, &ch[no + p], go * (p ? pow(10, s.odb / 20) : 1), s.fd, s.k[4 + p], 3); }
    if (verbose) {
        printf("seed %llu: %.2f s, %s, %.1f dB an antenna, Doppler %.0f Hz, line %.3f; the direct path %s\n", (unsigned long long)seed, s.secs, s.pal ? "PAL" : "NTSC", s.snr, s.fd, cam[0].line, kn[s.k[0] > 20 ? 0 : s.k[0] > 5 ? 1 : s.k[0] > 1 ? 2 : 3]);
        for (int e = 1; e < no; e++) printf("  echo %d: %.2f us (%.1f samples) late, %+.1f dB, %s\n", e, s.late[e] / FS * 1e6, s.late[e], s.db[e], kn[s.k[e] > 20 ? 0 : s.k[e] > 5 ? 1 : s.k[e] > 1 ? 2 : 3]);
    }
    /* where the cameras' frames begin: sample 0 of the stream is `at` into them; the other one's syncs 0 to 5 us after ours in some */
    long a0[2]; a0[0] = (long)(s.at[0] * cam[0].nf); a0[1] = 0;
    if (s.other) { a0[1] = (long)(s.at[1] * cam[1].nf); if (s.close) { const double l0 = fmod(a0[0] / cam[0].line, 1.0), want = l0 - s.at[1] * 77 / cam[0].line; a0[1] = (long)((floor(a0[1] / cam[1].line) + want + 1) * cam[1].line) % cam[1].nf; } }
    if (verbose && s.other) {
        double d = fmod(fmod(a0[0] / cam[0].line, 1.0) - fmod(a0[1] / cam[1].line, 1.0) + 1, 1.0) * cam[0].line;
        printf("  another pilot %+.1f dB (ours over it), from %.3f s%s, line %.3f, its line syncs %.0f samples after ours at first, %s%s", s.sir, s.on, s.off < s.secs ? "" : " on", cam[1].line, d, kn[s.k[4] > 20 ? 0 : s.k[4] > 5 ? 1 : s.k[4] > 1 ? 2 : 3], s.oe ? "" : "\n");
        if (s.oe) printf(", its echo %.2f us late, %.1f dB\n", s.olate / FS * 1e6, s.odb);
        if (s.off < s.secs) printf("  %8.1f ms  the other pilot is gone\n", s.off * 1e3);
    }
    if (verbose) for (int i = 0; i < s.nb; i++) printf("  %8.1f ms  the direct path is blocked for %.1f ms, %.0f dB, within %.2f ms\n", s.b[i].at * 1e3, s.b[i].len * 1e3, s.b[i].db, s.b[i].ramp * 1e3);
    static int8_t x[8 * FRAME + 64]; static int16_t yi[FRAME + 16], yq[FRAME + 16]; static null4_t m; null4_reset(&m); mrc4_t mr; mrc4_reset(&mr); mr.dc = 3;
    const double sg = pow(10, -s.snr / 20) / sqrt(2); double agc = 0, t = 0; uint32_t pos = s.pos; long ix[2] = { a0[0], a0[1] };
    dec_t d; memset(&d, 0, sizeof d); d.seed = seed;
    for (int c = 0; c < 2; c++) if (cam[c].nf) { const double hf = cam[c].nf / 2.0; const int h = (int)ceil(a0[c] / hf); d.f[c].next = h * hf - a0[c]; d.f[c].half = h & 1; }
    double tg = s.gaps ? 0.4 : 1e9; stretch_t *st = NULL; static struct { double at, len, best, ours, theirs; int lost, wrong, bl, oth; } win_[WIN]; memset(win_, 0, sizeof win_); int nwin = 0, nlost = 0;
#ifdef REAL
    real_t *rd = real_new(&cam[0], s.other ? &cam[1] : NULL, a0);
#endif
    const long nfr = (long)(s.secs * FS / FRAME);
    for (long f = 0; f < nfr; f++) {
        if (t / FS > tg) {                                                      /* some samples are missing */
            const uint32_t lost = (uint32_t)(100 * pow(200, U(&rn))); tg += 0.1 + 0.9 * U(&rn); t += lost; pos += lost;
            for (int c = 0; c < 2; c++) if (cam[c].nf) ix[c] = (ix[c] + (long)lost) % cam[c].nf;
            if (!STRENGTH) null4_gap(&m, lost);
            if (verbose) printf("  %8.1f ms  %u samples are missing\n", t / FS * 1e3, lost);
#ifdef REAL
            real_gap(rd, lost);
#endif
        }
        for (int i = 0; i < d.nq; i++) if (d.q[i].when <= t) {
            if (!STRENGTH && !REALDEC) null4_lines(&m, d.q[i].line0, d.q[i].line, d.q[i].field, d.q[i].sync);
            d.told++; if (t / FS * 1e3 >= TR0 && t / FS * 1e3 <= TR1) printf("  %8.2f ms  the decoder tells %s lines, those of %.1f samples after our direct path's syncs\n", t / FS * 1e3, d.q[i].whose ? "the other one's" : "our", remainder((double)(int32_t)(d.q[i].line0 - pos) + t + a0[0] - TOLD, cam[0].line));
            d.q[i] = d.q[--d.nq]; i--;
        }
        cd mid[2][PATHS][4]; double nn[2]; const double t0 = t; const int oth = s.other && t / FS >= s.on && t / FS < s.off, P = no + (oth ? nt : 0);
        const uint8_t *tp[PATHS]; for (int p = 0; p < P; p++) tp[p] = tab[p] + ix[p >= no];
        for (int w = 0, at = 0; w < 2; w++) {
            const int n = w ? FRAME - PIECE : PIECE; cd h[2][PATHS][4];
            for (int p = 0; p < np; p++) { chan_at(&ch[p], h[0][p]); chan_go(&ch[p], w); chan_at(&ch[p], h[1][p]); }
            const double b0 = through(&s, t / FS), b1 = through(&s, (t + n / 2) / FS), b2 = through(&s, (t + n) / FS); double lev = 0;
            for (int a = 0; a < 4; a++) { double v = 1.5 * sg; for (int p = 0; p < P; p++) v += cabs(h[0][p][a]) * (p ? 1 : fmax(b0, b2)); if (v > lev) lev = v; for (int p = 0; p < P; p++) mid[w][p][a] = 0.5 * (h[0][p][a] + h[1][p][a]) * (p ? 1 : b1); }
            if (agc == 0 || lev > agc) agc = lev; else agc += 0.02 * (lev - agc);
            const double gain = 55 / agc; nn[w] = 2 * sg * sg + 1.0 / 6 / (gain * gain);
            for (int k = 0; k < n; k += SUB) {
                const int q = n - k < SUB ? n - k : SUB; const double u = (k + q / 2.0) / n, b = b0 == b2 && b0 == b1 ? b0 : through(&s, (t + k + q / 2) / FS); __m256 A[PATHS], B[PATHS]; const uint8_t *tq[PATHS];
                for (int p = 0; p < P; p++) { float v[8] __attribute__((aligned(32))), z[8] __attribute__((aligned(32))); for (int a = 0; a < 4; a++) { const cd y = gain * (p ? 1 : b) * (h[0][p][a] + u * (h[1][p][a] - h[0][p][a])); v[2 * a] = (float)creal(y); v[2 * a + 1] = (float)cimag(y); z[2 * a] = (float)-cimag(y); z[2 * a + 1] = (float)creal(y); } A[p] = _mm256_load_ps(v); B[p] = _mm256_load_ps(z); tq[p] = tp[p] + at + k; }
                gen(P, x + 8 * (at + k), q, tq, A, B, NOISE + (nx(&rn) & (NN - 1)), _mm256_set1_ps((float)(sg * gain)), _mm256_set1_ps(-0.75f));
            }
            t += n; at += n;
        }
        if (STRENGTH) mrc4_iq(&mr, x, FRAME, yi, yq); else null4_iq(&m, x, FRAME, pos, 3, yi, yq, &res->log);
        pos += FRAME;
#ifdef REAL
        real_frame(rd, yi, yq, tp[0], oth ? tp[no] : NULL, t0, pos, &m);
#endif
        for (int w = 0, at = 0; w < 2; w++) {
            const int n = w ? FRAME - PIECE : PIECE; judge_t j; const uint8_t *to[PATHS]; for (int p = 0; p < P; p++) to[p] = tp[p] + at;
            judge(&j, n, yi + at, yq + at, no, to, P - no, to + no, mid[w], nn[w]);
            const double now = (t0 + at) / FS, ms = now * 1e3, len = n / FS; at += n;
            const int win = j.ours > FULL ? 1 : j.theirs > FULL ? 2 : 0, could = j.best > COULD && now >= 0.03, lost = could && j.ours < GOOD, bl = through(&s, now) < 0.3;
#ifdef REAL
            real_piece(rd, &j, could, now);
#endif
            const int show_ = ms >= TR0 && ms <= TR1 && (f / EVERY * EVERY == f || EVERY < 2); if (show_) printf("  %8.2f ms  ours %5.1f of %5.1f dB (path %d, best %d)  parts %5.1f %5.1f %5.1f %5.1f  the other's %5.1f  direct %5.1f dB%s%s\n", ms, j.ours, j.best, j.path, j.bestpath, j.frac[0], j.frac[1], j.frac[2], j.frac[3], j.theirs, 20 * log10(through(&s, now)), lost ? "  LOST" : "", win == 2 ? "  THEIRS" : "");
#ifdef INSIDE
            { static int hist[1 << 14]; if (!f && !w) memset(hist, 0, sizeof hist);
              /* whose place each name has: 0 the direct path, 1 an echo of ours, 2 the other one, 3 nobody's (or not heard) */
              int who[2]; for (int q = 0; q < 2; q++) { double top = 0; who[q] = 3; for (int p = 0; p < P; p++) { cd c = 0; double pp = 0, gg = 0; for (int a = 0; a < 4; a++) { const cd z = m.p[q][a].r + I * m.p[q][a].i; c += conj(z) * mid[w][p][a]; pp += creal(z * conj(z)); gg += creal(mid[w][p][a] * conj(mid[w][p][a])); } const double e = creal(c * conj(c)) / (pp * gg + 1e-9); if (e > top) { top = e; who[q] = e < 0.6 ? 3 : p >= no ? 2 : p ? 1 : 0; } } if (q >= m.known || !m.heard[q]) who[q] = 3; }
              if (w && show_) printf("             (his syncs %.0f samples after ours) ours: %s, the other: %s\n", s.other ? remainder(fmod(ix[0], cam[0].line) - fmod(ix[1], cam[1].line), cam[0].line) : 0, (const char *[]){ "direct", "echo", "HIS", "none" }[who[0]], (const char *[]){ "direct", "echo", "his", "none" }[who[1]]);
              /* our camera's lines, as null4 has them, against where our paths' lines are: over 10 samples off all of them */
              static int bad, badlost, all_; if (!f && !w) bad = badlost = all_ = 0;
              if (w && m.cam[0].told >= 3) { const double since = (double)(int32_t)(pos - m.cam[0].line0) - m.cam[0].over, at0 = remainder(rint(since / m.cam[0].line) * m.cam[0].line - since + fmod((double)((ix[0] + FRAME) % cam[0].nf), cam[0].line) - TOLD, cam[0].line); double e = 1e9; for (int p = 0; p < no; p++) e = fmin(e, fabs(remainder(at0 - s.late[p], cam[0].line))); all_++; if (e > 10) { bad++; badlost += lost; } }
              if (f == nfr - 1 && w) printf("B %llu oth %d known_lines_ms %.0f wrong_ms %.0f lost_with_wrong_ms %.0f\n", (unsigned long long)seed, s.other, all_ * .2582, bad * .2582, badlost * .2582);
              if (w && lost) { const int dark = nlost * 5 >= WIN; hist[who[0] | who[1] << 2 | (m.other != 0) << 4 | m.shown << 5 | (m.cam[0].sight < RATE_ / 8) << 6 | dark << 7 | (win == 2) << 8 | (m.cam[0].told >= 3) << 9 | bl << 10 | (m.without > RATE_ / 4) << 11]++; }
              static const char *const wn[] = { "direct", "echo", "his", "none" };
              if (f == nfr - 1 && w) for (int k = 0; k < 1 << 14; k++) if (hist[k] > 3) printf("H %llu oth %d ours: %s, other: %s | other %d shown %d lines_seen %d dark %d his %d told %d blocked %d without_long %d : %d\n", (unsigned long long)seed, s.other, wn[k & 3], wn[k >> 2 & 3], k >> 4 & 1, k >> 5 & 1, k >> 6 & 1, k >> 7 & 1, k >> 8 & 1, k >> 9 & 1, k >> 10 & 1, k >> 11 & 1, 2 * hist[k]); }
#endif
#ifdef INSIDE           /* only for looking into 0.4.0-b2; run.sh and one.sh do not define it */
            if (w && show_) printf("             known %d heard %d%d other %d silent %.1f %.1f ms tips %d %d without %.1f stays %.1f shown %d came %d | ours: told %d run %d unlike %d seen %d sight %.1f off %.1f votes %d | now told %d theirs told %d sight %.1f | strange %d doubt %d try %d tried %d sure %d deaf %d\n", m.known, m.heard[0], m.heard[1], m.other, m.silent[0] / 15360., m.silent[1] / 15360., m.tips[0], m.tips[1], m.without / 15360., m.stays / 15360., m.shown, m.came,
                m.cam[0].told, m.cam[0].run, m.cam[0].unlike, m.cam[0].seen, m.cam[0].sight / 15360., m.cam[0].told ? remainder((double)(int32_t)(m.cam[0].line0 - (pos - FRAME)) - m.cam[0].over + t0 + a0[0], m.cam[0].line) : 0, m.cam[0].votes, m.cam[1].told, m.cam[2].told, m.cam[2].sight / 15360., m.strange, m.doubt, m.trying, m.tried, m.sure, m.deaf);
#endif
            res->secs += len; if (could) { res->judged += len; if (!oth) res->judged_alone += len; }
            if (lost) {
                res->lost += len; if (!oth) res->lost_alone += len; if (win == 2) res->wrong += len;
            }
            /* no picture: of the last WIN pieces, about a field, a fifth or more are lost. From the first lost one to the last */
            { const int i = nwin++ % WIN; nlost += lost - win_[i].lost; win_[i].at = now; win_[i].len = len; win_[i].best = j.best; win_[i].ours = j.ours; win_[i].theirs = j.theirs; win_[i].lost = lost; win_[i].wrong = lost && win == 2; win_[i].bl = bl; win_[i].oth = oth; }
            if (nlost * 5 >= WIN) {
                const int fresh = !st; double after = -1;
                if (fresh) {                    /* anew, or the last one goes on */
                    double first = -1; for (int k = WIN - 1; k >= 0 && first < 0; k--) if (k < nwin && win_[(nwin - 1 - k) % WIN].lost) first = win_[(nwin - 1 - k) % WIN].at;
                    if (res->ns && first < res->s[res->ns - 1].to + 0.005) { st = &res->s[res->ns - 1]; after = st->to - 1e-9; }
                    else { if (res->ns < 256) res->ns++; st = &res->s[res->ns - 1]; memset(st, 0, sizeof *st); st->from = -1; }
                }
                for (int k = fresh ? WIN - 1 : 0; k >= 0; k--) { const int i = (nwin - 1 - k + WIN) % WIN; if (k >= nwin || win_[i].at < after) continue; if (win_[i].lost) { if (st->from < 0) st->from = win_[i].at; st->to = win_[i].at + win_[i].len; st->lost++; st->wrong += win_[i].wrong; st->blocked += win_[i].bl; st->other += win_[i].oth; st->best += win_[i].best; st->ours += win_[i].ours; st->theirs += win_[i].theirs; } st->all += st->from >= 0; }
            } else st = NULL;
            /* the decoder */
            if (win == 1) {
                const double to_ = s.late[j.path], e = to_ - d.lat;
                if (fabs(e) <= 15.36) { d.lat += 0.28 * e; d.cand = 0; }
                else { if (d.cand && fabs(to_ - d.cand_lat) < 15.36) d.cand += 2; else { d.cand = 2; d.cand_lat = to_; } if (d.cand >= 6) { d.lat = to_; d.cand = 0; d.hold = 1; d.jumps++; } }
            }
            for (int c = 0; c < 2; c++) if (cam[c].nf) {
                fields_t *q = &d.f[c]; q->all++; q->good += win == c + 1; const double hf = cam[c].nf / 2.0;
                while (q->next + (c ? 0 : d.lat) <= t0 + at) {
                    q->run = q->good > 0.8 * q->all ? q->run + 1 : 0; q->all = q->good = 0;
                    rng_t e = { seed * 31 + (uint64_t)llround(q->next) * 2 + (uint64_t)c }; nx(&e); const double err = G(&e), miss = U(&e), ppm = G(&e), sy = G(&e);
                    if (!c && d.hold) d.hold--;
                    else if (q->run >= 3 && miss > 0.05 && d.nq < 4) {
                        /* line 0 is a whole number of lines from the frame's start: every second field begins in the middle of one */
                        const double l0 = q->next - (q->half ? 0.5 * cam[c].line : 0) + (c ? 0 : d.lat) + TOLD + err; tell_t w_ = { q->next + hf, 0, (float)(cam[c].line * (1 + 4e-6 * ppm)), 0, (float)(SYNC * (1 + 0.02 * sy)), c };
                        w_.line0 = pos - FRAME + (uint32_t)(int32_t)lrint(l0 - t0); w_.field = (float)(w_.line * cam[c].lines / 2.0); d.q[d.nq++] = w_;
                    }
                    q->next += hf; q->half ^= 1;
                }
            }
        }
        for (int c = 0; c < 2; c++) if (cam[c].nf) ix[c] = (ix[c] + FRAME) % cam[c].nf;
    }
#ifdef REAL
    real_end(rd, verbose);
#endif
    res->told = d.told; res->jumps = d.jumps;
    for (int i = 0; i < res->ns; i++) {
        const stretch_t *q = &res->s[i]; const double l = q->to - q->from;
        if (l > res->longest) { res->longest = l; res->at = q->from; }
        res->n100 += l > 0.1 && l <= 1; res->n1000 += l > 1;
    }
    if (verbose) {
        for (int i = 0; i < res->ns; i++) { const stretch_t *q = &res->s[i]; const int k = q->lost;
            printf("  NO PICTURE %8.1f to %8.1f ms: %7.1f ms, %d of %d pieces; ours %.1f of %.1f dB, the other's %.1f%s%s%s\n", q->from * 1e3, q->to * 1e3, (q->to - q->from) * 1e3, k, q->all, q->ours / k, q->best / k, q->theirs / k, 2 * q->blocked > k ? "; the direct path is blocked" : "", 2 * q->other > k ? "; with the other pilot on" : "", 2 * q->wrong > k ? "; HIS PICTURE" : ""); }
        printf("%.2f s, a picture was possible in %.2f s, lost %.1f ms (the other's picture in %.1f), longest %.1f ms at %.1f ms; the decoder told %d fields, jumped %d times; null4's log: %u pieces, %u with another one, %u without ours, %u shown, %u turned\n",
            res->secs, res->judged, res->lost * 1e3, res->wrong * 1e3, res->longest * 1e3, res->at * 1e3, d.told, d.jumps, res->log.pieces, res->log.with, res->log.silent, res->log.shown, res->log.turned);
    }
    for (int p = 0; p < np; p++) free(tab[p]);
    free(cam[0].phi); free(cam[1].phi);
}
static double wall(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + t.tv_nsec * 1e-9; }

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IOLBF, 1 << 14);
    int a = 1;
    for (; a < argc && argv[a][0] == '-'; a++) {
        if (!strcmp(argv[a], "-trace") && a + 2 < argc) { TR0 = atof(argv[++a]); TR1 = atof(argv[++a]); }
        else if (!strcmp(argv[a], "-only") && a + 4 < argc) { ONE = 1; for (int i = 0; i < 4; i++) ONLY[i] = atof(argv[++a]); }
        else if (!strcmp(argv[a], "-every") && a + 1 < argc) EVERY = atoi(argv[++a]);
        else if (!strcmp(argv[a], "-strength")) STRENGTH = 1;
        else if (!strcmp(argv[a], "-noother")) NOOTHER = 1;
        else if (!strcmp(argv[a], "-real")) REALDEC = 1;
        else if (!strcmp(argv[a], "-fields")) FIELDS = 1;
        else if (!strcmp(argv[a], "-kappa") && a + 1 < argc) KAPPA = atof(argv[++a]);
        else { fprintf(stderr, "option %s\n", argv[a]); return 2; }
    }
    for (int i = 0; i < 256; i++) { COS[i] = (float)cos(2 * M_PI * i / 256); SIN[i] = (float)sin(2 * M_PI * i / 256); }
    rng_t r = { 4242 }; NOISE = malloc(sizeof(float) * (NN + 8 * SUB + 8)); for (int i = 0; i < NN + 8 * SUB + 8; i++) NOISE[i] = (float)G(&r);
#ifdef REAL
    if (a < argc && !strcmp(argv[a], "calib")) return calib(argc - a, argv + a);
#endif
    static result_t q;
    if (a + 1 < argc && !strcmp(argv[a], "one")) { run(strtoull(argv[a + 1], NULL, 10), 1, &q); return 0; }
    if (a + 4 < argc && !strcmp(argv[a], "run")) {
        const uint64_t first = strtoull(argv[a + 1], NULL, 10), step = strtoull(argv[a + 2], NULL, 10), stop = strtoull(argv[a + 4], NULL, 10); const double end = wall() + atof(argv[a + 3]);
        for (uint64_t k = first; wall() < end && (!stop || k < stop); k += step) {
            run(k, 0, &q); rng_t z; const scen_t s = scenario(k, &z); double big = 0; int blocked = 0, other = 0, wrong = 0; for (int i = 0; i < q.ns; i++) if (q.s[i].from == q.at) { blocked = 2 * q.s[i].blocked > q.s[i].lost; other = 2 * q.s[i].other > q.s[i].lost; wrong = 2 * q.s[i].wrong > q.s[i].lost; }
            for (int e = 1; e <= s.ne; e++) if (s.late[e] > big) big = s.late[e];
            printf("S %llu %.3f %.3f %.4f %.4f %.4f %.1f %d %d %d %.3f %.3f %d %d %d %d %.0f\n", (unsigned long long)k, q.secs, q.judged, q.lost, q.wrong, q.longest, q.at * 1e3, q.n100, q.n1000, s.other, q.judged_alone, q.lost_alone, s.ne, blocked, other, wrong, big); fflush(stdout);
        }
        return 0;
    }
    fprintf(stderr, "echo [options] run <first seed> <step> <seconds> <stop> | one <seed>\n"); return 2;
}
