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
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL %s:%d: %s: ", __FILE__, __LINE__, #c); printf(__VA_ARGS__); printf("\n"); fails++; } } while (0)

static uint64_t g_rnd = 88172645463325252ull;
static double rnd(void) { g_rnd ^= g_rnd << 13; g_rnd ^= g_rnd >> 7; g_rnd ^= g_rnd << 17; return (double)(g_rnd >> 11) / 9007199254740992.0; }
static float g_gauss[1 << 16], g_wave[2][1 << 12];              /* noise; a turn's cosine and sine */

/* A camera: its line's length and where its line 0 began, its picture (columns of grey that change from line to line), its carrier's place */
typedef struct { double line, at, phase; float blank; uint32_t seed; } cam_t;
/* The level where line l of a field is `frac` through */
static float cam_level(const cam_t *c, int l, float frac)
{
    if (l < 6) return c->blank - (frac < 0.44f ? SYNC : 0);            /* the field sync's long pulses */
    if (frac < 0.0707f) return c->blank - SYNC;
    if (frac < 0.1475f || frac > 0.975f || l < 17) return c->blank;    /* the porches, and lines without a picture */
    const uint32_t col = (uint32_t)(frac * 24), h = (c->seed + col * 2654435761u + (uint32_t)(l / 7) * 40503u) * 2246822519u;
    return c->blank + SYNC * 2.4f * (float)((h >> 20 & 255) / 255.0);
}
static void cam_wave(cam_t *c, double t0, float *re, float *im)
{
    double lines = (t0 - c->at) / c->line, field = fmod(lines, 262.5);
    lines -= floor(lines);
    for (int k = 0; k < N; k++) {
        c->phase += t0 + k < c->at ? c->blank : cam_level(c, (int)field, (float)lines);
        const unsigned i = (unsigned)(int)(c->phase * (4096 / (2 * M_PI)) + 67108864.5) & 4095;     /* no call of floor() or lrint(): there are millions */
        re[k] = g_wave[0][i]; im[k] = g_wave[1][i];
        if ((lines += 1 / c->line) >= 1) lines -= 1;
        if ((field += 1 / c->line) >= 262.5) field -= 262.5;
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

/* `noise`: the other one is no camera but noise on a carrier, as steady in size as a transmitter's wave: what a burst is at its worst */
typedef struct { cam_t a, b; place_t pa, pb; double t; float ours[2][N], theirs[2][N]; int8_t x[8 * N]; int noise; double turn; } air_t;
/* The next piece: ours at `la`, the other one at `lb` (amplitudes, 0: off), noise `sg` a part, all by `gain` */
static void air_next(air_t *w, float la, float lb, float sg, float gain)
{
    cam_wave(&w->a, w->t, w->ours[0], w->ours[1]);
    if (!w->noise) cam_wave(&w->b, w->t, w->theirs[0], w->theirs[1]);
    else for (int k = 0; k < N; k++) { w->turn += (rnd() - 0.5) * 1.4; w->theirs[0][k] = (float)cos(w->turn); w->theirs[1][k] = (float)sin(w->turn); }
    unsigned from[8]; for (int j = 0; j < 8; j++) from[j] = (unsigned)(rnd() * 65536);
    for (int k = 0; k < N; k++) for (int a = 0; a < 4; a++) {
        const float n0 = g_gauss[(from[2 * a] + (unsigned)k) & 65535], n1 = g_gauss[(from[2 * a + 1] + (unsigned)k) & 65535], ar = w->ours[0][k], ai = w->ours[1][k], br = w->theirs[0][k], bi = w->theirs[1][k];
        const float re = la * (w->pa.r[a] * ar - w->pa.i[a] * ai) + lb * (w->pb.r[a] * br - w->pb.i[a] * bi) + sg * n0;
        const float im = la * (w->pa.r[a] * ai + w->pa.i[a] * ar) + lb * (w->pb.r[a] * bi + w->pb.i[a] * br) + sg * n1;
        const float qr = gain * re + 128.5f - DC / 4.0f, qi = gain * im + 128.5f - DC / 4.0f;
        w->x[8 * k + 2 * a] = (int8_t)((qr > 255 ? 255 : qr < 0 ? 0 : (int)qr) - 128); w->x[8 * k + 2 * a + 1] = (int8_t)((qi > 255 ? 255 : qi < 0 ? 0 : (int)qi) - 128);
    }
    w->t += N;
}
/* dB of `s` in the combined samples against all the rest of them */
static double share(const int16_t *yi, const int16_t *yq, float s[2][N])
{
    double cr = 0, ci = 0, all = 0;
    for (int k = 0; k < N; k++) { cr += yi[k] * s[0][k] + yq[k] * s[1][k]; ci += yq[k] * s[0][k] - yi[k] * s[1][k]; all += (double)yi[k] * yi[k] + (double)yq[k] * yq[k]; }
    const double own = (cr * cr + ci * ci) / N, rest = all - own;
    return 10 * log10((own + 1e-9) / ((rest > all * 1e-5 ? rest : all * 1e-5) + 1e-9));
}
static void air_init(air_t *w, uint64_t seed, double line_b, double at_b)
{
    memset(w, 0, sizeof *w);
    w->a = (cam_t){ 976.19, -1000, 0, -0.70f, 11 }; w->b = (cam_t){ line_b, at_b, 1, -0.62f, 977 };
    w->pa = place(2 * seed); w->pb = place(2 * seed + 1);
}
/* What the decoder says of camera c's picture, once a field */
static void lines_of(null4_t *m, const air_t *w, const cam_t *c)
{
    /* line 0 is a whole number of lines from the one before: every second field has half a line more */
    const double field = 262.5 * c->line, n = ceil(floor((w->t - c->at) / field) * 262.5);
    null4_lines(m, (uint32_t)(int64_t)llround(c->at + n * c->line), (float)c->line, (float)field, SYNC);
}
/* The decoder: it tells the lines of whatever picture goes out, once that was the same for some fields */
typedef struct { int whose, fields; } dec_t;
static void dec_field(dec_t *d, null4_t *m, air_t *w, const int16_t *yi, const int16_t *yq)
{
    const int now = share(yi, yq, w->ours) > 10 ? 1 : share(yi, yq, w->theirs) > 10 ? 2 : 0;
    d->fields = now == d->whose ? d->fields + 1 : 0; d->whose = now;
    if (now && d->fields >= 3) lines_of(m, w, now == 1 ? &w->a : &w->b);
}
static int bytes_ok(const int8_t W[8]) { int s = 0; for (int j = 0; j < 8; j++) s += abs(W[j]); return s > 0 && s <= 254; }

int main(void)
{
    for (int k = 0; k < 65536; k++) { double u = rnd(), v = rnd(); if (u < 1e-12) u = 1e-12; g_gauss[k] = (float)(sqrt(-2 * log(u)) * cos(2 * M_PI * v)); }
    for (int k = 0; k < 4096; k++) { g_wave[0][k] = (float)cos(2 * M_PI * k / 4096); g_wave[1][k] = (float)sin(2 * M_PI * k / 4096); }
    static air_t w; static null4_t m; static int16_t yi[N], yq[N], zi[N], zq[N]; null4_log_t log;
    enum { FIELD = 128,         /* pieces of about a field */
        STAY = RATE / 10 / N + 8 };     /* and of the time that somebody has to be there who is not known by the lines */

    /* Nobody else there: as good as mrc4.c, clear or weak */
    for (int weak = 0; weak < 3; weak++) {
        const float sg = weak == 0 ? 0.07f : weak == 1 ? 0.5f : 0.9f;          /* 20, 3 and -2 dB an antenna */
        double a = 0, b = 0; mrc4_t mrc; mrc4_reset(&mrc); mrc.dc = DC; null4_reset(&m); air_init(&w, 5, 977, 0);
        for (int p = 0; p < 300; p++) {
            air_next(&w, 1, 0, sg, weak ? 28 : 45); null4_iq(&m, w.x, N, (uint32_t)(p * N), DC, yi, yq, NULL); mrc4_iq(&mrc, w.x, N, zi, zq);
            CHECK(bytes_ok(m.W), "weights");
            if (p >= 40) { a += share(yi, yq, w.ours); b += share(zi, zq, w.ours); }
        }
        CHECK(a / 260 > b / 260 - 0.3, "alone, noise %.2f: %.1f dB, mrc4 %.1f", sg, a / 260, b / 260);
    }

    /* Another one comes on, as strong as ours or ten dB stronger: ours stays */
    for (int s = 0; s < 6; s++) for (int strong = 0; strong < 2; strong++) {
        const float lb = strong ? 3.16f : 1; int bad = 0, was_bad = 0, theirs = 0; mrc4_t mrc; mrc4_reset(&mrc); mrc.dc = DC; null4_reset(&m);
        memset(&log, 0, sizeof log); air_init(&w, 100 + (uint64_t)s, 976.9, 71234.5);
        for (int p = 0; p < 8 * FIELD; p++) {
            air_next(&w, 1, p >= 4 * FIELD ? lb : 0, 0.05f, 45 / (1 + (p >= 4 * FIELD ? lb : 0))); null4_iq(&m, w.x, N, (uint32_t)(p * N), DC, yi, yq, &log);
            mrc4_iq(&mrc, w.x, N, zi, zq); if (p % FIELD == FIELD - 1) lines_of(&m, &w, &w.a);
            if (p >= 4 * FIELD + 2) { bad += share(yi, yq, w.ours) < 12; was_bad += share(zi, zq, w.ours) < 8; theirs += share(yi, yq, w.theirs) > 0; }
        }
        CHECK(bad <= 4 && !theirs, "seed %d, %s: %d pieces of %d under 12 dB, %d the other one's", s, strong ? "10 dB stronger" : "as strong", bad, 4 * FIELD - 2, theirs);
        CHECK(!strong || was_bad > 3 * FIELD, "mrc4 alone lost ours in %d", was_bad);
        CHECK(log.with > 3 * FIELD && log.silent < 8, "the log: %u with another one, %u silent", log.with, log.silent);
        CHECK(fabs(log.level / log.with - (strong ? 10 : 0)) < 3.5, "the log's level: %.1f dB", log.level / log.with);
    }

    /* Taken for each other: the lines turn it, with the syncs apart, and with them together by the other one's field sync */
    for (int together = 0; together < 2; together++) {
        null4_reset(&m); memset(&log, 0, sizeof log); air_init(&w, 3, together ? 976.19 : 976.9, together ? -1000 + 100 * 976.19 : 71234.5);
        int back = -1, lost = 0;
        for (int p = 0; p < 11 * FIELD; p++) {
            air_next(&w, 1, p >= 4 * FIELD ? 1 : 0, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)(p * N), DC, yi, yq, &log); if (p % FIELD == FIELD - 1) lines_of(&m, &w, &w.a);
            const double o = share(yi, yq, w.ours);
            if (p == 7 * FIELD) { n4_t x[4]; memcpy(x, m.p[0], sizeof x); memcpy(m.p[0], m.p[1], sizeof x); memcpy(m.p[1], x, sizeof x); m.cam[0].votes = -1; }
            else if (p > 7 * FIELD && back < 0 && o > 10) back = p - 7 * FIELD;
            else if (o < 10 && p > 4 * FIELD + 2 && (p < 7 * FIELD || back >= 0)) lost++;
        }
        CHECK(back > 0 && back <= (together ? FIELD + 4 : 12), "%s: ours is back after %d pieces", together ? "syncs together" : "syncs apart", back);
        CHECK(lost <= 4 && log.turned >= 1, "%s: %d pieces lost, turned %u times", together ? "syncs together" : "syncs apart", lost, log.turned);
    }

    /* Ours silent for two milliseconds, then for longer: the other one's picture after a second, and ours again when it is back, wherever both have gone
     * meanwhile, and with a camera that was switched on anew */
    enum { PLACE, FAR, ANEW, CASES };
    for (int how = 0; how < CASES; how++) {
        static const char *const name[] = { "in place", "both have moved", "switched on anew" };
        null4_reset(&m); memset(&log, 0, sizeof log); air_init(&w, 8, 976.25, 71234.5);
        const int gap = 10 * FIELD, back = gap + 15, off = 13 * FIELD, on = off + RATE / N * 5 / 4; int bad = 0, shown = 0, after = 0;
        const place_t to = place(77), from = w.pb; dec_t dec = { 0, 0 };
        for (int p = 0; p < on + (how == ANEW ? 24 : 12) * FIELD; p++) {
            const int silent = (p >= gap && p < back) || (p >= off && p < on);
            if (how == FAR && p == off + 40) w.pa = place(99);
            if (how == FAR && p > off + 40 && p <= on) for (int a = 0; a < 4; a++) {    /* the other one goes round, slowly */
                const float g = (float)(p - off - 40) / (float)(on - off - 40);
                w.pb.r[a] = from.r[a] + g * (to.r[a] - from.r[a]); w.pb.i[a] = from.i[a] + g * (to.i[a] - from.i[a]);
            }
            if (how == ANEW && p == on - 20) w.a.at += 100300;
            air_next(&w, silent ? 0 : 1, p >= 8 * FIELD ? 1.4f : 0, 0.05f, 20); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, &log); if (p % FIELD == FIELD - 1) dec_field(&dec, &m, &w, yi, yq);
            const double o = share(yi, yq, w.ours);
            if (p >= back + 2 && p < off) bad += o < 10;
            if (p >= off + RATE / N + 4 && p < on) shown += share(yi, yq, w.theirs) > 10;
            if (p >= on + 3) after += o < 10;
        }
        CHECK(bad <= 4, "%s: after 2 ms of silence %d pieces are not ours", name[how], bad);
        CHECK(shown > (on - off - RATE / N - 4) * 9 / 10, "%s: the other one is shown in %d pieces of %d", name[how], shown, on - off - RATE / N - 4);
        /* what comes has to stay for 100 ms, as its lines are not known well enough any more; switched on anew the other one may even be tried for some fields */
        CHECK(after <= (how == ANEW ? 6 * FIELD : 0) + STAY && share(yi, yq, w.ours) > 10, "%s: back after more than a second: %d pieces are not ours", name[how], after);
        CHECK(log.shown > 0 && !m.shown, "%s: the log's shown %u, now %d", name[how], log.shown, m.shown);
    }

    /* The other one took ours' name while ours was gone, for longer than its lines are known: whoever comes is tried, and it is ours by its lines; when it is
     * not (a third one, or a camera switched on anew: nobody can say), the first one is shown again */
    for (int anew = 0; anew < 2; anew++) {
        null4_reset(&m); memset(&log, 0, sizeof log); air_init(&w, 12, 976.25, 71234.5);
        const int off = 10 * FIELD, on = 26 * FIELD, end = 54 * FIELD; int ours = 0, last = 0; dec_t dec = { 0, 0 };
        for (int p = 0; p < end; p++) {
            if (p == off + 8) { n4_t x[4]; memcpy(x, m.p[0], sizeof x); memcpy(m.p[0], m.p[1], sizeof x); memcpy(m.p[1], x, sizeof x); m.silent[1] = m.silent[0]; m.silent[0] = 0; m.cam[0].v[2] = 1e-5; }
            if (anew && p == on - 20) w.a.at += 100300;
            air_next(&w, p >= off && p < on ? 0 : 1, p >= 8 * FIELD ? 1 : 0, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, &log); if (p % FIELD == FIELD - 1) dec_field(&dec, &m, &w, yi, yq);
            const double o = share(yi, yq, w.ours);
            if (p == on - 1) CHECK(share(yi, yq, w.theirs) > 10 && m.cam[1].told >= 3, "the other one was to have ours' name: %.1f dB, told %d", share(yi, yq, w.theirs), m.cam[1].told);
            if (p >= on + 8) ours += o > 10;
            if (p >= end - FIELD) last += o > 10;
        }
        if (anew) CHECK(ours > 3 * FIELD && ours < 17 * FIELD && last < 4, "tried for %d pieces, %d in the last field", ours, last);
        else CHECK(ours >= end - on - 16 - STAY, "ours in %d pieces of %d", ours, end - on - 8);
    }

    /* Nobody else there but bursts that sound like a transmitter, 1 ms long, each from somewhere else. Ours is gone, for longer than its lines are known, and comes
     * back from another place with its camera switched on anew: it is not taken for one of them */
    for (int s = 0; s < 4; s++) {
        null4_reset(&m); memset(&log, 0, sizeof log); air_init(&w, 60 + (uint64_t)s, 976.25, 71234.5);
        const int off = 8 * FIELD, on = 30 * FIELD, end = 38 * FIELD; int bad = 0; dec_t dec = { 0, 0 };
        for (int p = 0; p < end; p++) {
            if (p % 40 == 0) w.pb = place(5000 + (uint64_t)(p + 7 * s));
            if (p == off) m.cam[0].v[2] = 1e-5;
            if (p == on - 20) { w.a.at += 100300; w.pa = place(300 + (uint64_t)s); }
            const int burst = p > 6 * FIELD && p % 40 < 8;
            air_next(&w, p >= off && p < on ? 0 : 1, burst ? 1 : 0, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, &log); if (p % FIELD == FIELD - 1) dec_field(&dec, &m, &w, yi, yq);
            if (p >= on + 2 * FIELD) bad += !burst && share(yi, yq, w.ours) < 10;
        }
        CHECK(bad <= 60, "bursts, seed %d: ours is lost in %d pieces of %d after its return", s, bad, end - on - 2 * FIELD);
    }

    /* The same after more than ten seconds, by when its lines are forgotten, and with bursts from one or two places, 1 ms each, every 6 or 13 ms. Once a long one comes
     * first; once the seconds are missing in the stream, and a burst is where ours was heard last */
    for (int s = 0; s < 12; s++) {
        null4_reset(&m); memset(&log, 0, sizeof log); air_init(&w, 80 + (uint64_t)s, 976.25, 71234.5);
        const int gap = s % 3 == 1, each = s & 1 ? 100 : 50, off = 8 * FIELD, on = off + 200, end = on + 8 * FIELD; int bad = 0; dec_t dec = { 0, 0 }; uint32_t extra = 0;
        for (int p = 0; p < end; p++) {
            if (p == off + (gap ? 0 : 20)) { if (gap) null4_gap(&m, 11u * RATE); extra = 11u * RATE; w.t += 11.0 * RATE; }
            if (p == on - 20) { w.a.at += 100300; w.pa = place(400 + (uint64_t)s); }
            const int burst = p >= off && (gap ? (p - off) % each < 8 : p >= off + 40 && (p < off + 120 || p % each < 8));
            if (p % each == 0) w.pb = place(700 + (uint64_t)(s < 6 ? p / each % 2 : 0) + 2 * (uint64_t)s);
            air_next(&w, p >= off && p < on ? 0 : 1, burst ? 1 : 0, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)p * N + extra, DC, yi, yq, &log); if (p % FIELD == FIELD - 1) dec_field(&dec, &m, &w, yi, yq);
            if (p >= on + 2 * FIELD) bad += !burst && share(yi, yq, w.ours) < 10;
        }
        CHECK(bad <= 60, "back after 11 s, seed %d: ours is lost in %d pieces of %d", s, bad, end - on - 2 * FIELD);
    }

    /* Two pilots; the other one leaves, and a second later ours is gone for half a second and comes back switched on anew, just when a burst of 10 ms is there, and
     * others every half second after it: ours is ours again, and stays when somebody else comes on */
    for (int s = 0; s < 3; s++) {
        null4_reset(&m); memset(&log, 0, sizeof log); air_init(&w, 120 + (uint64_t)s, 976.25, 71234.5);
        const place_t pilot = w.pb, noise_ = place(900 + (uint64_t)s);
        const int left = 14 * FIELD, off = left + 60 * FIELD, on = off + 30 * FIELD, late = on + 90 * FIELD, end = late + 20 * FIELD; int bad = 0, worse = 0; dec_t dec = { 0, 0 };
        for (int p = 0; p < end; p++) {
            if (p == on - 20) { w.a.at += 100300; w.pa = place(950 + (uint64_t)s); }
            const int other = (p >= 6 * FIELD && p < left) || p >= late, burst = p >= on - 40 && p < late && (p - on + 40) % (30 * FIELD) < 78;
            w.pb = other ? pilot : noise_;
            air_next(&w, p >= off && p < on ? 0 : 1, other || burst ? 1 : 0, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, &log); if (p % FIELD == FIELD - 1) dec_field(&dec, &m, &w, yi, yq);
            const int lost = !burst && share(yi, yq, w.ours) < 10;
            if (p >= on + 2 * FIELD && p < late) bad += lost;
            if (p >= late + 4) worse += lost;
        }
        CHECK(bad <= 60 && worse <= 200, "the other pilot left, seed %d: ours is lost in %d pieces of %d, and in %d of %d when there is another one again", s, bad, late - on - 2 * FIELD, worse, end - late - 4);
    }

    /* A camera is known by its lines within some milliseconds, down to a weak picture, and noise never, however long it lasts */
    for (int s = 0; s < 6; s++) {
        const float sg = s % 3 == 2 ? 0.7f : s % 3 ? 0.5f : 0.05f; int first = -1, seen = 0, most = 0;
        null4_reset(&m); air_init(&w, 140 + (uint64_t)s, 976.25, 71234.5);
        if (s >= 3) w.a.line = 983.04;                                          /* PAL's */
        for (int p = 0; p < 4 * FIELD; p++) {
            air_next(&w, 1, 0, sg, 30); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, NULL);
            if (first < 0 && m.tips[0] >= 24) first = p;
            if (p >= FIELD) seen += m.tips[0] >= 24;
        }
        CHECK(first >= 0 && first < 60 && seen > 3 * FIELD * 9 / 10, "a camera, noise %.2f, seed %d: known after %d pieces, then in %d of %d", sg, s, first, seen, 3 * FIELD);
        null4_reset(&m); w.noise = 1;
        for (int p = 0; p < 12 * FIELD; p++) { air_next(&w, 0, 1, 0.05f, 30); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, NULL); if (m.tips[0] > most) most = m.tips[0]; if (m.tips[1] > most) most = m.tips[1]; }
        CHECK(most < 12, "noise taken for a camera, seed %d: %d lines", s, most);
    }

    /* A pilot alone, with bursts of 10 ms every half second or of 150 ms every second. Switched on anew just now, with a burst in the other one's name as the old camera's
     * lines are lost; and with the other one's name already, whatever gave it: the picture may be gone for a second then, but not for longer, and no burst takes it away */
    for (int s = 0; s < 4; s++) {
        const int named = s & 1, each = s & 2 ? 60 * FIELD : 30 * FIELD, burst_ = s & 2 ? 1143 : 78, off = 10 * FIELD, on = off + 30 * FIELD, from = on + 8 * FIELD, end = from + 2 * RATE / N;
        int bad = 0, last = 0; dec_t dec = { 0, 0 };
        null4_reset(&m); memset(&log, 0, sizeof log); air_init(&w, 240 + (uint64_t)s, 976.25, 71234.5); w.noise = 1;
        for (int p = 0; p < end; p++) {
            const int burst = p >= from && (p - from) % each < burst_;
            if (p == on - 1) { w.a.at += 100300; w.pa = place(260 + (uint64_t)s); }
            if (p >= from && (p - from) % each == 0) w.pb = place(300 + (uint64_t)(p / each) + 40 * (uint64_t)s);
            if (named && p == from - 2) {
                memcpy(m.p[1], m.p[0], sizeof m.p[1]); memset(m.p[0], 0, sizeof m.p[0]); m.p[0][0].r = 20; m.known = 2;
                m.cam[2] = m.cam[m.cam[1].told ? 1 : 0]; m.cam[2].sight = 0; m.cam[1].told = 0; m.other = 1; m.silent[0] = 2 * RATE; m.silent[1] = 0; m.tips[1] = m.tips[0]; m.tip[1] = m.tip[0]; m.tips[0] = 0;
                m.without = 0; m.cam[0].sight = 2 * RATE;
            }
            if (p == off) m.cam[0].v[2] = 1e-5;         /* so that its lines are lost when it is back */
            air_next(&w, p >= off && p < on ? 0 : 1, burst ? 1 : 0, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)p * N, DC, yi, yq, &log); if (p % FIELD == FIELD - 1) dec_field(&dec, &m, &w, yi, yq);
            const int lost = p >= from && share(yi, yq, w.ours) < 10;
            bad += lost; if (p >= from + RATE / N * 5 / 4) last += lost;
        }
        CHECK(bad <= (named ? RATE / N * 5 / 4 : 60) && last <= 20, "alone, bursts, seed %d: ours is lost in %d pieces, %d of them later", s, bad, last);
    }

    /* At the start with both on the air, the stronger one is ours */
    for (int s = 0; s < 6; s++) {
        int good = 0; null4_reset(&m); air_init(&w, 40 + (uint64_t)s, 976.9, 71234.5);
        double pa = 0, pb = 0; for (int a = 0; a < 4; a++) { pa += w.pa.r[a] * w.pa.r[a] + w.pa.i[a] * w.pa.i[a]; pb += w.pb.r[a] * w.pb.r[a] + w.pb.i[a] * w.pb.i[a]; }
        const float lb = (float)sqrt(pa / pb) * 0.6f;
        for (int p = 0; p < FIELD; p++) { air_next(&w, 1, lb, 0.05f, 28); null4_iq(&m, w.x, N, (uint32_t)(p * N), DC, yi, yq, NULL); good += p >= 30 && share(yi, yq, w.ours) > 10; }
        CHECK(good >= FIELD - 32, "seed %d: the stronger one in %d of %d", s, good, FIELD - 30);
    }

    /* Nothing at all, everything overdriven, short pieces, nonsense from the decoder: weights that can be used, and no harm */
    null4_reset(&m); memset(w.x, 0, sizeof w.x);
    null4_iq(&m, w.x, N, 0, DC, yi, yq, NULL); CHECK(bytes_ok(m.W), "silence");
    for (int k = 0; k < 8 * N; k++) w.x[k] = (int8_t)(rnd() < 0.5 ? 127 : -128);
    for (int p = 0; p < 20; p++) { null4_iq(&m, w.x, N, (uint32_t)(p * N), DC, yi, yq, NULL); CHECK(bytes_ok(m.W), "overdriven"); }
    int8_t W[8]; memcpy(W, m.W, 8); null4_iq(&m, w.x, 100, 0, DC, yi, yq, NULL); CHECK(!memcmp(W, m.W, 8), "a short piece keeps the weights");
    null4_reset(&m);
    null4_lines(&m, 0, NAN, 256250, SYNC); null4_lines(&m, 0, 976, NAN, SYNC); null4_lines(&m, 0, 976, 256250, NAN); null4_lines(&m, 0, 0, 0, 0);
    CHECK(!m.cam[0].told, "nonsense taken for lines");
    air_init(&w, 9, 976.9, 71234.5);
    for (int p = 0; p < 200; p++) { air_next(&w, 1, 1, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)(p * N), DC, yi, yq, NULL); CHECK(bytes_ok(m.W) && isfinite(m.p[0][0].r) && isfinite(m.p[1][3].i), "piece %d", p); }

    /* What was known of others is not kept: a trial ends with the one that is tried, and lines are forgotten before the positions come round again */
    null4_reset(&m); air_init(&w, 5, 976.9, 71234.5);
    for (int p = 0; p < 40; p++) { air_next(&w, 1, 1, 0.05f, 22); null4_iq(&m, w.x, N, (uint32_t)(p * N), DC, yi, yq, NULL); }
    m.doubt = m.trying = 1; m.tried = 1;
    for (int k = 1; k < 3; k++) { m.cam[k].told = 3; m.cam[k].line = 976.2; m.cam[k].field = 256250; m.cam[k].sync = SYNC; m.cam[k].line0 = 40u * N; m.cam[k].v[0] = 1; }
    for (int p = 40; p < 40 + RATE / N / 4; p++) { air_next(&w, 1, 0, 0.05f, 45); null4_iq(&m, w.x, N, (uint32_t)(p * N), DC, yi, yq, NULL); }
    CHECK(!m.doubt && !m.trying && m.known == 1 && share(yi, yq, w.ours) > 15, "doubt %d, a trial %d, known %d with nobody else there", m.doubt, m.trying, m.known);
    null4_iq(&m, w.x, N, 40u * N + 11u * RATE, DC, yi, yq, NULL); CHECK(!m.cam[1].told && !m.cam[2].told, "lines of 11 s ago: told %d, %d", m.cam[1].told, m.cam[2].told);

    /* Without a bias: a strong signal, then nothing at all */
    null4_reset(&m); air_init(&w, 6, 976.9, 71234.5);
    for (int p = 0; p < 20; p++) { air_next(&w, 1, 0, 0.05f, 45); null4_iq(&m, w.x, N, (uint32_t)(p * N), 0, yi, yq, NULL); }
    memset(w.x, 0, sizeof w.x);
    for (int p = 20; p < 420; p++) { null4_iq(&m, w.x, N, (uint32_t)(p * N), 0, yi, yq, NULL); CHECK(bytes_ok(m.W), "silence without a bias, piece %d", p); }

    /* Missing samples count as silence */
    null4_reset(&m); m.silent[0] = 5; m.cam[0].sight = 7; null4_gap(&m, 1000); CHECK(m.silent[0] == 1005 && m.cam[0].sight == 1007 && m.cam[1].sight == UINT32_MAX, "a gap: %u %u", m.silent[0], m.cam[0].sight);
    m.again[0] = m.again[1] = 500; m.stays = 9; m.came = m.other = m.trying = m.tried = 1; null4_gap(&m, RATE); CHECK(!m.again[0] && !m.again[1] && !m.stays && !m.came && !m.other && !m.trying && !m.tried, "a long gap leaves something");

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
