// SPDX-License-Identifier: AGPL-3.0-or-later
/* rules.c: what null4.c does in the situations that the README's table tells of: who is ours, for how long, how soon. The signals are the unit test's: its generator is used as it is.
 *   gcc -O3 -march=native -std=gnu11 docs/tangzlol/evidence/null4/rules.c mods/analog/view/null4.c mods/analog/view/mrc4.c -lm -o rules
 *   sh docs/tangzlol/evidence/null4/rules.sh ./rules <processes>                all of them, some seeds each
 * Both cameras are NTSC; with PAL=1 in the environment ours is PAL, with PAL=2 the other one, with PAL=3 both */
#define main null4_test_main
#include "../../../../mods/analog/test/null4_test.c"
#undef main
static air_t w; static null4_t m; static int16_t yi[N], yq[N];
static double ms(int p) { return p * (double)N * 1e3 / RATE; }
static int whose(void) { return share(yi, yq, w.ours) > 10 ? 1 : share(yi, yq, w.theirs) > 10 ? 2 : 0; }
int main(int argc, char **argv)
{
    const char *what = argc > 1 ? argv[1] : "show"; const double x = argc > 2 ? atof(argv[2]) : 0; const int seed = argc > 3 ? atoi(argv[3]) : 1;
    g_rnd = 88172645463325252ull + (uint64_t)seed;
    for (int k = 0; k < 65536; k++) { double u = rnd(), v = rnd(); if (u < 1e-12) u = 1e-12; g_gauss[k] = (float)(sqrt(-2 * log(u)) * cos(2 * M_PI * v)); }
    for (int k = 0; k < 4096; k++) { g_wave[0][k] = (float)cos(2 * M_PI * k / 4096); g_wave[1][k] = (float)sin(2 * M_PI * k / 4096); }
    null4_log_t log; memset(&log, 0, sizeof log); null4_reset(&m); air_init(&w, 200 + (uint64_t)seed, 976.25, 71234.5);
    const int S = RATE / N, pal = getenv("PAL") ? atoi(getenv("PAL")) : 0;         /* pieces a second */
    if (pal & 1) { w.a.pal = 1; w.a.line = 983.04; }
    if (pal & 2) { w.b.pal = 1; w.b.line = 983.10; }
    if (!strcmp(what, "show")) {                        /* ours, the other one from 0.3 s on, ours off at 0.8 s: when does the other one's picture come */
        int first = -1, gone = -1; const int off = S * 8 / 10;
        for (int p = 0; p < off + S * 3 / 2; p++) {
            air_next(&w, p < off ? 1 : 0, p >= S * 3 / 10 ? 1 : 0, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, &log);
            if (p >= off && first < 0 && whose() == 2) first = p - off;
            if (p > off && gone < 0 && whose() != 1) gone = p - off;
        }
        printf("seed %d: ours off with the other one on: the other one's picture after %.1f ms\n", seed, ms(first));
    } else if (!strcmp(what, "burst_alone")) {          /* ours for 0.5 s, then only something without a camera, all the time: whose name does it get */
        const int off = S / 2; int own = -1; w.noise = 1; unsigned silent = 0;
        for (int p = 0; p < off + S; p++) {
            memset(&log, 0, sizeof log);
            air_next(&w, p < off ? 1 : 0, p >= S * 3 / 10 ? 1 : 0, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, &log);
            if (p >= off) { silent += log.silent; if (own < 0 && !log.silent && whose() == 2) own = p - off; }
        }
        printf("seed %d: something without a camera alone on the air: heard in ours' name after %.1f ms; the log says ours silent in %.1f %% of the next second, picture of %s\n", seed, own < 0 ? -1 : ms(own), 100.0 * silent / S, whose() == 2 ? "the other one (no camera)" : "nobody");
    } else if (!strcmp(what, "log")) {                  /* a pilot alone with bursts of 1 ms every x ms, each from somewhere else: the numbers of the log's line */
        const int each = (int)lrint(x * RATE / 1e3 / N), len = 8; int bad = 0; w.noise = 1; const float lb = argc > 4 ? (float)atof(argv[4]) : 1;
        for (int p = 0; p < 10 * S; p++) {
            if (each && p % each == 0) w.pb = place(5000 + (uint64_t)p);
            const int b = each && p > S / 5 && p % each < len;
            air_next(&w, 1, b ? lb : 0, 0.05f, 45 / (1 + lb)); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, &log); if (p > S / 5) bad += whose() != 1;
        }
        printf("seed %d: alone, bursts of 1 ms every %.1f ms, %+.0f dB: | another one %.0f%% (%+.1f dB), ours silent %.1f%%, turned %u, the other shown %.1f%%; without the picture %.2f %%\n", seed, x, 20 * log10(lb), log.with * 100.0 / log.pieces,
               log.with ? log.level / log.with : 0, log.silent * 100.0 / log.pieces, log.turned, log.shown * 100.0 / log.pieces, 100.0 * bad / (10 * S));
    } else if (!strcmp(what, "gone")) {                 /* ours away for x s. mode: 0 the other one beside ours before; 1 it comes on `gap` s after ours was gone. anew: 0 the camera ran on, 1 switched on anew */
        const int mode = argc > 4 ? atoi(argv[4]) : 0, anew = argc > 5 ? atoi(argv[5]) : 0, off = S * 6 / 10, on = off + (int)(x * S), end = on + S * 3 / 2; int own = 0, last = 0;
        const double gap = argc > 6 ? atof(argv[6]) : 0.2; const int from = mode ? off + (int)(gap * S) : S * 3 / 10; char came[60]; snprintf(came, sizeof came, "came on %.1f s after ours went", gap);
        for (int p = 0; p < end; p++) {
            if (anew && p == on - 20) w.a.at += 100300;
            air_next(&w, p >= off && p < on ? 0 : 1, p >= from ? 1 : 0, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, &log);
            const int who = whose();
            if (p >= on) { own += who == 1; if (who != 1) last = p - on + 1; }
        }
        printf("seed %d: the other one %s, ours away for %.1f s, back with its camera %s: ours in %.0f %% of the next 1.5 s, the last piece without it %.0f ms after its return\n", seed, mode ? came : "was there beside ours", x, anew ? "switched on anew" : "running on", 100.0 * own / (end - on), ms(last));
    } else if (!strcmp(what, "echo")) {                 /* a pilot alone (x: us late), direct way blocked after 0.6 s for 1.5 s, an echo as strong left */
        const int two = argc > 4 ? atoi(argv[4]) : 0, off = S * 6 / 10, on = off + S * 3 / 2; int last = 0, lost = 0;
        w.b = w.a; w.b.at += x * 15.36; if (two) { w.c = (cam_t){ pal & 2 ? 983.25 : 976.4, 40321.5, 2, -0.66f, 4242, pal >> 1 & 1 }; w.pc = place(1090 + (uint64_t)seed); }
        for (int p = 0; p < on; p++) {
            w.lc = two && p > S * 3 / 10 ? 1 : 0;
            air_next(&w, p >= off ? 0 : 1, argc > 5 ? (float)atof(argv[5]) : 1, 0.05f, two ? 16 : 22); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, &log);
            if (p >= off && share(yi, yq, w.theirs) < 10) { lost++; last = p - off + 1; }
        }
        printf("seed %d: %s, echo %.1f us late, the direct way gone: without its picture for %.1f ms, the last time %.1f ms after\n", seed, two ? "another pilot on" : "alone", x, ms(lost), ms(last));
    } else if (!strcmp(what, "weak")) {                 /* x: dB of ours over the noise in one antenna; how soon and how long is its camera known */
        const float sg = (float)(sqrt(0.5) * pow(10, -x / 20)); int first = -1, seen = 0; const int T = S / 2; for (int a = 0; a < 4; a++) { w.pa.r[a] = 1; w.pa.i[a] = 0; }
        for (int p = 0; p < T; p++) { air_next(&w, 1, 0, sg, 30 / (1 + sg)); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, &log);
            if (first < 0 && m.cam[0].seen >= 16) first = p;
            if (p >= T / 2) seen += m.cam[0].seen >= 16;
        }
        printf("seed %d: %.1f dB an antenna: its camera known after %.1f ms, later in %.0f %% of the time\n", seed, x, first < 0 ? -1 : ms(first), 200.0 * seen / T);
    }
    return 0;
}
