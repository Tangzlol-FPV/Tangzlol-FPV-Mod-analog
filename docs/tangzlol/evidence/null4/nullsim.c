// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (c) 2026 Tangzlol_FPV (Tangzlol-FPV Mod analog, a fork of tinkerglass)
/* The simulation behind mods/analog/view/null4.c, as it was used (2026-12-23). Two stretches of one real recording of the goggles (view/iqrec.h, combined samples)
 * are two transmitters; each reaches four antennas over a Rician channel of its own; noise, the radio's gain, 8 bits with the dump engine's bias; then the mod's
 * own mrc4.c by strength (-mode 0) or null4.c (-mode 1), its sum, low-pass and decoder, whose line timing goes back to null4.c as on the goggles.
 *
 *   gcc -O3 -std=gnu11 -c mods/analog/view/null4.c -o n4.o; gcc -O3 -std=gnu11 -c mods/analog/view/mrc4.c -o m4.o        (from the repository's root)
 *   gcc -O3 -march=native -ffast-math -std=gnu11 -I . docs/tangzlol/evidence/null4/nullsim.c n4.o m4.o mods/analog/view/iqlp.c mods/analog/view/offset.c -lm -o nullsim
 *   nullsim -rec recording.iqp [-mode 0|1] [-seed n] [-secs 1.2] [-on 0.3] ...
 * -sir dB ours over the other one (200: nobody)   -on, -offt s when it comes and goes   -away, -until s when ours is gone (what counts begins then)   -sir2 dB a third one   -snr dB an antenna, in 15.36 MHz
 * -k dB steady over scattered part   -fd Hz Doppler of the scattered part (0.052 m a wave)   -spread dB of the antennas' gains   -geo 0|1 phases drawn, or from a
 * direction   -deg between the two   -ns receivers' differences in time   -off Hz between the carriers   -burst dB ours over bursts of noise, -duty their share
 * -echo dB ours over its echo, -etau ns   -gstep dB jumps of the gain   -top level of 127   -from, -from2 s in the recording
 * -block, -unblock s when something is in the way of ours, and only its echo is left   -bdb dB that takes off the direct path
 * -ppm the other camera's clock off by   -anew n: ours is back n samples further on in its picture, as a camera switched on anew
 * -dc 0..3 quarters of bias (3, as at 20 MHz)   -x4 file: the four antennas' samples for iqreplay   -trace n: every n-th piece
 * -mode 2: both, of the same samples   -seeds n: that many, from -seed on; each line then says of which it is
 * It prints: what is the best four weights could do; then dB of ours over all else in the combined samples (worst 1 %, 10 %, median), % of the time under 8 dB, % of the
 * time the other one was the stronger, fields after `on` and how many of them are like our signal's alone (correlation of small pictures over 0.95), or the other's. */
