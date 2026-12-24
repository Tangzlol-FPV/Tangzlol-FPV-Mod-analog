// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (c) 2026 Tangzlol_FPV (Tangzlol-FPV Mod analog, a fork of tinkerglass)
/* fuzz.c <seed> <frames>, built with guard.c: frames of any size with anything in them: silence, noise, the ends of the scale, two cameras' lines, jumps in the place, gaps, starts anew. Nothing is judged but that it ends, stays in its memory and in bounds */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "null4.h"
extern unsigned long long g_calls;
static uint64_t r = 88172645463325252ull;
static uint32_t rnd(void) { r ^= r << 13; r ^= r >> 7; r ^= r << 17; return (uint32_t)(r >> 16); }
static double u(void) { return rnd() / 4294967296.0; }
int main(int c, char **v)
{
    const int seed = c > 1 ? atoi(v[1]) : 1, calls = c > 2 ? atoi(v[2]) : 20000;
    r ^= (uint64_t)seed * 0x9E3779B97F4A7C15ull; for (int k = 0; k < 20; k++) rnd();
    static int8_t s[8 * 8192]; static int16_t yi[8192], yq[8192]; static null4_t m; null4_reset(&m);
    uint32_t pos = rnd(); double ph[2] = { 0 }, at[2] = { u() * 976, u() * 976 }, field[2] = { u() * 262, u() * 262 }; float g[2][8]; int what = 0, left = 0; double line[2] = { 976.19, 976.25 }, amp[2] = { 60, 40 };
    for (int t = 0; t < 2; t++) for (int a = 0; a < 8; a++) g[t][a] = (float)(u() * 2 - 1);
    unsigned long long out = 0; int nan = 0, known = 0;
    for (int k = 0; k < calls; k++) {
        if (left-- <= 0) { what = rnd() % 8; left = 1 + rnd() % 400; amp[0] = u() * 90; amp[1] = u() * 90; if (rnd() % 4 == 0) line[rnd() % 2] = rnd() % 2 ? 983.04 + u() * 0.1 : 976.19 + u() * 0.1; if (rnd() % 3 == 0) for (int a = 0; a < 8; a++) g[rnd() % 2][a] = (float)(u() * 2 - 1); }
        const int n = rnd() % 5 ? 2016 : rnd() % 3 ? 1 + (int)(rnd() % 8192) : 1 + (int)(rnd() % 40);
        if (what == 0) memset(s, (int)(rnd() % 256) - 128, sizeof s);
        else if (what == 1) for (int i = 0; i < 8 * n; i++) s[i] = (int8_t)(rnd() & 255);
        else if (what == 2) for (int i = 0; i < 8 * n; i++) s[i] = rnd() & 1 ? 127 : -128;
        else for (int i = 0; i < n; i++) {
            float x[8] = { 0 };
            for (int q = 0; q < 2; q++) if (what != 3 + q) {
                at[q] += 1; if (at[q] >= line[q]) { at[q] -= line[q]; if (++field[q] >= 262.5) field[q] -= 262.5; }
                const double f = at[q] / line[q], lv = field[q] < 6 ? (f < 0.44 ? -0.5 : 0) : f < 0.0707 ? -0.5 : f < 0.15 || f > 0.975 ? 0 : 0.9 * ((int)(f * 24) * 7 % 11) / 11;
                ph[q] += lv; const float cs = (float)(amp[q] * cos(ph[q])), sn = (float)(amp[q] * sin(ph[q]));
                for (int a = 0; a < 4; a++) { x[2 * a] += cs * g[q][2 * a] - sn * g[q][2 * a + 1]; x[2 * a + 1] += cs * g[q][2 * a + 1] + sn * g[q][2 * a]; }
            }
            for (int a = 0; a < 8; a++) { const float y = x[a] + (float)(rnd() % 21) - 10; s[8 * i + a] = (int8_t)(y > 127 ? 127 : y < -128 ? -128 : y); }
        }
        const uint32_t e = rnd() % 600;
        if (e == 0) null4_reset(&m);
        else if (e < 6) { const uint32_t lost = rnd() % 4 ? rnd() % 200000 : rnd() % 3 ? rnd() : 15360000u * (rnd() % 100); pos += lost; null4_gap(&m, lost); }
        else if (e == 6) pos = rnd();                                        /* a jump that nobody told */
        null4_log_t log = { 0 }; null4_iq(&m, s, n, pos, (int)(rnd() % 7) - 3, yi, yq, rnd() % 9 ? &log : NULL); pos += (uint32_t)n;
        for (int i = 0; i < n; i += 97) out += (unsigned)abs(yi[i]) + (unsigned)abs(yq[i]);
        for (int q = 0; q < 2; q++) { nan += !isfinite(m.cam[q].line) || !isfinite(m.cam[q].over) || !isfinite(m.cam[q].late) || !isfinite(m.cam[q].v[0]) || !isfinite(m.cam[q].v[2]); known += m.cam[q].sync > 0; }
        for (int a = 0; a < 8; a++) nan += !isfinite(((float *)m.p)[a]);
        if (nan) { printf("seed %d: not a number after call %d (what %d, n %d)\n", seed, k, what, n); return 1; }
    }
    printf("seed %d: %d calls, sum %llu, cameras known in %.0f %%\n", seed, calls, out, known * 50.0 / calls); return 0;
}
