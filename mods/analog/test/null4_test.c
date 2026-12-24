// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (c) 2026 Tangzlol_FPV (Tangzlol-FPV Mod analog, a fork of tinkerglass)
/* null4.c on made-up signals: two cameras' pictures on FM carriers, four antennas that hear each in their own way, noise, 8 bits with the dump
 * engine's bias. What counts is the combined samples: how much of them is our transmitter's, piece by piece. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../view/mrc4.h"
#include "../view/null4.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define RATE 15360000
#define N    2016               /* a piece */
#define DC   3
#define SYNC 0.513f             /* radians a sample, as a real transmitter's (Air65, 2026-12-15) */
static int fails;
static int g_n = N;             /* samples in a piece, at most N */
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL %s:%d: %s: ", __FILE__, __LINE__, #c); printf(__VA_ARGS__); printf("\n"); fails++; } } while (0)

static uint64_t g_rnd = 88172645463325252ull;
static double rnd(void) { g_rnd ^= g_rnd << 13; g_rnd ^= g_rnd >> 7; g_rnd ^= g_rnd << 17; return (double)(g_rnd >> 11) / 9007199254740992.0; }
static float g_gauss[1 << 16], g_wave[2][1 << 12];              /* noise; a turn's cosine and sine */

/* A camera: its line's length and where its line 0 began, its picture (columns of grey that change from line to line), its carrier's place; NTSC or PAL */
typedef struct { double line, at, phase; float blank; uint32_t seed; int pal; } cam_t;
/* The level at line `field` of a field, which is `frac` through a line */
static float cam_level(const cam_t *c, float field, float frac)
{
    const int l = (int)field;
    if (c->pal && (field < 5 || field >= 310)) {                        /* PAL's field sync, as it is: five short pulses, five long ones, five short ones, half a line apart */
        const float half = frac < 0.5f ? frac : frac - 0.5f;
        return c->blank - (half < (field < 2.5f ? 0.427f : 0.0367f) ? SYNC : 0);
    }
    if (l < 6) return c->blank - (frac < 0.44f ? SYNC : 0);            /* the field sync's long pulses */
    if (frac < 0.0707f) return c->blank - SYNC;
    if (frac < 0.1475f || frac > 0.975f || l < 17) return c->blank;    /* the porches, and lines without a picture */
    const uint32_t col = (uint32_t)(frac * 24), h = (c->seed + col * 2654435761u + (uint32_t)(l / 7) * 40503u) * 2246822519u;
    return c->blank + SYNC * 2.4f * (float)((h >> 20 & 255) / 255.0);
}
static void cam_wave(cam_t *c, double t0, float dev, float *re, float *im)
{
    const double all = c->pal ? 312.5 : 262.5;
    double lines = (t0 - c->at) / c->line, field = fmod(lines, all);
    lines -= floor(lines);
    for (int k = 0; k < g_n; k++) {
        c->phase += dev * (t0 + k < c->at ? c->blank : cam_level(c, (float)field, (float)lines));
        const unsigned i = (unsigned)(int)(c->phase * (4096 / (2 * M_PI)) + 67108864.5) & 4095;     /* no call of floor() or lrint(): there are millions */
        re[k] = g_wave[0][i]; im[k] = g_wave[1][i];
        if ((lines += 1 / c->line) >= 1) lines -= 1;
        if ((field += 1 / c->line) >= all) field -= all;
    }
    c->phase = fmod(c->phase, 2 * M_PI);
}

typedef struct { float r[4], i[4]; } place_t;
static place_t place(uint64_t seed)
{
    place_t p; const uint64_t keep = g_rnd; g_rnd = seed * 0x9E3779B97F4A7C15ull + 1;
    for (int k = 0; k < 8; k++) rnd();
    for (int a = 0; a < 4; a++) { const double g = pow(10, (rnd() * 6 - 3) / 20), ph = 2 * M_PI * rnd(); p.r[a] = (float)(g * cos(ph)); p.i[a] = (float)(g * sin(ph)); }
    g_rnd = keep;
    return p;
}

/* `noise`: the other one is no camera but noise on a carrier, as steady in size as a transmitter's wave: what a burst is at its worst. `dev`: its deviation, a part of ours; 0: as ours */
typedef struct { cam_t a, b, c; place_t pa, pb, pc; float lc; double t; float ours[2][N], theirs[2][N], third[2][N]; int8_t x[8 * N]; int noise; double turn; float dev; } air_t;
/* The next piece: ours at `la`, the other one at `lb`, a third one at w->lc (amplitudes, 0: off), noise `sg` a part, all by `gain` */
static void air_next(air_t *w, float la, float lb, float sg, float gain)
{
    const int n = g_n;
    if (la > 0) cam_wave(&w->a, w->t, 1, w->ours[0], w->ours[1]);
    if (w->lc > 0) cam_wave(&w->c, w->t, 1, w->third[0], w->third[1]);
    if (!w->noise && lb > 0) cam_wave(&w->b, w->t, w->dev > 0 ? w->dev : 1, w->theirs[0], w->theirs[1]);
    else if (w->noise) for (int k = 0; k < n; k++) { w->turn += (rnd() - 0.5) * 1.4; w->theirs[0][k] = (float)cos(w->turn); w->theirs[1][k] = (float)sin(w->turn); }
    unsigned from[8]; for (int j = 0; j < 8; j++) from[j] = (unsigned)(rnd() * 65536);
    for (int k = 0; k < n; k++) for (int a = 0; a < 4; a++) {
        const float n0 = g_gauss[(from[2 * a] + (unsigned)k) & 65535], n1 = g_gauss[(from[2 * a + 1] + (unsigned)k) & 65535], ar = w->ours[0][k], ai = w->ours[1][k], br = w->theirs[0][k], bi = w->theirs[1][k];
        float re = la * (w->pa.r[a] * ar - w->pa.i[a] * ai) + lb * (w->pb.r[a] * br - w->pb.i[a] * bi) + sg * n0;
        float im = la * (w->pa.r[a] * ai + w->pa.i[a] * ar) + lb * (w->pb.r[a] * bi + w->pb.i[a] * br) + sg * n1;
        if (w->lc > 0) { const float cr = w->third[0][k], ci = w->third[1][k]; re += w->lc * (w->pc.r[a] * cr - w->pc.i[a] * ci); im += w->lc * (w->pc.r[a] * ci + w->pc.i[a] * cr); }
        const float qr = gain * re + 128.5f - DC / 4.0f, qi = gain * im + 128.5f - DC / 4.0f;
        w->x[8 * k + 2 * a] = (int8_t)((qr > 255 ? 255 : qr < 0 ? 0 : (int)qr) - 128); w->x[8 * k + 2 * a + 1] = (int8_t)((qi > 255 ? 255 : qi < 0 ? 0 : (int)qi) - 128);
    }
    w->t += n;
}
/* dB of `s` in the combined samples against all the rest of them */
static double share(const int16_t *yi, const int16_t *yq, float s[2][N])
{
    double cr = 0, ci = 0, all = 0; const int n = g_n;
    for (int k = 0; k < n; k++) { cr += yi[k] * s[0][k] + yq[k] * s[1][k]; ci += yq[k] * s[0][k] - yi[k] * s[1][k]; all += (double)yi[k] * yi[k] + (double)yq[k] * yq[k]; }
    const double own = (cr * cr + ci * ci) / n, rest = all - own;
    return 10 * log10((own + 1e-9) / ((rest > all * 1e-5 ? rest : all * 1e-5) + 1e-9));
}
/* The same for all that is a sum of the two waves: a picture and its echo */
static double share_both(const int16_t *yi, const int16_t *yq, float a[2][N], float b[2][N])
{
    double ar = 0, ai = 0, br = 0, bi = 0, cr = 0, ci = 0, all = 0; const int n = g_n;
    for (int k = 0; k < n; k++) {
        ar += yi[k] * a[0][k] + yq[k] * a[1][k]; ai += yq[k] * a[0][k] - yi[k] * a[1][k]; br += yi[k] * b[0][k] + yq[k] * b[1][k]; bi += yq[k] * b[0][k] - yi[k] * b[1][k];
        cr += a[0][k] * b[0][k] + a[1][k] * b[1][k]; ci += a[0][k] * b[1][k] - a[1][k] * b[0][k]; all += (double)yi[k] * yi[k] + (double)yq[k] * yq[k];
    }
    cr /= n; ci /= n;                                                   /* b's part that is not a's */
    const double d = 1 - cr * cr - ci * ci, xr = br - (cr * ar + ci * ai), xi = bi - (cr * ai - ci * ar), own = (ar * ar + ai * ai + (d > 1e-6 ? (xr * xr + xi * xi) / d : 0)) / n, rest = all - own;
    return 10 * log10((own + 1e-9) / ((rest > all * 1e-5 ? rest : all * 1e-5) + 1e-9));
}
static void air_init(air_t *w, uint64_t seed, double line_b, double at_b)
{
    memset(w, 0, sizeof *w);
    w->a = (cam_t){ 976.19, -1000, 0, -0.70f, 11, 0 }; w->b = (cam_t){ line_b, at_b, 1, -0.62f, 977, 0 };
    w->pa = place(2 * seed); w->pb = place(2 * seed + 1);
}
static int bytes_ok(const int8_t W[8]) { int s = 0; for (int j = 0; j < 8; j++) s += abs(W[j]); return s > 0 && s <= 254; }