#ifndef CVBS_OUT_YUV
#define CVBS_OUT_YUV
#endif
#include "mods/analog/hook/cp_offload.h"
#include "mods/analog/view/fm_cvbs_demod.c"
#include "mods/analog/view/iqlp.h"
#include "mods/analog/view/iq_pack.h"
#include "mods/analog/view/iqrec.h"
#include "mods/analog/view/offset.h"
#include "mods/analog/view/video.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "mods/analog/view/null4.h"
#include "mods/analog/view/mrc4.h"
#include <complex.h>
#define FS 15.36e6
#define FSI 15360000u
typedef float complex cf;
static uint64_t rs = 1;
static double uni(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (double)(rs >> 11) / 9007199254740992.0; }
static double gau(void) { double u = uni(), v = uni(); if (u < 1e-300) u = 1e-300; return sqrt(-2 * log(u)) * cos(2 * M_PI * v); }
static cf *load(const char *path, double from, long n)
{
    FILE *f = fopen(path, "rb"); if (!f) { perror(path); exit(1); }
    cf *x = malloc(sizeof *x * (size_t)n); long skip = (long)(from * FS), got = 0; struct iqp_frame_hdr h, h1; static uint8_t b[1 << 17];
    if (fread(&h, 1, sizeof h, f) == sizeof h && h.n) {         /* straight there, when the frame that lies there is the one that has to: no short ones before it */
        const long many = skip / h.n, size = (long)sizeof h + 16 + 2L * h.n;
        if (!fseek(f, many * size, SEEK_SET) && fread(&h1, 1, sizeof h1, f) == sizeof h1 && h1.magic == h.magic && h1.n == h.n && h1.seq == (uint16_t)(h.seq + many)) { fseek(f, many * size, SEEK_SET); skip -= many * h.n; } else rewind(f);
    } else rewind(f);
    while (got < n && fread(&h, 1, sizeof h, f) == sizeof h) {
        const long body = 16 + 2L * h.n; if (h.magic != IQP_MAGIC || (h.fmt & 15) != IQP_FMT_IQ8_MRC4) { fprintf(stderr, "frame\n"); exit(1); }
        if (skip >= h.n) { fseek(f, body, SEEK_CUR); skip -= h.n; continue; }
        if (fread(b, 1, (size_t)body, f) != (size_t)body) break;
        uint32_t p0; memcpy(&p0, b, 4); const float s = 1.0f / (float)(1 << (IQP_IQ8_MRC4_UP(p0) & 3u)); const int8_t *d = (int8_t *)b + 16;
        for (long k = skip; k < h.n && got < n; k++) x[got++] = s * (d[2 * k] + I * d[2 * k + 1]);
        skip = 0;
    }
    fclose(f); if (got < n) { fprintf(stderr, "short\n"); exit(1); }
    cf m = 0; for (long k = 0; k < n; k++) m += x[k]; m /= n;
    double p = 0; for (long k = 0; k < n; k++) { x[k] -= m; p += crealf(x[k] * conjf(x[k])); }
    const float g = (float)(1 / sqrt(p / n)); for (long k = 0; k < n; k++) x[k] *= g;
    return x;
}
/* n samples of x (from its sample 15360 on) as a camera and a transmitter would send them whose clocks are off by ppm: a windowed sinc of 16 */
static cf *other_clock(cf *x, long n, double ppm)
{
    enum { T = 16, F = 512 }; static float h[F + 1][T]; cf *y = malloc(sizeof *y * (size_t)n);
    for (int f = 0; f <= F; f++) { double sum = 0; for (int j = 0; j < T; j++) { const double t = j - (T / 2 - 1) - (double)f / F, w = fabs(t) < T / 2 ? pow(cos(M_PI * t / T), 2) : 0; h[f][j] = (float)(w * (fabs(t) < 1e-9 ? 1 : sin(M_PI * t) / (M_PI * t))); sum += h[f][j]; } for (int j = 0; j < T; j++) h[f][j] /= (float)sum; }
    for (long k = 0; k < n; k++) { const double at = 15360 + k * (1 + ppm * 1e-6); const long i = (long)at; const float *g = h[(int)((at - i) * F + 0.5)]; cf v = 0; for (int j = 0; j < T; j++) v += g[j] * x[i + j - (T / 2 - 1)]; y[k] = v; }
    free(x); return y;
}
#define NW 10
typedef struct { double amp[4], ph[4], K, wph[4][NW], wom[4][NW], los; } chan_t;
static double GEO = 1, TOP = 55;      /* the strongest antenna's peak of 127: 880 of 2047 in the recording's headers */
static void chan_new(chan_t *c, double kdb, double fd, double spread, double deg)
{
    static const double X[4] = { -0.080, -0.004, 0.004, 0.080 };
    c->K = pow(10, kdb / 10); c->los = 2 * M_PI * fd * (2 * uni() - 1) / FS;
    double p = 0; for (int a = 0; a < 4; a++) { c->amp[a] = pow(10, spread * gau() / 20); p += c->amp[a] * c->amp[a]; }
    const double base = 2 * M_PI * uni();
    for (int a = 0; a < 4; a++) { c->amp[a] /= sqrt(p / 4); c->ph[a] = GEO ? base + 2 * M_PI * X[a] * sin(deg * M_PI / 180) / 0.0517 + (a == 1 || a == 2 ? 0 : 0.6 * gau()) + (a == 2 ? 2 * M_PI * uni() : 0) : 2 * M_PI * uni();
        for (int j = 0; j < NW; j++) { c->wph[a][j] = 2 * M_PI * uni(); c->wom[a][j] = 2 * M_PI * fd * cos(2 * M_PI * (j + uni()) / NW) / FS; } }
}
static cf chan_at(const chan_t *c, int a, double t)
{
    double complex d = 0; for (int j = 0; j < NW; j++) d += cexp(I * (c->wph[a][j] + c->wom[a][j] * t));
    return (cf)(c->amp[a] * (sqrt(c->K / (c->K + 1)) * cexp(I * (c->ph[a] + c->los * t)) + sqrt(1 / (c->K + 1) / NW) * d));
}
/* a receiver: the viewer's steps from combined samples to fields */
typedef struct { fm_cvbs_demod_t d; iqlp_t lp; uint8_t *y; int fields, clear; uint64_t jumps, steps; uint32_t h0; double *when; float *thumb;  int maxf; } rx_t;
#define TH_W 80
#define TH_H 60
static uint8_t lut[IQP_LUT_SIZE];
static void rx_init(rx_t *r, int maxf) { free(r->when); free(r->thumb); memset(r, 0, sizeof *r); r->maxf = maxf; fm_cvbs_init(&r->d, FSI, 1); r->d.despike = 2; r->d.steady_black = 1; r->d.flywheel = 1; iqlp_reset(&r->lp); r->fields = r->clear = 0; r->jumps = r->steps = 0; r->h0 = 0; r->when = calloc((size_t)maxf, sizeof(double)); r->thumb = calloc((size_t)maxf * TH_W * TH_H, sizeof(float)); r->y = NULL; }
static long DUMP = -1; static const char *DUMPTO;
static void rx_field(rx_t *r, double t, int main_)
{
    if (r->fields >= r->maxf) return;
    const unsigned lines = r->d.hsync_count - r->h0; const int clear = lines > 200 && r->jumps * 100ull < r->steps * (uint64_t)NOISE_CLEAR;
    r->clear += clear; r->when[r->fields] = clear ? t : -t; float *th = r->thumb + (size_t)r->fields * TH_W * TH_H;
    for (int y = 0; y < TH_H; y++) for (int x = 0; x < TH_W; x++) { float s = 0; for (int j = 0; j < 4; j++) for (int i = 0; i < 8; i++) s += r->d.out_y[y * 4 + j][x * 8 + i]; th[y * TH_W + x] = s / 32; }
    if (main_ && r->fields == DUMP && DUMPTO) { FILE *f = fopen(DUMPTO, "wb"); fprintf(f, "P5\n%d %d\n255\n", CVBS_OUT_W, 240); fwrite(r->d.out_y, CVBS_OUT_W, 240, f); fwrite(r->d.out_c[0], CVBS_OUT_W / 2, 240, f); fwrite(r->d.out_c[1], CVBS_OUT_W / 2, 240, f); fclose(f); }
    r->fields++; r->jumps = r->steps = 0; r->h0 = r->d.hsync_count;
}
static void rx_piece(rx_t *r, const int16_t *yi, const int16_t *yq, int n, double t, int main_)
{
    static uint8_t ph[OFFSET_BLOCK]; memcpy(iqlp_i(&r->lp), yi, (size_t)n * 2); memcpy(iqlp_q(&r->lp), yq, (size_t)n * 2); iqlp_phase(&r->lp, n, lut, ph);
    r->jumps += noise_steps(ph, n); r->steps += (unsigned)n;
    if (fm_cvbs_process_phase8(&r->d, ph, (unsigned)n) > 0) rx_field(r, t, main_);
}
static float like(const float *a, const float *b)      /* correlation of two small pictures */
{
    double ma = 0, mb = 0, ab = 0, aa = 0, bb = 0; const int n = TH_W * TH_H; for (int i = 0; i < n; i++) { ma += a[i]; mb += b[i]; } ma /= n; mb /= n;
    for (int i = 0; i < n; i++) { ab += (a[i] - ma) * (b[i] - mb); aa += (a[i] - ma) * (a[i] - ma); bb += (b[i] - mb) * (b[i] - mb); } return (float)(ab / sqrt(aa * bb + 1e-9));
}
static float pw(const n4_t *v) { float s = 0; for (int a = 0; a < 4; a++) s += v[a].r * v[a].r + v[a].i * v[a].i; return s; }
static int cmp(const void *a, const void *b) { const double x = *(double *)a, y = *(double *)b; return x < y ? -1 : x > y; }
#ifndef PIECE_N
#define PIECE_N 2016
#endif
#define P PIECE_N
/* the four antennas combined, and what comes of it: once by strength, once nulled */
typedef struct { mrc4_t c; null4_t nu; null4_log_t log; rx_t rx; double *res; long nres; int taken, was, flips; } comb_t;
int main(int argc, char **argv)
{
    const char *rec = "good_R8_60s.iqp"; double secs = 1.2, sir = 0, snr = 20, kdb = 10, fd = 200, spread = 3, ns = 0, on = 0.3, offt = 0, off = 0.35e6, sir2 = 999, deg = -1; int seed = 1, mode = 1, trace = 0; int dcq = 3; const char *x4 = NULL; double away = -1, until = -1; double from = 5.0, from2 = 31.7, burst = 999, duty = 0.2, gstep = 0, echo = 999, etau = 150, ppm = 0, block = -1, unblock = -1, bdb = 30; long anew = 0; int seeds = 1;
    for (int i = 1; i + 1 < argc; i += 2) { const char *o = argv[i], *v = argv[i + 1];
#define A(n, x) if (!strcmp(o, n)) x
        A("-rec", rec = v); A("-secs", secs = atof(v)); A("-sir", sir = atof(v)); A("-snr", snr = atof(v)); A("-k", kdb = atof(v)); A("-fd", fd = atof(v)); A("-spread", spread = atof(v)); A("-ns", ns = atof(v)); A("-on", on = atof(v)); A("-offt", offt = atof(v)); A("-geo", GEO = atof(v)); A("-deg", deg = atof(v));
        A("-off", off = atof(v)); A("-seed", seed = atoi(v)); A("-seeds", seeds = atoi(v)); A("-mode", mode = atoi(v)); A("-trace", trace = atoi(v)); A("-sir2", sir2 = atof(v)); A("-dump", DUMP = atol(v)); A("-o", DUMPTO = v); A("-from", from = atof(v)); A("-from2", from2 = atof(v)); A("-burst", burst = atof(v)); A("-duty", duty = atof(v)); A("-gstep", gstep = atof(v)); A("-echo", echo = atof(v)); A("-etau", etau = atof(v));
        A("-top", TOP = atof(v)); A("-dc", dcq = atoi(v)); A("-x4", x4 = v); A("-away", away = atof(v)); A("-until", until = atof(v)); A("-ppm", ppm = atof(v)); A("-anew", anew = atol(v)); A("-block", block = atof(v)); A("-unblock", unblock = atof(v)); A("-bdb", bdb = atof(v)); }
    const double from_t = until > 0 ? until : on > 0 ? on : 0;
    const long n = (long)(secs * FS) / P * P, np = n / P; iqp_build_phase_lut(lut);
    cf *s = load(rec, from, n + anew), *q = ppm ? other_clock(load(rec, from2 - 0.001, n + 200000), n, ppm) : load(rec, from2, n), *q2 = sir2 < 900 ? load(rec, 44.3, n) : NULL;
    if (anew) for (long k = (long)(until * FS); k < n; k++) s[k] = s[k + anew];       /* ours comes back with its camera begun anew */
    for (long k = 0; k < n; k++) q[k] *= cexpf((float)(2 * M_PI * fmod(off * k / FS, 1.0)) * I);
    if (q2) for (long k = 0; k < n; k++) q2[k] *= cexpf((float)(-2 * M_PI * fmod(0.8 * off * k / FS, 1.0)) * I);
    /* each of the two alone at a receiver: the same whatever the seed */
    static rx_t ref, oth; const int maxf = (int)(secs * 62) + 8; rx_init(&ref, maxf); rx_init(&oth, maxf);
    for (long p = 0; p < np; p++) {
        const double sec = (double)p * P / FS; static int16_t ai[P], aq[P];
        for (int k = 0; k < P; k++) { ai[k] = (int16_t)(6000 * crealf(s[p * P + k])); aq[k] = (int16_t)(6000 * cimagf(s[p * P + k])); } rx_piece(&ref, ai, aq, P, sec, 0);
        for (int k = 0; k < P; k++) { ai[k] = (int16_t)(6000 * crealf(q[p * P + k])); aq[k] = (int16_t)(6000 * cimagf(q[p * P + k])); } rx_piece(&oth, ai, aq, P, sec, 0);
    }
    const int NG = 1 << 20; float *gt_ = malloc(sizeof(float) * (size_t)NG); int8_t *x = malloc(P * 8 + 64); int16_t *yi = malloc(P * 2 + 64), *yq = malloc(P * 2 + 64); double *bb = malloc(sizeof(double) * (size_t)np);
    static comb_t both[2]; const int m0 = mode == 2 ? 0 : !!mode, m1 = mode == 2 ? 1 : m0; for (int m = m0; m <= m1; m++) both[m].res = malloc(sizeof(double) * (size_t)np);
    for (; seeds-- > 0; seed++) {
    rs = 0x9E3779B97F4A7C15ull * (uint64_t)seed + 12345; for (int i = 0; i < 20; i++) uni();
    for (int i = 0; i < NG; i++) gt_[i] = (float)gau();
    chan_t cs, ci, c2; const double d0 = 60 * (2 * uni() - 1), d1 = deg >= 0 ? d0 + deg * (uni() < 0.5 ? -1 : 1) : 60 * (2 * uni() - 1); chan_new(&cs, kdb, fd, spread, d0); chan_new(&ci, kdb, fd, spread, d1); chan_new(&c2, kdb, fd, spread, 60 * (2 * uni() - 1));
    float tau[4]; for (int a = 0; a < 4; a++) tau[a] = (float)(ns * 1e-9 * FS * gau());
    const float gi = (float)pow(10, -sir / 20), g2 = q2 ? (float)pow(10, -sir2 / 20) : 0, sg = (float)(pow(10, -snr / 20) / sqrt(2));
    for (int m = m0; m <= m1; m++) { comb_t *const o = &both[m]; mrc4_reset(&o->c); null4_reset(&o->nu); memset(&o->log, 0, sizeof o->log); rx_init(&o->rx, maxf); o->nres = 0; o->taken = o->was = o->flips = 0; }
    float gprev = 0; long nb = 0;
    float agc = 0; double gs = 0; long bleft = 0, bwait = 0; chan_t cb, es, ei_; chan_new(&cb, kdb, fd / 4, spread, 60 * (2 * uni() - 1)); chan_new(&es, 0, fd, spread, 60 * (2 * uni() - 1)); chan_new(&ei_, 0, fd, spread, 60 * (2 * uni() - 1));
    const float gb = burst < 900 ? (float)pow(10, -burst / 20) : 0, ge = echo < 900 ? (float)pow(10, -echo / 20) : 0; const long le = lround(etau * 1e-9 * FS);
    static cf bw[P]; static uint8_t bon[P];
    for (long p = 0; p < np; p++) {
        const double t = (double)p * P, sec = t / FS; const float gt = (on >= 0 && sec < on) || (offt > 0 && sec >= offt) ? 0 : gi, gone = sec >= away && sec < until, through = sec >= block && sec < unblock ? (float)pow(10, -bdb / 20) : 1;
        cf h[3][4][2]; float lev = 0;
        for (int a = 0; a < 4; a++) { for (int e = 0; e < 2; e++) { h[0][a][e] = gone ? 0 : through * chan_at(&cs, a, t + e * P); h[1][a][e] = gt * chan_at(&ci, a, t + e * P); h[2][a][e] = g2 ? g2 * chan_at(&c2, a, t + e * P) : 0; } const float v = cabsf(h[0][a][0]) + cabsf(h[1][a][0]) + cabsf(h[2][a][0]) + 1.5f * sg; if (v > lev) lev = v; }
        if (gb) { cf hist[3] = { 0 }; for (int k = 0; k < P; k++) { if (bleft > 0) bleft--; else if (bwait > 0) bwait--; else { bleft = (long)(FS * 1e-3 * (0.1 + 1.2 * uni() * uni())); bwait = (long)(bleft * (1 / duty - 1) * 2 * uni()); } bon[k] = bleft > 0;
            hist[2] = hist[1]; hist[1] = hist[0]; hist[0] = gt_[(uint32_t)(uni() * NG)] + I * gt_[(uint32_t)(uni() * NG)]; bw[k] = bon[k] ? 0.5f * gb * (0.7f * hist[0] + 0.9f * hist[1] + 0.7f * hist[2]) / 1.17f * 1.41f : 0; } }
        if (gstep > 0 && uni() < 0.02) gs = gstep * (2 * uni() - 1);
        /* the radio's gain: down at once, up slowly */
        if (agc == 0 || lev > agc) agc = lev; else agc += 0.02f * (lev - agc);
        const float gold = P ? (float)(TOP / agc * pow(10, gs / 20)) : 0, gain = gold; if (gprev == 0) gprev = gain; const int gat = gstep > 0 ? (int)(uni() * P) : 0; const uint32_t g0 = (uint32_t)(uni() * NG);
        cf chan_at_b[4], chan_e[2][4]; for (int a = 0; a < 4; a++) { chan_at_b[a] = gb ? chan_at(&cb, a, t) : 0; chan_e[0][a] = ge ? chan_at(&es, a, t) : 0; chan_e[1][a] = ge ? chan_at(&ei_, a, t) : 0; }
        for (int a = 0; a < 4; a++) {
            const uint32_t gr = (uint32_t)(uni() * NG), gq = g0 + (uint32_t)a * 7919u;
            const long lag = (long)floorf(tau[a]); const float fr = tau[a] - (float)lag;        /* linear between two samples: good to 10 ns or so */
            for (int k = 0; k < P; k++) {
                const long j = p * P + k; const float u = (float)k / P; long j0 = j - lag, j1 = j0 - 1; if (j1 < 0) j1 = 0; if (j0 < 0) j0 = 0; if (j0 >= n) j0 = n - 1; if (j1 >= n) j1 = n - 1;
                cf z = (h[0][a][0] + u * (h[0][a][1] - h[0][a][0])) * (ns > 0 ? (1 - fr) * s[j0] + fr * s[j1] : s[j]) + (h[1][a][0] + u * (h[1][a][1] - h[1][a][0])) * (ns > 0 ? (1 - fr) * q[j0] + fr * q[j1] : q[j]);
                if (q2) z += (h[2][a][0] + u * (h[2][a][1] - h[2][a][0])) * q2[j];
                if (gb && bon[k]) z += chan_at_b[a] * bw[k];
                if (ge && j >= le) z += ge * ((gone ? 0 : chan_e[0][a] * s[j - le]) + gt * chan_e[1][a] * q[j - le]);
                z += sg * gt_[(gr + (uint32_t)k) & (uint32_t)(NG - 1)] + I * sg * gt_[(gq + 3u * (uint32_t)k + 11u) & (uint32_t)(NG - 1)];
                const float gg = k < gat ? gprev : gain, re = roundf(gg * crealf(z) - dcq * 0.25f), im = roundf(gg * cimagf(z) - dcq * 0.25f); x[8 * k + 2 * a] = (int8_t)fmaxf(-128, fminf(127, re)); x[8 * k + 2 * a + 1] = (int8_t)fmaxf(-128, fminf(127, im));
            }
        }
        gprev = gain;
        if (x4) { static FILE *xf; static int8_t fr[4 * P * 8]; if (!xf) xf = fopen(x4, "wb"); memcpy(fr + (p % 4) * P * 8, x, P * 8);
            if (p % 4 == 3) { struct iqp_frame_hdr hd = { IQP_MAGIC, (uint16_t)(p / 4), IQP_FMT_IQ8X4, 100, 4 * P, 880, 0 }; fwrite(&hd, sizeof hd, 1, xf); fwrite(fr, sizeof fr, 1, xf); fflush(xf); } }
        /* the best any weights could do here: ours against one other one and white noise */
        if (sec >= from_t && gt > 0) { float complex g01 = 0; double p0_ = 0, p1_ = 0; for (int a = 0; a < 4; a++) { const cf a0 = (h[0][a][0] + h[0][a][1]) / 2, a1 = (h[1][a][0] + h[1][a][1]) / 2; g01 += conjf(a1) * a0; p0_ += crealf(a0 * conjf(a0)); p1_ += crealf(a1 * conjf(a1)); }
            const double nn_ = 2.0 * sg * sg + (1.0 / 6) / (gain * gain), best_ = (p0_ - crealf(g01 * conjf(g01)) / (p1_ + nn_)) / nn_; bb[nb++] = 10 * log10(best_ + 1e-9); if (p == np - 1) { qsort(bb, (size_t)nb, sizeof(double), cmp); printf("the best possible: 10%% %.1f median %.1f dB\n", bb[nb / 10], bb[nb / 2]); } }
        for (int m = m0; m <= m1; m++) {
        comb_t *const o = &both[m]; null4_t *const nu = &o->nu; int8_t Wt[8];
        if (m == 0) { o->c.dc = dcq; mrc4_iq(&o->c, x, P, yi, yq); }
        else { null4_weights(nu, x, P, (uint32_t)(p * P), dcq, &o->log); memcpy(Wt, nu->W, 8); mrc4_sum(x, P, Wt, dcq, yi, yq); }
        cf cs_ = 0, ci_ = 0; double tot = 0, ps = 0, pi = 0;
        for (int k = 0; k < P; k++) { const int32_t r = yi[k], i = yq[k];
            const cf y = (float)r + I * (float)i, a0 = s[p * P + k], a1 = q[p * P + k]; cs_ += y * conjf(a0); ci_ += y * conjf(a1); tot += crealf(y * conjf(y)); ps += crealf(a0 * conjf(a0)); pi += crealf(a1 * conjf(a1)); }
        double es = crealf(cs_ * conjf(cs_)) / ps; if (ge) { cf ce = 0; double pe = 0; for (int k = 0; k < P; k++) { const long j = p * P + k - le; if (j < 0) continue; const cf y = (float)yi[k] + I * (float)yq[k]; ce += y * conjf(s[j]); pe += crealf(s[j] * conjf(s[j])); } const double e2 = pe > 0 ? crealf(ce * conjf(ce)) / pe : 0; if (e2 > es) es = e2; }
        const double ei = crealf(ci_ * conjf(ci_)) / pi, si = 10 * log10((es + 1e-9) / (fmax(tot - es, tot * 1e-4) + 1e-9)); const int now = gt > 0 && ei > es;
        if (sec >= from_t) { o->res[o->nres++] = si; o->taken += now; o->flips += now != o->was; } o->was = now;
        if (m && trace && p % trace == 0) printf("%7.2f ms  %6.1f dB %s  own %.0f other %.0f known %d heard %d %d seen %d %d turned %u shown %d held %d without %.1f\n", sec * 1e3, si, now ? "OTHER" : "", pw(nu->p[0]), nu->known > 1 ? pw(nu->p[1]) : 0, nu->known, nu->heard[0], nu->heard[1], nu->cam[0].seen, nu->cam[1].seen, o->log.turned, nu->shown, nu->held, nu->without * 1e3 / FS);
        rx_piece(&o->rx, yi, yq, P, sec, m == m1);
        }
    }
    /* fields: ours when the picture is like that of our signal alone at the same time */
    for (int m = m0; m <= m1; m++) {
    comb_t *const o = &both[m]; const rx_t *const rx = &o->rx; double *const res = o->res; const long nres = o->nres; int good = 0, theirs = 0;
    for (int f = 0; f < rx->fields; f++) { const double t = fabs(rx->when[f]); if (t < from_t + 0.02) continue; float best = -1, bo = -1; for (int g = 0; g < ref.fields; g++) if (fabs(fabs(ref.when[g]) - t) < 0.009) best = fmaxf(best, like(rx->thumb + (size_t)f * TH_W * TH_H, ref.thumb + (size_t)g * TH_W * TH_H)); for (int g = 0; g < oth.fields; g++) if (fabs(fabs(oth.when[g]) - t) < 0.009) bo = fmaxf(bo, like(rx->thumb + (size_t)f * TH_W * TH_H, oth.thumb + (size_t)g * TH_W * TH_H)); if (best > 0.95f && best > bo) good++; else if (bo > 0.95f) theirs++; }
    int allr = 0; for (int g = 0; g < ref.fields; g++) if (fabs(ref.when[g]) >= from_t + 0.02) allr++;
    qsort(res, (size_t)nres, sizeof(double), cmp); long bad = 0; for (long k = 0; k < nres; k++) bad += res[k] < 8;
    if (m0 != m1 || seeds) printf("seed %d mode %d: ", seed, m);
    printf("sinr 1%% %.1f 10%% %.1f med %.1f bad %.2f taken %.2f flips %d fields %d ours %d theirs %d turned %u\n", res[nres / 100], res[nres / 10], res[nres / 2], 100.0 * bad / nres, 100.0 * o->taken / nres, o->flips, allr, good, theirs, o->log.turned); fflush(stdout);
    }
    }
    return 0;
}
