// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (c) 2026 Tangzlol_FPV (Tangzlol-FPV Mod analog, a fork of tinkerglass)
/* How evenly do a real camera's lines come? Plays a recording of combined samples (view/iqrec.h, IQ8_MRC4) through the viewer's low-pass and decoder and prints
 * a line for each field: the sample its line 0 began at, a line's length and the sync's height as the decoder has them. drift.py reads that. With -s: the level
 * round the lines' starts instead, by line number, in sync heights under and over blanking, averaged over the fields.
 *   gcc -O3 -std=gnu11 -I . docs/tangzlol/evidence/null4/lines.c mods/analog/view/iqlp.c mods/analog/view/offset.c -lm -o lines        (from the repository's root)
 *   lines recording.iqp > lines.txt; python drift.py lines.txt; lines recording.iqp -s */
#ifndef CVBS_OUT_YUV
#define CVBS_OUT_YUV
#endif
#include "mods/analog/view/fm_cvbs_demod.c"
#include "mods/analog/view/iqlp.h"
#include "mods/analog/view/iqrec.h"
#include "mods/analog/view/offset.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define P 2016
enum { A = 48, B = 136, FIELDS = 720 };
static struct { double at; float sync, blank; } F[FIELDS];
int main(int argc, char **argv)
{
    static fm_cvbs_demod_t d; static iqlp_t lp; static uint8_t lut[IQP_LUT_SIZE], ph[OFFSET_BLOCK], b[1 << 17];
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL; const int starts = argc > 2 && !strcmp(argv[2], "-s");
    if (!f) { fprintf(stderr, "usage: lines recording.iqp [-s]\n"); return 2; }
    const uint64_t keep = 15360000ull * 12; int8_t *raw = starts ? malloc(2 * keep) : NULL;
    iqp_build_phase_lut(lut); fm_cvbs_init(&d, 15360000, 1); d.despike = 2; d.steady_black = 1; d.flywheel = 1; iqlp_reset(&lp);
    struct iqp_frame_hdr h; uint64_t pos = 0; int have = 0, prev = -1, nf = 0;
    while (fread(&h, 1, sizeof h, f) == sizeof h) {
        const size_t body = 16 + 2u * h.n; if (h.magic != IQP_MAGIC || (h.fmt & 15) != IQP_FMT_IQ8_MRC4 || fread(b, 1, body, f) != body) break;
        if (prev >= 0 && (uint16_t)(prev + 1) != h.seq) fprintf(stderr, "a gap at %.3f s\n", (double)pos / 15.36e6);
        prev = h.seq; const int8_t *x = (const int8_t *)b + 16;
        for (unsigned k = 0; k < h.n; k++) {
            if (raw && pos < keep) { raw[2 * pos] = x[2 * k]; raw[2 * pos + 1] = x[2 * k + 1]; }
            iqlp_i(&lp)[have] = (int16_t)(x[2 * k] * 60); iqlp_q(&lp)[have] = (int16_t)(x[2 * k + 1] * 60); pos++;
            if (++have < P) continue;
            have = 0; iqlp_phase(&lp, P, lut, ph); int32_t ago; float field;
            if (fm_cvbs_process_phase8(&d, ph, P) > 0 && fm_cvbs_field(&d, &ago, &field)) {
                const uint64_t at = pos - (uint64_t)ago; const float sync = d.lv_n ? d.lv_sync : d.sync_h_ema, blank = d.lv_n ? d.lv_blank : d.blank_ref;
                if (!starts) printf("%llu %.4f %.4f\n", (unsigned long long)at, d.p_est, sync);
                else if (nf < FIELDS && pos < keep) { F[nf].at = (double)at; F[nf].sync = sync; F[nf].blank = blank; nf++; }
            }
        }
        if (starts && pos > keep) break;
    }
    if (!starts) return 0;
    static double S[263][A + B]; static long N[263]; const double L = (F[nf - 1].at - F[60].at) / rint((F[nf - 1].at - F[60].at) / 976.19);
    for (int k = 60; k + 1 < nf; k++) for (int l = 0; l < 263; l++) {
        if (l * L > F[k + 1].at - F[k].at - 0.4 * L) continue;
        const int8_t *p = raw + 2 * lrint(F[k].at + l * L);
        for (int o = -A; o < B; o++) S[l][o + A] += (atan2f((float)p[2 * o + 1] * p[2 * o - 2] - (float)p[2 * o] * p[2 * o - 1], (float)p[2 * o] * p[2 * o - 2] + (float)p[2 * o + 1] * p[2 * o - 1]) - F[k].blank) / F[k].sync;
        N[l]++;
    }
    printf("samples from the line's start; 0 blanking, -1 the sync's tip; %d fields\nline |", nf - 61); for (int o = -A; o < B; o += 8) printf("%6d", o); printf("\n");
    static const int show[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 14, 19, 21, 30, 100, 200, 250, 258, 259, 260, 261, 262 };
    for (unsigned q = 0; q < sizeof show / sizeof *show; q++) { const int l = show[q]; if (!N[l]) continue; printf("%4d |", l); for (int o = 0; o < A + B; o += 8) { double s = 0; for (int j = 0; j < 8; j++) s += S[l][o + j]; printf("%6.2f", s / 8 / (double)N[l]); } printf("\n"); }
    return 0;
}