/* null4_test [part [n]]: that part alone; n is added to the seeds of parts 21 to 27 */
int main(int argc, char **argv)
{
    const int only = argc > 1 ? atoi(argv[1]) : 0; const uint64_t more = argc > 2 ? strtoull(argv[2], NULL, 10) : 0;
#define PART(k) if ((!only || only == (k)) && (g_rnd = 88172645463325252ull + (k)))      /* the same whether it runs alone or behind the others */
    for (int k = 0; k < 65536; k++) { double u = rnd(), v = rnd(); if (u < 1e-12) u = 1e-12; g_gauss[k] = (float)(sqrt(-2 * log(u)) * cos(2 * M_PI * v)); }
    for (int k = 0; k < 4096; k++) { g_wave[0][k] = (float)cos(2 * M_PI * k / 4096); g_wave[1][k] = (float)sin(2 * M_PI * k / 4096); }
    static air_t w; static null4_t m; static int16_t yi[N], yq[N], zi[N], zq[N]; null4_log_t log;
    enum { FIELD = 128,         /* pieces of about a field */
        SHOW = RATE / 4 / N,            /* and of the time that ours has to be gone before the other one's picture goes out; */
        BACK = 60,                      /* pieces after which ours is ours again when it is back beside the other one (8 are usual), */
        KEEPS = RATE / 10 / N + 40 };   /* and when a camera was seen in its name less than 100 ms before */
#define SAY(...) do { if (only) { printf(__VA_ARGS__); printf("\n"); } } while (0)

    /* Nobody else there: as good as mrc4.c, clear or weak */
    PART(1) for (int weak = 0; weak < 3; weak++) {
        const float sg = weak == 0 ? 0.07f : weak == 1 ? 0.5f : 0.9f;          /* 20, 3 and -2 dB an antenna */
        double a = 0, b = 0; mrc4_t mrc; mrc4_reset(&mrc); mrc.dc = DC; null4_reset(&m); air_init(&w, 5, 977, 0);
        for (int p = 0; p < 300; p++) {
            air_next(&w, 1, 0, sg, weak ? 28 : 45); null4_iq(&m, w.x, N, (uint32_t)(p * N), DC, yi, yq, NULL); mrc4_iq(&mrc, w.x, N, zi, zq);
            CHECK(bytes_ok(m.W), "weights");
            if (p >= 40) { a += share(yi, yq, w.ours); b += share(zi, zq, w.ours); }
        }
        CHECK(a / 260 > b / 260 - 0.3, "alone, noise %.2f: %.1f dB, mrc4 %.1f", sg, a / 260, b / 260);
    }

    /* Another one comes on, as strong as ours or ten dB stronger: ours stays. Once in PAL */
    PART(2) for (int s = 0; s < 4; s++) for (int strong = 0; strong < 2; strong++) {
        const float lb = strong ? 3.16f : 1; int bad = 0, was_bad = 0, theirs = 0; mrc4_t mrc; mrc4_reset(&mrc); mrc.dc = DC; null4_reset(&m);
        memset(&log, 0, sizeof log); air_init(&w, 100 + (uint64_t)s, 976.9, 71234.5); if (s == 3) { w.a.pal = w.b.pal = 1; w.a.line = 983.04; w.b.line = 983.1; }
        for (int p = 0; p < 8 * FIELD; p++) {
            air_next(&w, 1, p >= 4 * FIELD ? lb : 0, 0.05f, 45 / (1 + (p >= 4 * FIELD ? lb : 0))); null4_iq(&m, w.x, N, (uint32_t)(p * N), DC, yi, yq, &log);
            mrc4_iq(&mrc, w.x, N, zi, zq);
            if (p >= 4 * FIELD + 2) { bad += share(yi, yq, w.ours) < 12; was_bad += share(zi, zq, w.ours) < 8; theirs += share(yi, yq, w.theirs) > 0; }
        }
        CHECK(bad <= 4 && !theirs, "seed %d, %s: %d pieces of %d under 12 dB, %d the other one's", s, strong ? "10 dB stronger" : "as strong", bad, 4 * FIELD - 2, theirs);
        CHECK(!strong || was_bad > 3 * FIELD, "mrc4 alone lost ours in %d", was_bad);
        CHECK(log.with > 3 * FIELD && log.silent < 8, "the log: %u with another one, %u silent", log.with, log.silent);
        CHECK(fabs(log.level / log.with - (strong ? 10 : 0)) < 3.5, "the log's level: %.1f dB", log.level / log.with);
    }

    /* Taken for each other: the lines turn it, with the syncs apart, and with them together by the other one's field sync */
    PART(3) for (int together = 0; together < 2; together++) {
        null4_reset(&m); memset(&log, 0, sizeof log); air_init(&w, 3, together ? 976.19 : 976.9, together ? -1000 + 100 * 976.19 : 71234.5);
        int back = -1, lost = 0;
        for (int p = 0; p < 11 * FIELD; p++) {
            air_next(&w, 1, p >= 4 * FIELD ? 1 : 0, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)(p * N), DC, yi, yq, &log);
            const double o = share(yi, yq, w.ours);
            if (p == 7 * FIELD) { n4_t x[4]; memcpy(x, m.p[0], sizeof x); memcpy(m.p[0], m.p[1], sizeof x); memcpy(m.p[1], x, sizeof x); m.votes = -1; }
            else if (p > 7 * FIELD && back < 0 && o > 10) back = p - 7 * FIELD;
            else if (o < 10 && p > 4 * FIELD + 2 && (p < 7 * FIELD || back >= 0)) lost++;
        }
        CHECK(back > 0 && back <= (together ? FIELD + 4 : 12), "%s: ours is back after %d pieces", together ? "syncs together" : "syncs apart", back);
        CHECK(lost <= 4 && log.turned >= 1, "%s: %d pieces lost, turned %u times", together ? "syncs together" : "syncs apart", lost, log.turned);
    }

    /* Ours silent for two milliseconds, then for longer: the other one's picture after SHOW, a quarter of a second, and not before; and ours again at once when it is back,
     * wherever both have gone meanwhile, and with a camera that was switched on anew. Once for 2.5 s */
    enum { PLACE, FAR, ANEW, CASES };
    PART(4) for (int how = 0; how < CASES; how++) {
        static const char *const name[] = { "in place", "both have moved", "switched on anew" };
        null4_reset(&m); memset(&log, 0, sizeof log); air_init(&w, 8, 976.25, 71234.5);
        const int gap = 10 * FIELD, back = gap + 15, off = 13 * FIELD, on = off + (how == PLACE ? RATE / N * 5 / 2 : SHOW * 2), end = on + 6 * FIELD; int bad = 0, early = 0, shown = 0, after = 0;
        const place_t to = place(77), from = w.pb;
        for (int p = 0; p < end; p++) {
            const int silent = (p >= gap && p < back) || (p >= off && p < on);
            if (how == FAR && p == off + 40) w.pa = place(99);
            if (how == FAR && p > off + 40 && p <= on) for (int a = 0; a < 4; a++) {    /* the other one goes round, slowly */
                const float g = (float)(p - off - 40) / (float)(on - off - 40);
                w.pb.r[a] = from.r[a] + g * (to.r[a] - from.r[a]); w.pb.i[a] = from.i[a] + g * (to.i[a] - from.i[a]);
            }
            if (how == ANEW && p == on - 20) w.a.at += 100300;
            air_next(&w, silent ? 0 : 1, p >= 8 * FIELD ? 1.4f : 0, 0.05f, 20); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, &log);
            const double o = share(yi, yq, w.ours);
            if (p >= back + 2 && p < off) bad += o < 10;
            if (p >= off && p < off + SHOW - 1) early += share(yi, yq, w.theirs) > 0;
            if (p >= off + SHOW + 4 && p < on) shown += share(yi, yq, w.theirs) > 10;
            if (p >= on) after += o < 10;
        }
        CHECK(bad <= 4, "%s: after 2 ms of silence %d pieces are not ours", name[how], bad);
        CHECK(!early && shown > (on - off - SHOW - 4) * 99 / 100, "%s: the other one is shown in %d pieces too early, and later in %d of %d", name[how], early, shown, on - off - SHOW - 4);
        CHECK(after <= BACK && share(yi, yq, w.ours) > 10, "%s: back after more than SHOW: %d pieces are not ours", name[how], after);
        CHECK(log.shown > 0 && !m.shown, "%s: the log's shown %u, now %d", name[how], log.shown, m.shown);
    }

    /* The other one drops out while ours is away, for 50 or 500 ms, and has ours' name when it is back from the longer one: it is shown as soon as it is back. And ours is ours when it
     * is back, with its camera going on or switched on anew: at once; or after KEEPS, 100 ms, when the camera in its name was seen just before. The positions come round at
     * 2^32 while both are on, and while ours is away; the first one is PAL */
    PART(5) for (int s = 0; s < 5; s++) {
        const int anew = s & 1 || s == 4, out = (s < 2 ? RATE / 20 : RATE / 2) / N, off = 10 * FIELD, drop = off + SHOW * 3 / 2, again = drop + out, on = again + SHOW / 2, end = on + (s < 4 ? 3 : 12) * FIELD;
        const uint32_t from = 0u - (uint32_t)(s & 1 ? 9 * FIELD : drop - 40) * N; int shown = 0, late = 0, last = 0;
        null4_reset(&m); air_init(&w, 12 + (uint64_t)s, s < 4 ? 976.9 : 976.25, 71234.5); if (!s) { w.a.pal = w.b.pal = 1; w.a.line = 983.04; w.b.line = 983.1; }
        for (int p = 0; p < end; p++) {
            if (anew && p == on - 20) w.a.at += 100300;
            air_next(&w, p >= off && p < on ? 0 : 1, p >= 5 * FIELD && !(p >= drop && p < again) ? 1 : 0, 0.05f, 22); null4_iq(&m, w.x, N, from + (uint32_t)p * N, DC, yi, yq, NULL);
            if (p >= again + 60 && p < on) shown += share(yi, yq, w.theirs) > 10;
            if (p >= on && share(yi, yq, w.ours) < 10) { late++; last = p - on + 1; }
        }
        SAY("dropped out, seed %d: shown %d of %d, late %d last %d", s, shown, on - again - 60, late, last);
        CHECK(shown > (on - again - 60) * 95 / 100, "out for %d pieces: the other one is shown in %d pieces of %d", out, shown, on - again - 60);
        CHECK(last <= (s < 4 ? BACK : KEEPS), "seed %d: the other one was out for %d pieces, ours back %s: ours is lost in %d pieces, the last one is the %d-th", s, out, anew ? "anew" : "going on", late, last);
    }
    /* Ours' camera starts anew within 40 or 60 ms beside the other one: for so long the old one's name is kept, and then the new one's lines are known, NTSC's for NTSC's */
    PART(16) for (int s = 0; s < 12; s++) {
        const int off = 10 * FIELD, on = off + RATE / 1000 * (s < 6 ? 40 : 60) / N, end = on + 30 * FIELD; int late = 0, unknown = 0;
        null4_reset(&m); air_init(&w, 212 + (uint64_t)s, 976.9, 71234.5);
        for (int p = 0; p < end; p++) {
            if (p == on - 20) w.a.at += 100300 + 37 * s;
            air_next(&w, p >= off && p < on ? 0 : 1, p >= 5 * FIELD ? 1 : 0, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, NULL);
            if (p >= on) { late += share(yi, yq, w.ours) < 10; unknown += m.cam[0].seen < 16; }
        }
        SAY("anew after %d ms, seed %d: lost in %d pieces, its lines not known in %d", s < 6 ? 40 : 60, s, late, unknown);
        CHECK(late <= BACK && unknown <= KEEPS, "anew after %d ms, seed %d: ours is lost in %d pieces, its lines are not known in %d", s < 6 ? 40 : 60, s, late, unknown);
    }

    /* Two pilots; ours leaves, and the other one some time later. A few ms after it ours is switched on again, with its line syncs by chance where the other one's were, but not its field
     * syncs: alone it has its picture again by the first field sync, a field later at the most, or two. So it has when the other one's deviation was another one */
    PART(6) for (int s = 0; s < 12; s++) {
        const int off = 9 * FIELD, left = off + (s % 6 < 3 ? SHOW + FIELD : 2 * FIELD), on = left + (s % 3 == 0 ? 0 : s % 3 == 1 ? 24 : 200), end = on + 6 * FIELD; int late = 0, last = 0;
        null4_reset(&m); air_init(&w, 30 + (uint64_t)s, 976.25, 71234.5); w.dev = s < 6 ? 1 : 0.6f;
        for (int p = 0; p < end; p++) {
            if (p == left) { w.a.line = w.b.line; w.a.at = w.b.at + (40 + 37 * (s % 6)) * w.b.line + 2 * (s % 6) - 5; if (s & 1) w.pa = w.pb; }
            air_next(&w, p >= off && p < on ? 0 : 1, p >= 5 * FIELD && p < left ? 1 : 0, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, NULL);
            if (p >= on && share(yi, yq, w.ours) < 10) { late++; last = p - on + 1; }
        }
        SAY("by chance %d: late %d last %d", s, late, last);
        CHECK(last <= 2 * FIELD, "its lines are where the other one's were, seed %d: lost in %d pieces, the last one is the %d-th", s, late, last);
    }

    /* A pilot alone whose picture also comes by an echo, 1 us later and half as strong, or as strong: when the direct way goes, for a field or for longer, the echo is the picture,
     * and the direct way is when it is back */
    PART(7) for (int s = 0; s < 4; s++) {
        const int off = 5 * FIELD, on = off + (s & 1 ? SHOW + FIELD : FIELD), end = on + 3 * FIELD; int before = 0, during = 0, last = 0, after = 0, run = 0, most = 0;
        null4_reset(&m); air_init(&w, 50 + (uint64_t)s, 0, 0); w.b = w.a; w.b.at += 15.36;
        for (int p = 0; p < end; p++) {
            air_next(&w, p >= off && p < on ? 0 : 1, s < 2 ? 0.5f : 1, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, NULL);
            const int away = p >= off && p < on, lost = (away ? share(yi, yq, w.theirs) : share_both(yi, yq, w.ours, w.theirs)) < 10;
            run = lost ? run + 1 : 0; if (run > most && p > 20) most = run;
            if (away) { during += lost; if (lost) last = p - off + 1; } else if (p >= on) after += lost; else before += p > 20 && lost;
        }
        SAY("echo %d: before %d during %d last %d after %d, %d at once", s, before, during, last, after, most);
        CHECK(!before && last <= 16 && after <= 4, "an echo, seed %d: lost in %d pieces with both, in %d (the last one is the %d-th) without the direct way, in %d after it", s, before, during, last, after);
    }

    /* Pieces of other sizes: two on, one of them away and back */
    PART(8) for (int s = 0; s < 2; s++) {
        g_n = s ? 1918 : 700; const int field = RATE / 60 / g_n, off = 9 * field, show = off + (RATE / 4 + RATE / 50) / g_n + 4, on = off + RATE / g_n * 3 / 8, end = on + 4 * field; int bad = 0, shown = 0, last = 0;
        null4_reset(&m); air_init(&w, 70 + (uint64_t)s, 976.9, 71234.5);
        for (int p = 0; p < end; p++) {
            air_next(&w, p >= off && p < on ? 0 : 1, p >= 5 * field ? 1.4f : 0, 0.05f, 20); null4_iq(&m, w.x, g_n, (uint32_t)(p * g_n), DC, yi, yq, NULL);
            const int lost = share(yi, yq, w.ours) < 10;
            if (p > 20 && p < off) bad += lost;
            if (p >= show && p < on) shown += share(yi, yq, w.theirs) > 10;           /* noise may be taken for ours for 20 ms, in short pieces */
            if (p >= on && lost) last = p - on + 1;
        }
        SAY("pieces of %d: bad %d shown %d of %d last %d", g_n, bad, shown, on - show, last);
        CHECK(bad <= 10 && shown > (on - show) * 95 / 100 && last <= BACK * N / g_n, "pieces of %d samples: ours is lost in %d, the other one shown in %d of %d, ours back after %d", g_n, bad, shown, on - show, last);
        g_n = N;
    }

    /* Two are on, and a third one comes for a second: ours may be lost as long, but it is ours when that one is gone. Once ours is away as it comes, and back beside the two */
    PART(9) for (int s = 0; s < 2; s++) {
        const int three = 11 * FIELD, off = three - 2 * FIELD, on = three + FIELD * 5 / 2, gone = three + RATE / N, end = gone + 8 * FIELD, away = s & 1; int bad = 0, late = 0, last = 0;
        null4_reset(&m); air_init(&w, 90 + (uint64_t)s, 976.25, 71234.5); w.c = (cam_t){ 976.4, 40321.5, 2, -0.66f, 4242, 0 }; w.pc = place(1090 + (uint64_t)s);
        for (int p = 0; p < end; p++) {
            w.lc = p >= three && p < gone ? 1 : 0;
            air_next(&w, away && p >= off && p < on ? 0 : 1, p >= 5 * FIELD ? 1 : 0, 0.05f, 16); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, NULL);
            const int lost = share(yi, yq, w.ours) < 10;
            if (p >= (away ? on : three) && p < gone) bad += lost;
            if (p >= gone && lost) { late++; last = p - gone + 1; }
        }
        SAY("a third one %d: bad %d of %d, late %d last %d", s, bad, gone - (away ? on : three), late, last);
        CHECK((away || bad < (gone - three) / 4) && last <= FIELD, "a third one, seed %d: ours is lost in %d pieces of %d, in %d after it, the last one is the %d-th", s, bad, gone - (away ? on : three), late, last);
    }

    /* Nobody else there but bursts that sound like a transmitter, 1 ms long, each from somewhere else. Ours is gone, for longer than its lines are known, and comes
     * back from another place with its camera switched on anew: it is not taken for one of them */
    PART(10) for (int s = 0; s < 2; s++) {
        null4_reset(&m); memset(&log, 0, sizeof log); air_init(&w, 60 + (uint64_t)s, 976.25, 71234.5);
        const int off = 8 * FIELD, on = 24 * FIELD, end = 32 * FIELD; int bad = 0;
        for (int p = 0; p < end; p++) {
            if (p % 40 == 0) w.pb = place(5000 + (uint64_t)(p + 7 * s));
            if (p == off) m.cam[0].v[2] = 1e-5;
            if (p == on - 20) { w.a.at += 100300; w.pa = place(300 + (uint64_t)s); }
            const int burst = p > 6 * FIELD && p % 40 < 8;
            air_next(&w, p >= off && p < on ? 0 : 1, burst ? 1 : 0, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, &log);
            if (p >= on + 2 * FIELD) bad += !burst && share(yi, yq, w.ours) < 10;
        }
        CHECK(bad <= 60, "bursts, seed %d: ours is lost in %d pieces of %d after its return", s, bad, end - on - 2 * FIELD);
    }

    /* The same after more than ten seconds, by when its lines are forgotten, and with bursts from one or two places, 1 ms each, every 6 or 13 ms. Once a long one comes
     * first; once the seconds are missing in the stream, and a burst is where ours was heard last */
    PART(11) for (int s = 0; s < 12; s++) if (s % 3 != 2) {           /* 2 is as 0 */
        null4_reset(&m); memset(&log, 0, sizeof log); air_init(&w, 80 + (uint64_t)s, 976.25, 71234.5);
        const int gap = s % 3 == 1, each = s & 1 ? 100 : 50, off = 8 * FIELD, on = off + 200, end = on + 5 * FIELD; int bad = 0; uint32_t extra = 0;
        for (int p = 0; p < end; p++) {
            if (p == off + (gap ? 0 : 20)) { if (gap) null4_gap(&m, 11u * RATE); extra = 11u * RATE; w.t += 11.0 * RATE; }
            if (p == on - 20) { w.a.at += 100300; w.pa = place(400 + (uint64_t)s); }
            const int burst = p >= off && (gap ? (p - off) % each < 8 : p >= off + 40 && (p < off + 120 || p % each < 8));
            if (p % each == 0) w.pb = place(700 + (uint64_t)(s < 6 ? p / each % 2 : 0) + 2 * (uint64_t)s);
            air_next(&w, p >= off && p < on ? 0 : 1, burst ? 1 : 0, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)p * N + extra, DC, yi, yq, &log);
            if (p >= on + 2 * FIELD) bad += !burst && share(yi, yq, w.ours) < 10;
        }
        CHECK(bad <= 60, "back after 11 s, seed %d: ours is lost in %d pieces of %d", s, bad, end - on - 2 * FIELD);
    }

    /* Two pilots; the other one leaves, and half a second later ours is gone for a quarter of one and comes back switched on anew, just when a burst of 10 ms is there, and
     * others every quarter of a second after it: ours is ours again, and stays when somebody else comes on */
    PART(12) for (int s = 0; s < 2; s++) {
        null4_reset(&m); memset(&log, 0, sizeof log); air_init(&w, 120 + (uint64_t)s, 976.25, 71234.5);
        const place_t pilot = w.pb, noise_ = place(900 + (uint64_t)s);
        const int left = 12 * FIELD, off = left + 30 * FIELD, on = off + 15 * FIELD, late = on + 32 * FIELD, end = late + 16 * FIELD; int bad = 0, worse = 0;
        for (int p = 0; p < end; p++) {
            if (p == on - 20) { w.a.at += 100300; w.pa = place(950 + (uint64_t)s); }
            const int other = (p >= 6 * FIELD && p < left) || p >= late, burst = p >= on - 40 && p < late && (p - on + 40) % (15 * FIELD) < 78;
            w.pb = other ? pilot : noise_;
            air_next(&w, p >= off && p < on ? 0 : 1, other || burst ? 1 : 0, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, &log);
            const int lost = !burst && share(yi, yq, w.ours) < 10;
            if (p >= on + 2 * FIELD && p < late) bad += lost;
            if (p >= late + 4) worse += lost;
        }
        CHECK(bad <= 60 && worse <= 200, "the other pilot left, seed %d: ours is lost in %d pieces of %d, and in %d of %d when there is another one again", s, bad, late - on - 2 * FIELD, worse, end - late - 4);
    }

    /* A camera is known by its lines within some milliseconds, down to a weak picture, and noise never, however long it lasts */
    PART(13) for (int s = 0; s < 6; s++) {
        const float sg = s % 3 == 2 ? 0.7f : s % 3 ? 0.5f : 0.05f; int first = -1, seen = 0, most = 0;
        null4_reset(&m); air_init(&w, 140 + (uint64_t)s, 976.25, 71234.5);
        if (s >= 3) w.a.line = 983.04;                                          /* PAL's */
        for (int p = 0; p < 4 * FIELD; p++) {
            air_next(&w, 1, 0, sg, 30); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, NULL);
            if (first < 0 && m.cam[0].seen >= 16) first = p;
            if (p >= FIELD) seen += m.cam[0].seen >= 16;
        }
        CHECK(first >= 0 && first < (s % 3 == 2 ? 200 : 60) && seen > 3 * FIELD * 9 / 10, "a camera, noise %.2f, seed %d: known after %d pieces, then in %d of %d", sg, s, first, seen, 3 * FIELD);
        null4_reset(&m); w.noise = 1;
        for (int p = 0; s < 3 && p < 12 * FIELD; p++) { air_next(&w, 0, 1, 0.05f, 30); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, NULL); if (m.tips[0] > most) most = m.tips[0]; if (m.tips[1] > most) most = m.tips[1]; if (m.cam[0].seen > most) most = m.cam[0].seen; if (m.cam[1].seen > most) most = m.cam[1].seen; }
        CHECK(most < 12, "noise taken for a camera, seed %d: %d lines", s, most);
    }

    /* A pilot alone, with bursts of 10 ms every half second or of 150 ms every 0.6 s. Switched on anew just now, with a burst in the other one's name as the old camera's
     * lines are lost; and with the other one's name already, whatever gave it: the picture may be gone for SHOW then, but not for longer, and no burst takes it away */
    PART(14) for (int s = 0; s < 4; s++) {
        const int named = s & 1, each = s & 2 ? 36 * FIELD : 30 * FIELD, burst_ = s & 2 ? 1143 : 78, off = 10 * FIELD, on = off + 12 * FIELD, from = on + 8 * FIELD, end = from + (s & 2 ? 48 : 34) * FIELD;
        int bad = 0, last = 0;
        null4_reset(&m); memset(&log, 0, sizeof log); air_init(&w, 240 + (uint64_t)s, 976.25, 71234.5); w.noise = 1;
        for (int p = 0; p < end; p++) {
            const int burst = p >= from && (p - from) % each < burst_;
            if (p == on - 1) { w.a.at += 100300; w.pa = place(260 + (uint64_t)s); }
            if (p >= from && (p - from) % each == 0) w.pb = place(300 + (uint64_t)(p / each) + 40 * (uint64_t)s);
            if (named && p == from - 2) {
                memcpy(m.p[1], m.p[0], sizeof m.p[1]); memset(m.p[0], 0, sizeof m.p[0]); m.p[0][0].r = 20; m.known = 2;
                m.cam[1] = m.cam[0]; m.cam[0].seen = 0; m.cam[0].sight = 2 * RATE; m.cam[0].line0 += 500; m.held = m.cam[1].beside = 1; m.silent[0] = 2 * RATE; m.silent[1] = 0;
                m.without = 0;
            }
            if (p == off) m.cam[0].v[2] = 1e-5;         /* so that its lines are lost when it is back */
            air_next(&w, p >= off && p < on ? 0 : 1, burst ? 1 : 0, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, &log);
            const int lost = p >= from && share(yi, yq, w.ours) < 10;
            bad += lost; if (p >= from + SHOW + 100) last += lost;
        }
        CHECK(bad <= (named ? SHOW + 100 : 60) && last <= 20, "alone, bursts, seed %d: ours is lost in %d pieces, %d of them later", s, bad, last);
    }

    /* At the start with both on the air, the stronger one is ours a field later at the latest, whichever it is, and stays it when the other one is ten dB stronger from then on */
    PART(15) for (int s = 0; s < 6; s++) {
        int first = -1, bad = 0; null4_reset(&m); air_init(&w, 40 + (uint64_t)s, 976.9, -171234.5);
        double pa = 0, pb = 0; for (int a = 0; a < 4; a++) { pa += w.pa.r[a] * w.pa.r[a] + w.pa.i[a] * w.pa.i[a]; pb += w.pb.r[a] * w.pb.r[a] + w.pb.i[a] * w.pb.i[a]; }
        const float lb = (float)sqrt(pa / pb); const int b = s & 1;             /* b: w.b is the stronger one */
        for (int p = 0; p < 10 * FIELD; p++) {
            const float weak = p < 5 * FIELD ? 0.6f : 3.16f, g = p < 5 * FIELD ? 28 : 12;
            air_next(&w, b ? weak : 1, b ? lb : lb * weak, 0.05f, g); null4_iq(&m, w.x, N, (uint32_t)(p * N), DC, yi, yq, NULL);
            const int own = share(yi, yq, b ? w.theirs : w.ours) > 10;
            if (!own) first = -1; else if (first < 0) first = p;
            if (p >= FIELD) bad += !own;
        }
        SAY("the stronger one %d: for good from piece %d on, later than a field not in %d", s, first, bad);
        CHECK(first >= 0 && bad <= 4, "seed %d: the stronger one is not ours in %d pieces after the first field, for good from piece %d on", s, bad, first);
    }

    /* The other pilot, whose picture was shown, was off as well and is back before ours. Its fields seem to begin three lines too late at first, as when the first long pulses are lost in a fade:
     * then it is nobody that is known, and ours by that. Some fields later it is known, and ours is there at once when it is back */
    PART(17) for (int s = 0; s < 4; s++) {
        const int off = 20 * FIELD, both = off + SHOW + 6 * FIELD, back = both + 20 * FIELD, on = back + 14 * FIELD, end = on + 8 * FIELD; int late = 0, nobody = 0, known = -1, bad = 0;
        null4_reset(&m); air_init(&w, 400 + (uint64_t)s, 976.25, 71234.5);
        for (int p = 0; p < end; p++) {
            if (p == both) for (int c = 0; c < 2; c++) m.cam[c].v[2] = 1e-5;       /* so that their lines are lost */
            if (p == back) { late = 3; w.pb = place(450 + (uint64_t)s); }
            const null4_cam_t *const now = m.cam[0].seen > m.cam[1].seen ? &m.cam[0] : &m.cam[1];
            const int asked = late && p > back + 20 && now->asked == 1 && now->pulses;
            if (p == back || asked) {                   /* what is remembered of it: three lines sooner, until it was looked for once */
                const uint32_t by = (uint32_t)((asked ? 3 : -3) * 976);
                for (int k = 0; k < NULL4_LEFT; k++) if (m.left[k].beside) m.left[k].field0 += by;
                if (m.cam[1].beside && !m.cam[1].seen) m.cam[1].field0 += by;
                if (asked) { late = 0; nobody = !null4_other(&m); }
            }
            air_next(&w, p >= off && p < on ? 0 : 1, p >= 4 * FIELD && (p < both || p >= back) ? 1 : 0, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, NULL);
            if (p >= back && p < on && !late && known < 0 && null4_other(&m)) known = p - back;
            if (p >= on + BACK) bad += share(yi, yq, w.ours) < 10;
        }
        SAY("the other one back alone, seed %d: nobody at first %d, known after %d pieces; ours is lost in %d", s, nobody, known, bad);
        CHECK(nobody && known > 0 && known < 12 * FIELD && bad <= 4, "the other one back alone, seed %d: nobody at first %d, known after %d pieces, then ours is lost in %d of %d", s, nobody, known, bad, end - on - BACK);
    }

    /* The line syncs of the two fall together, for as long as this takes, and ours breaks up for half a millisecond every 5 ms, as with a burst of Wi-Fi on its way: that says nothing of who is who */
    PART(18) for (int s = 0; s < 4; s++) {
        const float lb = s & 1 ? 0.3f : 0.1f; const int from = 6 * FIELD, end = 30 * FIELD; int bad = 0, turned = 0;
        null4_reset(&m); memset(&log, 0, sizeof log); air_init(&w, 480 + (uint64_t)s, 976.19, -1000 + 100 * 976.19 + 5 * (s >> 1)); w.c = (cam_t){ 611.3, 0, 2, -0.6f, 31, 0 }; w.pc = w.pa;
        for (int p = 0; p < end; p++) {
            const int broken = p >= from && p % 40 < 4;
            w.lc = broken ? 1 : 0; if (p == from) turned = (int)log.turned;
            air_next(&w, broken ? 0 : 1, lb, 0.05f, 40); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, &log);
            if (p >= from && p % 40 > 4) bad += share(yi, yq, w.ours) < 10;
        }
        SAY("syncs together, ours breaks up, seed %d: ours is lost in %d pieces, names changed %d times", s, bad, (int)log.turned - turned);
        CHECK(bad <= 20, "syncs together, ours breaks up, seed %d: ours is lost in %d pieces of %d, names changed %d times", s, bad, end - from, (int)log.turned - turned);
    }

    /* The other one's lines and fields run past ours, as those of two cameras do now and then: for some tenths of a second they are where an echo's would be. They are two all the same */
    PART(19) for (int s = 0; s < 6; s++) {
        const float lb = s % 3 == 0 ? 1 : s % 3 == 1 ? 3 : 0.4f; const int from = 8 * FIELD, end = 26 * FIELD; int bad = 0, near = 0;
        null4_reset(&m); memset(&log, 0, sizeof log); air_init(&w, 520 + (uint64_t)s, 976.19 * (1 - 200e-6), -1000 + 700 + (s / 3) * 976.19); w.c = (cam_t){ 611.3, 0, 2, -0.6f, 31, 0 }; w.pc = w.pa;
        for (int p = 0; p < end; p++) {
            const int broken = p >= from && p % 40 < 4;
            w.lc = broken ? 1 : 0; air_next(&w, broken ? 0 : 1, p < 6 * FIELD ? 0 : lb, 0.05f, 30); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, &log);
            if (p >= from && p % 40 > 5) bad += share(yi, yq, w.ours) < 10;
            near += fabs(remainder(((w.t - w.a.at) / w.a.line - (w.t - w.b.at) / w.b.line) * w.a.line, w.a.line)) < 100;
        }
        SAY("the other one, %+.0f dB, runs past ours, seed %d: near for %d pieces, ours is lost in %d", 20 * log10(lb), s, near, bad);
        CHECK(near > 300 && bad <= 20, "the other one, %+.0f dB, runs past ours, seed %d: near for %d pieces, ours is lost in %d of %d", 20 * log10(lb), s, near, bad, end - from);
    }

    /* Ours is gone for a tenth of a second with nobody there, and comes back in the same moment as another one comes on. In the first ms no camera is known without a doubt, and a field
     * sync of ours' may be in it: who was here before is not given up for whoever is found first */
    PART(20) for (int s = 0; s < 10; s++) {
        const int off = 8 * FIELD; int on = off + 6 * FIELD, bad = 0;
        while (fmod((on * (double)N + 1000) / 976.19, 262.5) < 262.5 - 2.1 * (s + 1)) on++;             /* s + 1 pieces before its field sync, or less */
        null4_reset(&m); memset(&log, 0, sizeof log); air_init(&w, 560 + (uint64_t)s, 976.25, 71234.5);
        for (int p = 0; p < on + 12 * FIELD; p++) {
            air_next(&w, p >= off && p < on ? 0 : 1, p >= on ? 1 : 0, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, &log);
            if (p >= on + FIELD / 2) bad += share(yi, yq, w.ours) < 10;
        }
        SAY("back together with another one, seed %d: ours is lost in %d pieces", s, bad);
        CHECK(bad <= 10, "back together with another one, seed %d: ours is lost in %d of %d pieces", s, bad, 12 * FIELD - FIELD / 2);
    }

    /* Ours is blocked with another pilot there, and an echo is all that is left of it, as strong as it was: that is ours all the same, whichever standards the two cameras have. Where an echo's
     * fields begin may seem some lines too late at first, as in a field sync it is hardly a wave of its own */
    PART(21) for (int s = 0; s < 8; s++) {
        static const struct { int pal, others; double us; uint64_t seed; } how[8] = { { 1, 0, 0.5, 700 }, { 1, 0, 1, 700 }, { 1, 0, 1, 701 }, { 0, 1, 1, 700 }, { 1, 1, 0.5, 700 }, { 0, 0, 4, 700 }, { 0, 0, 4, 996 }, { 0, 1, 4, 782 } };
        const int off = 24 * FIELD, end = off + 30 * FIELD; const uint64_t seed = how[s].seed + more; int bad = 0;
        null4_reset(&m); air_init(&w, seed, 976.25, 71234.5); g_rnd = seed * 0x9E3779B97F4A7C15ull + 1; if (how[s].pal) { w.a.pal = 1; w.a.line = 983.04; }
        w.b = w.a; w.b.at += how[s].us * 15.36; w.c = (cam_t){ how[s].others ? 983.12 : 976.4, 40321.5, 2, -0.66f, 4242, how[s].others }; w.pc = place(2 * seed + 3000);
        for (int p = 0; p < end; p++) {
            w.lc = p > 10 * FIELD; air_next(&w, p >= off ? 0 : 1, 1, 0.05f, 16); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, NULL);
            bad += p >= off && share(yi, yq, w.theirs) < 10;
        }
        SAY("ours %s, the other pilot %s, %.1f us, seed %d: ours is lost in %d pieces", how[s].pal ? "PAL" : "NTSC", how[s].others ? "PAL" : "NTSC", how[s].us, (int)seed, bad);
        CHECK(bad <= 60, "ours %s, the other pilot %s, an echo of %.1f us is left, seed %d: ours is lost in %d pieces of %d", how[s].pal ? "PAL" : "NTSC", how[s].others ? "PAL" : "NTSC", how[s].us, (int)seed, bad, end - off);
    }

    /* Who was here is remembered as what it was, also when it is only there for a moment. At so many ms a (ours), b or c comes on (+), goes (-), or was switched off and on, so that its lines
     * and fields are elsewhere (*); g: the stream has a gap of so many ms. The last time that ours comes on it is there within 50 ms, and stays */
    PART(22) for (int s = 0; s < 18; s++) {
        static const struct { const char *what, *when; uint64_t seed; } how[6] = {
            { "ours back for 25 ms before the other one comes for the first time", "0a+ 200a- 230a+ 255a- 300b+ 500a+ 750", 7000 },
            { "ours back beside the other one for 45 ms, after five seconds", "0a+ 200a- 230b+ 330g5000 400a+ 445a- 500a+ 750", 7000 },
            { "the other one was alone before it was beside ours", "0a+ 200a- 260b+ 400b- 450a+ 550b+ 700a- 980a* 1000a+ 1250", 7000 },
            { "a third one comes and goes in between", "0a+ 100b+ 250b- 300c+ 450a- 500b+ 700b- 780a* 800a+ 1050", 7019 },
            { "nobody for eight seconds, ours anew beside the other one", "0a+ 100b+ 300a- 300b- 400g8000 450b+ 500a* 520a+ 800", 7000 },
            { "nobody for five seconds, both back at once, ours anew", "0a+ 200b+ 420a- 420b- 430g5000 440b+ 440a* 440a+ 840a- 900a+ 1400", 13500 } };
        const uint64_t seed = how[s / 3].seed + (uint64_t)(s % 3) + more; const char *at = how[s / 3].when; uint32_t gone = 0; float la = 0, lb = 0; int from = 0, late = 0, ms;
        null4_reset(&m); air_init(&w, seed, 976.25, 0); g_rnd = seed * 0x9E3779B97F4A7C15ull + 1; for (int k = 0; k < 8; k++) rnd();
        w.a.at = -1000 - rnd() * 262.5 * 976.19; w.b.at = -1000 - rnd() * 262.5 * 976.25; w.c = (cam_t){ 976.4, -1000 - rnd() * 262.5 * 976.4, 2, -0.66f, 4242, 0 }; w.pc = place(seed + 890);
        for (int p = 0; *at; p++) {
            for (char *to; ms = (int)strtol(at, &to, 10), *at && p >= ms * (RATE / 1000) / N; at = to + strspn(to, " ")) {
                const char who = *to ? *to++ : 'e'; float *const l = who == 'a' ? &la : who == 'b' ? &lb : &w.lc;
                if (who == 'g') { const uint32_t n = (uint32_t)strtol(to, &to, 10) * (RATE / 1000); null4_gap(&m, n); gone += n; w.t += n; }
                else if (who != 'e' && *to == '*') { w.a.at += 976.19 * (20 + 220 * rnd()); to++; }
                else if (who != 'e') { *l = *to++ == '+'; if (who == 'a' && la > 0) from = p + RATE / 20 / N, late = 0; }
            }
            if (!*at) break;
            air_next(&w, la, lb, 0.05f, 45 / fmaxf(la + lb + w.lc, 1)); null4_iq(&m, w.x, N, (uint32_t)p * N + gone, DC, yi, yq, NULL);
            late += la > 0 && p >= from && share(yi, yq, w.ours) < 10;
        }
        SAY("%s, seed %d: 50 ms after ours came on it is lost in %d pieces", how[s / 3].what, (int)seed, late);
        CHECK(late <= 20, "%s, seed %d: 50 ms after ours came on it is lost in %d pieces", how[s / 3].what, (int)seed, late);
    }

    /* Who came on while ours was away has by chance its lines near ours' and its fields some lines from them, as an echo may seem to have: two that are known are two, at once */
    PART(23) for (int s = 0; s < 6; s++) {
        const int off = 12 * FIELD, on = off + 20 * FIELD, end = on + 14 * FIELD; int late = 0, last = 0;
        null4_reset(&m); air_init(&w, 900 + (uint64_t)s + more, 976.2, 0); g_rnd = (900 + (uint64_t)s + more) * 0x9E3779B97F4A7C15ull + 1; for (int k = 0; k < 8; k++) rnd();
        w.b.at = w.a.at + (3 + s) * 976.19 + 100 * rnd() - 50 - 0.01 * on * N / 976.2;
        for (int p = 0; p < end; p++) {
            air_next(&w, p >= off && p < on ? 0 : 1, p >= off ? 2 : 0, 0.05f, 16); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, NULL);
            if (p >= on && share(yi, yq, w.ours) < 10) { late++; last = p - on + 1; }
        }
        SAY("fields %d lines apart, seed %d: ours is lost in %d pieces, the last one is the %d-th", 3 + s, s, late, last);
        CHECK(late <= 3 * FIELD, "fields %d lines apart, seed %d: ours is lost in %d pieces, the last one is the %d-th", 3 + s, s, late, last);
    }

    /* Of ours only an echo is left, some samples late; then nothing, and somebody comes on who was never there before. When ours is back by the direct way it is ours: it was late by another
     * way, and not by its clock */
    PART(24) for (int s = 0; s < 6; s++) {
        const int echo = 24 * FIELD, none = echo + 18 * FIELD, other = none + 3 * FIELD, on = other + (s % 2 ? 60 : 27) * FIELD, end = on + 10 * FIELD, by = 8 + 4 * (s / 2); int late = 0, last = 0;
        const uint64_t seed = 950 + (uint64_t)s + more;
        null4_reset(&m); air_init(&w, seed, 0, 0); w.b = w.a; w.b.at += by; w.c = (cam_t){ 976.25, 40321.5 + 5000. * s, 2, -0.66f, 4242, 0 }; w.pc = place(2 * seed + 3000);
        for (int p = 0; p < end; p++) {
            w.lc = p >= other; air_next(&w, p >= echo && p < on ? 0 : 1, p < none ? 0.7f : 0, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, NULL);
            if (p >= on && share(yi, yq, w.ours) < 10) { late++; last = p - on + 1; }
        }
        SAY("an echo %d samples late, seed %d: ours is lost in %d pieces, the last one is the %d-th", by, (int)seed, late, last);
        CHECK(late <= 6 * FIELD, "an echo %d samples late, seed %d: ours is lost in %d pieces, the last one is the %d-th", by, (int)seed, late, last);
    }

    /* Ours comes by two ways in turn, some samples apart, with another pilot there: the longer way says nothing of where its lines are, nor of its clock */
    PART(25) for (int s = 0; s < 6; s++) {
        static const struct { int by, ms; uint64_t seed; } how[6] = { { 15, 15, 7 }, { 15, 15, 8 }, { 15, 15, 17 }, { 14, 50, 15 }, { 14, 50, 16 }, { 14, 50, 17 } };
        const int by = how[s].by, turn = how[s].ms * (RATE / 1000) / N, on = 26 * FIELD, end = on + 60 * FIELD; const uint64_t seed = how[s].seed + more; int bad = 0;
        null4_reset(&m); air_init(&w, seed, 0, 0); g_rnd = seed * 0x9E3779B97F4A7C15ull + 1; for (int k = 0; k < 8; k++) rnd();
        w.a.at = -1000 - rnd() * 262 * w.a.line; w.b = w.a; w.b.at += by; w.c = (cam_t){ 976.25, -1000 - rnd() * 262 * 976.25, 2, -0.66f, 4242, 0 }; w.pc = place(2 * seed + 3000);
        for (int p = 0; p < end; p++) {
            const int later = p >= on && (p - on) / turn % 2;
            w.lc = p > on / 2 ? 1.5f : 0; air_next(&w, later ? 0 : 1, later ? 1 : 0, 0.08f, 18); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, NULL);
            bad += p >= on && share(yi, yq, later ? w.theirs : w.ours) < 10;
        }
        SAY("two ways %d samples apart, every %d ms the other one, seed %d: ours is lost in %d pieces", by, how[s].ms, (int)seed, bad);
        CHECK(bad <= 64, "two ways %d samples apart, every %d ms the other one, seed %d: ours is lost in %d pieces of %d", by, how[s].ms, (int)seed, bad, end - on);
    }

    /* Nobody else there. Ours has a weak echo, and is gone itself for 31 ms, when that one gets its name; it comes back from elsewhere: the much louder one is the picture */
    PART(26) for (int s = 0; s < 4; s++) {
        const uint64_t seed = (uint64_t[]){ 2, 28, 33, 38 }[s] + more; int bad = 0;
        null4_reset(&m); air_init(&w, seed, 0, 0); g_rnd = seed * 0x9E3779B97F4A7C15ull + 1; for (int k = 0; k < 8; k++) rnd();
        w.a.pal = 1; w.a.line = 983.04; w.a.at = -1000 - rnd() * 262 * w.a.line; w.b = w.a; w.b.at += 50.8;
        const int off = 17 * FIELD + (int)(rnd() * FIELD), on = off + 31 * (RATE / 1000) / N, end = on + 40 * FIELD;
        for (int p = 0; p < end; p++) {
            if (p == on) w.pa = place(2 * seed + 5000);
            air_next(&w, p >= off && p < on ? 0.027f : 1, 0.14f, 0.068f, 40); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, NULL);
            bad += p >= on && share(yi, yq, w.ours) < 14;
        }
        SAY("a weak echo, seed %d: ours is not the picture in %d pieces", (int)seed, bad);
        CHECK(bad <= 4 * FIELD, "a weak echo, seed %d: ours is not the picture in %d pieces of %d", (int)seed, bad, end - on);
    }

    /* Ours with an echo 17 samples late was away and is back. Another pilot comes on, whose clock is 60 to 140 ppm off: some 10 to 90 ms later its lines pass ours', with its fields some
     * lines from ours'. They do not take what is known of ours along */
    PART(27) for (int s = 0; s < 6; s++) {
        const uint64_t seed = (uint64_t[]){ 8, 24, 156, 197, 237, 415 }[s] + more; int bad = 0;
        null4_reset(&m); air_init(&w, seed, 0, 0); g_rnd = seed * 0x9E3779B97F4A7C15ull + 1; for (int k = 0; k < 8; k++) rnd();
        w.a.pal = 1; w.a.line = 983.04; w.a.at = -1000 - rnd() * 262 * w.a.line; w.b = w.a; w.b.at += 17;
        const int off = 22 * FIELD, on = off + 250 * (RATE / 1000) / N, other = on + 230 * (RATE / 1000) / N, end = other + 40 * FIELD;
        const double pass = 0.01 + 0.08 * rnd(), lines = (rnd() < 0.5 ? -1 : 1) * (2 + 4 * rnd()), ppm = (rnd() < 0.5 ? -1 : 1) * (60 + 80 * rnd()) * 1e-6, line = w.a.line * (1 + ppm);
        const double k = floor(((double)other * N + pass * RATE - w.a.at) / w.a.line);     /* ours' line k begins then, and one of the other one's */
        w.c = (cam_t){ line, 0, 2, -0.66f, 4242, 1 }; w.c.at = w.a.at + k * w.a.line + 17 * rnd() - (k + rint(lines)) * line; w.pc = place(2 * seed + 3000);
        for (int p = 0; p < end; p++) {
            w.lc = p >= other ? 2 : 0; air_next(&w, p >= off && p < on ? 0 : 1, 0.23f, 0.055f, p >= other ? 14 : 32); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, NULL);
            bad += p >= other && share_both(yi, yq, w.ours, w.theirs) < 10;
        }
        SAY("the other one's lines pass, %.0f ppm, %.0f lines from ours', seed %d: ours is lost in %d pieces", ppm * 1e6, lines, (int)seed, bad);
        CHECK(bad <= 4 * FIELD, "the other one's lines pass, %.0f ppm, %.0f lines from ours', seed %d: ours is lost in %d pieces of %d", ppm * 1e6, lines, (int)seed, bad, end - other);
    }

    /* Nothing at all, everything overdriven, short pieces: weights that can be used, and no harm */
    null4_reset(&m); memset(w.x, 0, sizeof w.x);
    null4_iq(&m, w.x, N, 0, DC, yi, yq, NULL); CHECK(bytes_ok(m.W), "silence");
    for (int k = 0; k < 8 * N; k++) w.x[k] = (int8_t)(rnd() < 0.5 ? 127 : -128);
    for (int p = 0; p < 20; p++) { null4_iq(&m, w.x, N, (uint32_t)(p * N), DC, yi, yq, NULL); CHECK(bytes_ok(m.W), "overdriven"); }
    int8_t W[8]; memcpy(W, m.W, 8); null4_iq(&m, w.x, 100, 0, DC, yi, yq, NULL); CHECK(!memcmp(W, m.W, 8), "a short piece keeps the weights");
    null4_reset(&m); air_init(&w, 9, 976.9, 71234.5);
    for (int p = 0; p < 200; p++) { air_next(&w, 1, 1, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)(p * N), DC, yi, yq, NULL); CHECK(bytes_ok(m.W) && isfinite(m.p[0][0].r) && isfinite(m.p[1][3].i), "piece %d", p); }

    /* What was known of others is not kept: the proof that there are two ends with the other one, and lines are forgotten before the positions come round again */
    null4_reset(&m); air_init(&w, 5, 976.9, 71234.5);
    for (int p = 0; p < 160; p++) { air_next(&w, 1, 1, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)(p * N), DC, yi, yq, NULL); }
    CHECK(m.held && m.cam[1].beside && m.known == 2, "two that are there: held %d, other %d, known %d", m.held, m.cam[1].beside, m.known);
    m.wrong = 1; int until = 0;
    for (int p = 160; p < 160 + RATE / N / 4; p++) { air_next(&w, 1, 0, 0.05f, 45); null4_iq(&m, w.x, N, (uint32_t)(p * N), DC, yi, yq, NULL); until += m.held; }
    CHECK(!m.held && !m.both && until < 80 && !m.cam[1].seen && share(yi, yq, w.ours) > 15, "held %d for %d pieces, both %u, known %d with nobody else there", m.held, until, m.both, m.known);
    null4_iq(&m, w.x, N, 160u * N + 11u * RATE, DC, yi, yq, NULL); CHECK(!(m.cam[1].sync > 0) && !m.cam[1].beside && m.cam[0].seen < 16, "lines of 11 s ago: %.2f, other %d, ours seen %d", m.cam[1].sync, m.cam[1].beside, m.cam[0].seen);

    /* Without a bias: a strong signal, then nothing at all */
    null4_reset(&m); air_init(&w, 6, 976.9, 71234.5);
    for (int p = 0; p < 20; p++) { air_next(&w, 1, 0, 0.05f, 45); null4_iq(&m, w.x, N, (uint32_t)(p * N), 0, yi, yq, NULL); }
    memset(w.x, 0, sizeof w.x);
    for (int p = 20; p < 420; p++) { null4_iq(&m, w.x, N, (uint32_t)(p * N), 0, yi, yq, NULL); CHECK(bytes_ok(m.W), "silence without a bias, piece %d", p); }

    /* Missing samples count as silence */
    null4_reset(&m); m.silent[0] = 5; m.cam[0].sight = 7; null4_gap(&m, 1000); CHECK(m.silent[0] == 1005 && m.cam[0].sight == 1007 && m.cam[1].sight == UINT32_MAX, "a gap: %u %u", m.silent[0], m.cam[0].sight);
    m.again[0] = m.again[1] = 500; m.stays = 9; m.both = 7; m.held = m.wrong = 1; m.cam[0].seen = m.cam[1].seen = 48; m.tips[0] = m.tips[1] = 9; null4_gap(&m, RATE);
    CHECK(!m.again[0] && !m.again[1] && !m.stays && !m.held && !m.wrong && !m.both && !m.cam[0].seen && !m.cam[1].seen && !m.tips[0] && !m.tips[1], "a long gap leaves something");

    /* A frame in pieces: the same as its pieces one by one, and the sum is mrc4.c's */
    static air_t v; static null4_t m1, m2; static int8_t frame[8 * 4 * N]; static int16_t fi[4 * N], fq[4 * N];
    null4_reset(&m1); null4_reset(&m2); air_init(&v, 21, 976.9, 71234.5);
    for (int p = 0; p < 4; p++) { air_next(&v, 1, 0.7f, 0.05f, 28); memcpy(frame + 8 * p * N, v.x, 8 * N); }
    null4_iq(&m1, frame, 4 * N, 0, DC, fi, fq, NULL);
    for (int at = 0, k; at < 4 * N; at += k) {
        k = 4 * N - at < 3072 ? 4 * N - at : 2048;
        null4_weights(&m2, frame + 8 * at, k, (uint32_t)at, DC, NULL);
        for (int j = at; j < at + k; j += 97) {
            int r = 0, i = 0, br = 0, bi = 0;
            for (int a = 0; a < 4; a++) { const int wr = m2.W[2 * a], wi = m2.W[2 * a + 1], xr = frame[8 * j + 2 * a], xi = frame[8 * j + 2 * a + 1]; r += wr * xr - wi * xi; i += wr * xi + wi * xr; br += wr - wi; bi += wr + wi; }
            CHECK(abs(fi[j] - (int)lrint(r + br * DC / 4.0)) <= 1 && abs(fq[j] - (int)lrint(i + bi * DC / 4.0)) <= 1, "sample %d: %d %d", j, fi[j], fq[j]);
        }
    }
    if (!fails) printf("null4: ok\n");
    return fails != 0;
}
