// SPDX-License-Identifier: AGPL-3.0-or-later
/* iqreplay: a recording of the radio's frames (view/iqrec.h) through the reception code on a PC, as fast as it goes.
 * (Tangzlol-FPV Mod.) For numbers to compare a change against: what the decoder made of the same samples, and what
 * each step cost on this machine.
 *
 * It is NOT analog_view: view.c's threads, pacing, screen and radio are left out, and its steps from a frame to a field
 * (clean, block_done, decode, field_end) are written again here, in one thread and in the same order. The parts under
 * them are the viewer's own files: iqlp.c, offset.c, antenna.h, video.h, fm_cvbs_demod.c. So a change in those shows
 * here; a change in view.c's glue does not, until it is made here too. The times are this machine's, one thread, wall
 * clock, and say nothing about the goggles' latency; nor does anything here see when within a field a line is ready.
 * As `analog_view -r` and unlike the live viewer, the offset is measured from the first field on and never learnt again
 * at a gain step (a recording has no gain for most frames): for a weak signal that is kinder than the goggles are.
 *
 *   cc -O3 -std=gnu11 test/iqreplay.c view/iqlp.c view/offset.c view/mrc4.c view/null4.c -lm -o iqreplay
 *   iqreplay file.iqp [-n seconds] [-l 0|1] [-c 0|1|2] [-b 0|1] [-y 0|1] [-x 0|1] [-w 10|20] [-d field -o out.pgm] [-q]
 * -l channel_filter, -c click_filter, -b steady_black, -y sync_flywheel, -x block_others: the settings, at their defaults (1 2 1 1 0).
 * Only IQP_FMT_IQ8_MRC4, IQ8X4, PHASE8 and IQ44 frames; the others end it with a message.
 * IQ8X4 frames (the four antennas' own samples: recorded with cp_offload off or block_others on) are combined here, as the
 * goggles do; -w is the bandwidth they were taken at, 20 MHz if not said. For them it also prints how much of what the antennas
 * hear lies beside the strongest transmitter: with one transmitter on the air, that is how deep another one like it could be nulled. */
#ifndef CVBS_OUT_YUV
#define CVBS_OUT_YUV
#endif
#include "../view/fm_cvbs_demod.c"
#include "../view/antenna.h"
#include "../view/iq_pack.h"
#include "../view/iqlp.h"
#include "../view/iqrec.h"
#include "../view/mrc4.h"
#include "../view/null4.h"
#include "../view/offset.h"
#include "../view/video.h"
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define RATE  15360000u
#define PIECE 2048u             /* as view.c's decode() */

static fm_cvbs_demod_t D;
static uint64_t ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
}

static struct { unsigned fields, clear, lines; uint64_t jumps, steps; uint32_t on_time, line_ctr; } S, T;    /* a second, all */
static struct { uint64_t jumps, steps; uint32_t hsync0; int h; } F;        /* the field being drawn; h as view.c's field_begin takes it */
#define FNV0 14695981039346656037ull    /* FNV-1a, 64 bits */
static uint64_t g_luma = FNV0, g_chroma = FNV0, g_lnoise = FNV0, g_hash_ns;
static unsigned g_coloured;             /* fields that ended with the colour locked */
static long g_dump = -1; static const char *g_dump_to; static int g_dump_failed;
static uint64_t fnv(uint64_t h, const uint8_t *p, size_t n) { while (n--) h = (h ^ *p++) * 1099511628211ull; return h; }

static void field_end(void) {
    const unsigned lines = D.hsync_count - F.hsync0;
    const int clear = lines > 200 && F.jumps * 100ull < F.steps * (uint64_t)NOISE_CLEAR;
    S.fields++; S.clear += (unsigned)clear; S.lines += lines; S.jumps += F.jumps; S.steps += F.steps;
    const int h = F.h;
    const uint64_t t0 = ns();
    g_coloured += D.color_locked != 0;
    g_luma = fnv(g_luma, D.out_y[0], (size_t)h * CVBS_OUT_W);
    for (int p = 0; p < 2; p++) g_chroma = fnv(g_chroma, D.out_c[p][0], (size_t)h * CVBS_OUT_W / 2);
    g_lnoise = fnv(g_lnoise, D.line_noise, (size_t)h);
    if (g_dump >= 0 && (long)(T.fields + S.fields - 1) == g_dump && g_dump_to) {
        FILE *f = fopen(g_dump_to, "wb");
        if (!f || fprintf(f, "P5\n%d %d\n255\n", CVBS_OUT_W, h) < 0 || fwrite(D.out_y, CVBS_OUT_W, (size_t)h, f) != (size_t)h) { perror(g_dump_to); g_dump_failed = 1; }
        if (f && fclose(f) != 0) g_dump_failed = 1;
    }
    g_hash_ns += ns() - t0;             /* the harness's own work, not the decoder's */
    F.jumps = F.steps = 0; F.hsync0 = D.hsync_count; F.h = D.out_h == 288 ? 288 : 240;
}

/* The four antennas' samples of one kind: how strong each antenna is, and what lies beside the strongest transmitter's place on them, against it.
 * That is the covariance's eigenvalues: the second is the next transmitter, or what the receivers make of the first one unlike each other, the
 * last two are noise. A histogram of whole dB over pieces of 2048 samples */
#define DB_MOST 60
static struct { double ant[4]; unsigned pieces, next[DB_MOST + 1], noise[DB_MOST + 1]; } B;
static void beside(const int8_t *s, int n, int dc) {
    enum { PC = 2048 };
    for (int at = 0; at + PC <= n; at += PC) {
        /* Hermitian 4x4 as a symmetric 8x8 of reals: each eigenvalue comes twice */
        double re[4][4] = { { 0 } }, im[4][4] = { { 0 } }, M[8][8];
        for (int k = at; k < at + PC; k += 4) {
            double x[4], y[4];
            for (int a = 0; a < 4; a++) { x[a] = s[8 * k + 2 * a] + dc / 4.0; y[a] = s[8 * k + 2 * a + 1] + dc / 4.0; }
            for (int a = 0; a < 4; a++) for (int b = 0; b < 4; b++) { re[a][b] += x[a] * x[b] + y[a] * y[b]; im[a][b] += y[a] * x[b] - x[a] * y[b]; }
        }
        for (int a = 0; a < 4; a++) for (int b = 0; b < 4; b++) { M[a][b] = M[a + 4][b + 4] = re[a][b]; M[a][b + 4] = -im[a][b]; M[a + 4][b] = im[a][b]; }
        for (int a = 0; a < 4; a++) B.ant[a] += re[a][a] / (PC / 4);
        for (int sweep = 0; sweep < 12; sweep++) for (int p = 0; p < 8; p++) for (int q = p + 1; q < 8; q++) {     /* Jacobi */
            if (fabs(M[p][q]) < 1e-12 * (M[p][p] + M[q][q]) + 1e-30) continue;
            const double th = (M[q][q] - M[p][p]) / (2 * M[p][q]), t = (th < 0 ? -1 : 1) / (fabs(th) + sqrt(th * th + 1)), c = 1 / sqrt(t * t + 1), sn = t * c;
            for (int k = 0; k < 8; k++) { const double u = M[k][p], v = M[k][q]; M[k][p] = c * u - sn * v; M[k][q] = sn * u + c * v; }
            for (int k = 0; k < 8; k++) { const double u = M[p][k], v = M[q][k]; M[p][k] = c * u - sn * v; M[q][k] = sn * u + c * v; }
        }
        double e[8];
        for (int k = 0; k < 8; k++) e[k] = fmax(M[k][k], 0);       /* none is below nothing but by rounding */
        for (int k = 0; k < 8; k++) for (int j = k + 1; j < 8; j++) if (e[j] > e[k]) { const double t = e[k]; e[k] = e[j]; e[j] = t; }
        const int next = (int)lrint(10 * log10((e[0] + 1e-9) / (e[2] + 1e-9))), noise = (int)lrint(10 * log10((e[0] + 1e-9) / ((e[4] + e[6]) / 2 + 1e-9)));
        B.next[next > DB_MOST ? DB_MOST : next]++; B.noise[noise > DB_MOST ? DB_MOST : noise]++; B.pieces++;
    }
}
static int share_of(const unsigned *h, double share) {
    unsigned sum = 0;
    for (int k = 0; k <= DB_MOST; k++) if ((sum += h[k]) >= share * B.pieces) return k;
    return DB_MOST;
}

static void second_end(double at, int quiet) {
    const uint32_t on = D.hsync_on_time - S.on_time, all = D.line_ctr - S.line_ctr;
    if (!quiet) printf("t=%5.1f fields=%u clear=%u noise=%.2f%% lines/field=%.1f on_time=%.1f%%\n", at, S.fields, S.clear,
                       S.steps ? 100.0 * (double)S.jumps / (double)S.steps : 0.0, S.fields ? (double)S.lines / S.fields : 0.0,
                       all ? 100.0 * on / all : 0.0);
    T.fields += S.fields; T.clear += S.clear; T.lines += S.lines; T.jumps += S.jumps; T.steps += S.steps;
    memset(&S, 0, sizeof S);
    S.on_time = D.hsync_on_time; S.line_ctr = D.line_ctr;
}

int main(int argc, char **argv) {
    const char *path = NULL, *usage = "usage: iqreplay file.iqp [-n s] [-l 0|1] [-c 0|1|2] [-b 0|1] [-y 0|1] [-x 0|1] [-w 10|20] [-d field -o out.pgm] [-q]\n";
    double limit = 0;
    int lowpass = 1, click = 2, steady = 1, flywheel = 1, quiet = 0, null = 0, dc = 3;
    for (int i = 1; i < argc; i++) {
        if (argv[i][0] != '-') { path = argv[i]; continue; }
        if (!argv[i][1] || argv[i][2]) { fprintf(stderr, "unknown option %s\n%s", argv[i], usage); return 2; }
        if (argv[i][1] == 'q') { quiet = 1; continue; }
        if (i + 1 >= argc) { fprintf(stderr, "%s needs a value\n", argv[i]); return 2; }
        const char o = argv[i][1], *v = argv[++i];
        if (o == 'o') { g_dump_to = v; continue; }
        char *end;
        const double x = strtod(v, &end);
        const int max = o == 'c' ? 2 : 1;
        if (end == v || *end || x < 0) { fprintf(stderr, "-%c %s: not a number from 0\n", o, v); return 2; }
        if (o == 'n') { if (x <= 0) { fprintf(stderr, "-n: more than 0 seconds\n"); return 2; } limit = x; }
        else if (o == 'd') g_dump = (long)x;
        else if (o == 'w') { if (x != 10 && x != 20) { fprintf(stderr, "-w %s: 10 or 20\n", v); return 2; } dc = x == 20 ? 3 : 2; }     /* as view.c's g_mrc4_dc */
        else if (o != 'l' && o != 'c' && o != 'b' && o != 'y' && o != 'x') { fprintf(stderr, "unknown option -%c\n%s", o, usage); return 2; }
        else if (x != (int)x || x > max) { fprintf(stderr, "-%c %s: 0 to %d\n", o, v, max); return 2; }
        else *(o == 'l' ? &lowpass : o == 'c' ? &click : o == 'b' ? &steady : o == 'x' ? &null : &flywheel) = (int)x;
    }
    if ((g_dump >= 0) != (g_dump_to != NULL)) { fprintf(stderr, "-d and -o go together\n"); return 2; }
    FILE *fp = path ? fopen(path, "rb") : NULL;
    if (!fp) { if (path) perror(path); else fputs(usage, stderr); return 2; }
    static char big[1 << 20];
    setvbuf(fp, big, _IOFBF, sizeof big);

    fm_cvbs_init(&D, RATE, 1);
    D.despike = click; D.steady_black = steady; D.flywheel = flywheel;
    F.h = D.out_h == 288 ? 288 : 240;
    static uint8_t lut[IQP_LUT_SIZE], iq44[256];
    iqp_build_phase_lut(lut);
    iqp_build_iq44_lut(iq44);
    if (null && !flywheel) { fprintf(stderr, "block_others needs sync_flywheel, as in the viewer: by strength\n"); null = 0; }
    static iqlp_t lp;
    static antenna_join_t join;
    iqlp_reset(&lp);
    static union { struct iqp_frame_hdr h; uint8_t bytes[IQREC_FRAME]; } r;
    static uint8_t ph[OFFSET_BLOCK];

    uint64_t samples = 0, decoded = 0, frames = 0, lost_all = 0, t_phase = 0, t_offset = 0, t_decode = 0, next = RATE;
    uint64_t lost = 0;
    int rc = 0;
    static mrc4_t mrc;
    static null4_t others;
    null4_log_t log = { 0 };
    mrc.dc = dc;
    null4_reset(&others);
    while (!limit || (double)samples < limit * RATE) {
        const size_t got = fread(&r.h, 1, sizeof r.h, fp);
        if (got != sizeof r.h) {
            if (got || ferror(fp)) { fprintf(stderr, "frame %" PRIu64 ": cut short\n", frames); rc = 1; }
            break;
        }
        const uint32_t body = iqrec_payload(&r.h);
        if (r.h.magic != IQP_MAGIC || !iqrec_known(&r.h) || r.h.n > OFFSET_BLOCK || body + sizeof r.h > sizeof r.bytes) {
            fprintf(stderr, "frame %" PRIu64 ": not a frame\n", frames); rc = 1; break;
        }
        if (fread(r.bytes + sizeof r.h, 1, body, fp) != body) { fprintf(stderr, "frame %" PRIu64 ": cut short\n", frames); rc = 1; break; }
        frames++;
        lost += r.h.lost; lost_all += r.h.lost;
        if (!r.h.n) continue;
        const uint8_t *src = r.bytes + sizeof r.h;
        const uint32_t fmt = r.h.fmt & IQP_FMT_MASK;
        int n = r.h.n;
        const int ant = (int)IQP_FMT_ANT(r.h.fmt);

        uint64_t t0 = ns();
        if (fmt == IQP_FMT_IQ8_MRC4) {
            uint32_t p0;
            memcpy(&p0, src, sizeof p0);
            if (lost) iqlp_reset(&lp);                  /* no history across a gap */
            if (n > IQLP_MAX) n = IQLP_MAX;
            iqlp_load8(&lp, (const int8_t *)src + IQP_IQ8_MRC4_PRELUDE, n, (int)(IQP_IQ8_MRC4_UP(p0) & 3u));
            if (lowpass) iqlp_phase(&lp, n, lut, ph);
            else iqlp_bare(&lp, n, lut, ph);
        } else if (fmt == IQP_FMT_IQ8X4) {
            if (lost) { iqlp_reset(&lp); null4_gap(&others, lost > UINT32_MAX ? UINT32_MAX : (uint32_t)lost); }
            if (n > IQLP_MAX) n = IQLP_MAX;
            if (null) null4_iq(&others, (const int8_t *)src, n, (uint32_t)(samples + lost), dc, iqlp_i(&lp), iqlp_q(&lp), &log);
            else mrc4_iq(&mrc, (const int8_t *)src, n, iqlp_i(&lp), iqlp_q(&lp));
            if (lowpass) iqlp_phase(&lp, n, lut, ph);
            else iqlp_bare(&lp, n, lut, ph);
        } else if (fmt == IQP_FMT_IQ44) {
            for (int i = 0; i < n; i++) ph[i] = iq44[src[i]];
        } else if (fmt == IQP_FMT_PHASE8) {
            memcpy(ph, src, (size_t)n);
        } else { fprintf(stderr, "frame %" PRIu64 ": format %u is not played here\n", frames - 1, fmt); rc = 1; break; }
        uint64_t t1 = ns();
        float d[2];
        offset_remove(ph, n, ant, 1, d);                /* measure: as view.c does for a recording */
        antenna_join(&join, ph, n, ant, !lost);
        uint64_t t2 = ns();
        F.jumps += noise_steps(ph, n); F.steps += (unsigned)n;
        int gone = 0;
        for (uint64_t left = lost; left; ) {            /* fm_cvbs_skip takes 32 bits */
            const uint32_t k = left > 0x40000000u ? 0x40000000u : (uint32_t)left;
            gone += fm_cvbs_skip(&D, k); left -= k;
        }
        if (gone > 0) field_end();
        const uint8_t *q = ph;
        for (unsigned left = (unsigned)n, k; left; left -= k, q += k) {
            k = left < PIECE ? left : PIECE;
            if (fm_cvbs_process_phase8(&D, q, k) > 0) {
                field_end();
                int32_t since; float field;                 /* as view.c's fields_tell and null_others */
                if (null && fm_cvbs_field(&D, &since, &field))
                    null4_lines(&others, (uint32_t)(samples + lost) + (unsigned)n - (left - k) - (uint32_t)since + (lowpass ? 0 : IQLP_LATE), D.p_est, field,
                                D.lv_n ? D.lv_sync : D.sync_h_ema);
            }
        }
        uint64_t t3 = ns();
        if (fmt == IQP_FMT_IQ8X4) beside((const int8_t *)src, n, dc);
        t_phase += t1 - t0; t_offset += t2 - t1; t_decode += t3 - t2;
        samples += (uint64_t)n + lost; decoded += (uint64_t)n;
        lost = 0;
        while (samples >= next) { second_end((double)next / RATE, quiet); next += RATE; }
    }
    fclose(fp);
    second_end((double)samples / RATE, 1);
    t_decode -= g_hash_ns < t_decode ? g_hash_ns : t_decode;
    const double secs = (double)samples / RATE, work = (double)(t_phase + t_offset + t_decode) / 1e9;
    printf("frames %" PRIu64 ", samples %" PRIu64 " (%.3f s), lost %" PRIu64 "\n", frames, samples, secs, lost_all);
    printf("settings: channel_filter=%d click_filter=%d steady_black=%d sync_flywheel=%d; standard %s\n", lowpass, click, steady, flywheel,
           D.out_h == 288 ? "PAL (288 lines)" : "NTSC (240 lines)");
    printf("fields %u, clear %u (%.2f%%), noise %.3f%%, lines/field %.2f, on_time %.2f%%\n", T.fields, T.clear,
           T.fields ? 100.0 * T.clear / T.fields : 0.0, T.steps ? 100.0 * (double)T.jumps / (double)T.steps : 0.0,
           T.fields ? (double)T.lines / T.fields : 0.0, D.line_ctr ? 100.0 * D.hsync_on_time / D.line_ctr : 0.0);
    printf("hashes of every field as it ended: luma %016" PRIx64 " chroma %016" PRIx64 " line_noise %016" PRIx64 "; colour locked in %u fields\n",
           g_luma, g_chroma, g_lnoise, g_coloured);
    if (B.pieces) {
        double most = 1e-9;
        for (int a = 0; a < 4; a++) if (B.ant[a] > most) most = B.ant[a];
        printf("four antennas: %.1f %.1f %.1f %.1f dB of the strongest, its level %.1f of 127; combined %s\n", 10 * log10(B.ant[0] / most + 1e-9), 10 * log10(B.ant[1] / most + 1e-9),
               10 * log10(B.ant[2] / most + 1e-9), 10 * log10(B.ant[3] / most + 1e-9), sqrt(most / B.pieces), null ? "with others nulled" : "by strength");
        printf("beside the strongest transmitter (dB under it; half of the time, a tenth of it at least): the next thing %d, %d; noise an antenna %d, %d\n",
               share_of(B.next, 0.5), share_of(B.next, 0.1), share_of(B.noise, 0.5), share_of(B.noise, 0.1));
    }
    if (log.pieces) printf("nulling: another transmitter heard %.1f %% of the time, %+.1f dB against ours; ours silent %.1f %%, the lines turned %u, the other one shown %.1f %%\n",
                           100.0 * log.with / log.pieces, log.with ? log.level / log.with : 0.0, 100.0 * log.silent / log.pieces, log.turned, 100.0 * log.shown / log.pieces);
    if (decoded) printf("this machine, one thread, wall clock: phase %.2f ns/sample, offset %.2f, decode %.2f; %.3f s of work for %.3f s of signal (%.1f%% of real time)\n",
                        (double)t_phase / (double)decoded, (double)t_offset / (double)decoded, (double)t_decode / (double)decoded, work, secs,
                        secs > 0 ? 100.0 * work / secs : 0.0);
    return rc || g_dump_failed;
}
