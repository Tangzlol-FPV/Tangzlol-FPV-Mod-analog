// SPDX-License-Identifier: AGPL-3.0-or-later
/* aim — which way the signal was the strongest while the pilot turned: the logic of the direction page (aim.c).
 *
 * The goggles have no compass and no antenna that points, but the head and body are in the way of what comes from behind:
 * turned all round, the level goes up and down once. A look is the level with the heading it was taken at; aim_fit()
 * lays one wave over the last two minutes of them, level = a + s * age + p * cos(heading) + q * sin(heading), and says where its top
 * is and how far off that may be. `s` takes up what has nothing to do with turning: walking closer, a drone flying away.
 * Reflections make single looks jump by 10 dB and more, so the answer is a rough one and is not given when it would be
 * a guess: too little of the circle seen, too small a wave, too wide an error. The fine one is the antennas' (aim_wave.h); this one
 * stands in where that is not clear.
 *
 * Headings are degrees, right is plus. They have no fixed zero (tg_hub.h) and drift: only differences count.
 * No system calls, for the host test. */
#ifndef FINDER_AIM_H
#define FINDER_AIM_H

#include <math.h>
#include <stdint.h>
#include <string.h>
#include "analog.h"

#define AIM_SECTORS 24          /* of 15 degrees */
#define AIM_EACH 12             /* the newest looks of each are kept: standing still pushes nothing out */
#define AIM_SPAN_MS 120000
/* So many sectors looked at, 270 degrees, before anything is said: once round. Simulated with reflections, a head turned 60
 * degrees to either side gave a direction wrong by more than 45 degrees in 2 to 60 % of the answers, a whole turn in 0 to 7 % */
#define AIM_SEEN 18
#define AIM_WAVE_DB 2.0f        /* half the wave's height, at least */
#define AIM_SURE 30.0f          /* one standard error: shown from here on */
#define AIM_UNSURE 40.0f        /* and no longer than to here */
#define AIM_RAD 0.01745329252f

typedef struct { int64_t ms; float yaw, db; } aim_look_t;
typedef struct { aim_look_t look[AIM_SECTORS][AIM_EACH]; unsigned n[AIM_SECTORS]; } aim_t;      /* n: ever */
typedef struct { int ok; float dir, err, wave; int seen; } aim_dir_t;   /* err: one standard error, wave: dB; seen: sectors */

static inline float aim_turn(float deg)         /* to -180 .. 180 */
{
    deg = fmodf(deg, 360);
    return deg > 180 ? deg - 360 : deg <= -180 ? deg + 360 : deg;
}

static inline int aim_sector(float yaw) { return (int)((aim_turn(yaw) + 180) / 360 * AIM_SECTORS) % AIM_SECTORS; }

static inline void aim_clear(aim_t *a) { memset(a->n, 0, sizeof a->n); }
static inline void aim_add(aim_t *a, int64_t ms, float yaw, float db)
{
    if (!isfinite(yaw) || !isfinite(db)) return;
    const int s = aim_sector(yaw);
    a->look[s][a->n[s]++ % AIM_EACH] = (aim_look_t){ ms, aim_turn(yaw), db };
}
/* Look i of all there may be, or NULL */
static inline const aim_look_t *aim_look(const aim_t *a, unsigned i, int64_t now)
{
    const unsigned s = i / AIM_EACH, k = i % AIM_EACH;
    return k < a->n[s] && now - a->look[s][k].ms <= AIM_SPAN_MS ? &a->look[s][k] : NULL;
}

/* A symmetric 4 x 4 matrix turned into its inverse; 0: it has none */
static inline int aim_inverse(double m[4][4])
{
    double r[4][4] = { { 1 }, { 0, 1 }, { 0, 0, 1 }, { 0, 0, 0, 1 } };
    for (int c = 0; c < 4; c++) {
        int p = c;
        for (int i = c + 1; i < 4; i++) if (fabs(m[i][c]) > fabs(m[p][c])) p = i;
        if (fabs(m[p][c]) < 1e-9) return 0;
        for (int j = 0; j < 4; j++) {
            double t = m[c][j]; m[c][j] = m[p][j]; m[p][j] = t;
            t = r[c][j]; r[c][j] = r[p][j]; r[p][j] = t;
        }
        const double d = 1 / m[c][c];
        for (int j = 0; j < 4; j++) { m[c][j] *= d; r[c][j] *= d; }
        for (int i = 0; i < 4; i++) {
            const double f = m[i][c];
            if (i == c || f == 0) continue;
            for (int j = 0; j < 4; j++) { m[i][j] -= f * m[c][j]; r[i][j] -= f * r[c][j]; }
        }
    }
    memcpy(m, r, sizeof r);
    return 1;
}

/* From the looks no older than AIM_SPAN_MS before `now`. was: one was shown just now, so a little less will do */
static inline aim_dir_t aim_fit(const aim_t *a, int64_t now, int was)
{
    enum { ALIKE = 5, N = AIM_SECTORS * AIM_EACH };     /* reflections last: so many looks in a row say as much as one */
    aim_dir_t d = { 0 };
    unsigned char in[AIM_SECTORS] = { 0 };
    for (unsigned i = 0; i < N; i++) if (aim_look(a, i, now)) in[i / AIM_EACH] = 1;
    for (int s = 0; s < AIM_SECTORS; s++) d.seen += in[s];
    if (d.seen < AIM_SEEN) return d;

    double x[4] = { 0 }, cov[4][4], sigma = 4;
    for (int pass = 0; pass < 4; pass++) {
        double m[4][4] = { { 0 } }, v[4] = { 0 }, sum = 0, w_all = 0;
        for (unsigned i = 0; i < N; i++) {
            const aim_look_t *l = aim_look(a, i, now);
            if (!l) continue;
            const double f[4] = { 1, (double)(now - l->ms) * 0.001, cos(l->yaw * AIM_RAD), sin(l->yaw * AIM_RAD) };
            const double off = pass ? l->db - (x[0] + x[1] * f[1] + x[2] * f[2] + x[3] * f[3]) : 0;
            const double far = fabs(off) / (1.5 * sigma), w = far > 1 ? 1 / far : 1;    /* a deep fade counts less */
            sum += w * off * off; w_all += w;
            for (int r = 0; r < 4; r++) { v[r] += w * f[r] * l->db; for (int c = 0; c < 4; c++) m[r][c] += w * f[r] * f[c]; }
        }
        if (w_all < AIM_SEEN) return d;
        if (pass) sigma = sqrt(sum / w_all);
        if (sigma < 2) sigma = 2;
        /* what is likely before any look: a drift of up to 0.3 dB a second, a wave of about 6 dB */
        const double each = sigma * sigma * ALIKE;
        m[1][1] += each / (0.3 * 0.3);
        m[2][2] += each / (6.0 * 6.0);
        m[3][3] += each / (6.0 * 6.0);
        if (!aim_inverse(m)) return d;
        for (int r = 0; r < 4; r++) { x[r] = 0; for (int c = 0; c < 4; c++) { x[r] += m[r][c] * v[c]; cov[r][c] = m[r][c] * each; } }
    }
    const double wave = hypot(x[2], x[3]);
    d.wave = (float)wave;
    if (wave < 1e-3) return d;
    const double cx = x[2] / wave, sx = x[3] / wave;            /* the error across the direction turns it */
    const double across = sx * sx * cov[2][2] - 2 * sx * cx * cov[2][3] + cx * cx * cov[3][3];
    d.dir = (float)(atan2(x[3], x[2]) / AIM_RAD);
    d.err = (float)(atan2(sqrt(across > 0 ? across : 0), wave) / AIM_RAD);
    d.ok = wave >= AIM_WAVE_DB && d.err <= (was ? AIM_UNSURE : AIM_SURE);
    return d;
}

/* ---- what the pilot sees ---- */

/* The frame stands over the analog picture, which says nothing about where the pilot looks: x is how far to turn, not a place
 * in the picture. Pixels per degree: the panel shows about 48, so the frame moves less than the head does, and is on the screen from
 * further away */
#define AIM_PX_DEG 30.0f
#define AIM_VIEW_W 1920
#define AIM_VIEW_Y 460                  /* the middle, between the screen's upper edge and the card */
#define AIM_FRAME_MIN 130               /* half the frame's side: 4 degrees .. */
#define AIM_FRAME_MAX 380               /* .. to 13: the wider, the less is known */
#define AIM_SLOW_MS 1200                /* the blink, on and off, turned away .. */
#define AIM_FAST_MS 400                 /* .. and straight at it: under three flashes a second, for those whom they harm */

/* The frame's middle on the screen: x may be far outside. `off`: degrees to the right of straight ahead */
typedef struct { int x, y, half, side; } aim_place_t;          /* side: -1 or 1: outside, turn that way; 0: on the screen */
static inline aim_place_t aim_place(float off, float err, int was)
{
    aim_place_t p;
    const float half = 2 * err * AIM_PX_DEG;
    p.half = half < AIM_FRAME_MIN ? AIM_FRAME_MIN : half > AIM_FRAME_MAX ? AIM_FRAME_MAX : (int)half;
    p.x = AIM_VIEW_W / 2 + (int)lrintf(off * AIM_PX_DEG);
    p.y = AIM_VIEW_Y;
    if (p.x - p.half >= 0 && p.x + p.half <= AIM_VIEW_W) p.side = 0;
    /* right behind, the shorter way changes with every movement of the head: the way shown stays */
    else if (was && fabsf(off) > 165) p.side = was;
    else p.side = off < 0 ? -1 : 1;
    return p;
}

/* 1: he looks at it, as well as it is known. was: he did just now */
static inline int aim_ahead(float off, float err, int was) { return fabsf(off) <= (err < 4 ? 4 : err > 12 ? 12 : err) + (was ? 2 : 0); }

/* 0 turned away or nothing heard .. 1 straight at it and the signal at its strongest */
static inline float aim_hot(float off, float near)
{
    const float a = 1 - fabsf(off) / 90;
    return 0.7f * (a < 0 ? 0 : a) + 0.3f * (near < 0 ? 0 : near > 1 ? 1 : near);
}
static inline int aim_blink(float hot) { return (int)lrintf(AIM_SLOW_MS * powf((float)AIM_FAST_MS / AIM_SLOW_MS, hot)); }
/* The blink goes on from where it is when its pace changes. 1: shown now */
static inline int aim_phase(float *phase, int64_t ms, int period)
{
    *phase += (float)ms / (float)period;
    *phase -= floorf(*phase);
    return *phase < 0.62f;
}

/* ---- the page's logic: samples and headings in, a direction out ---- */

#define AIM_SILENT_MS 3000
#define AIM_HOLD_MS 10000               /* a fine direction that is not clear any more: so long still better than a rough one */
#define AIM_CLOSE (-36)                 /* dB, a few metres: -17 to -35 were heard beside the drone, -36 to -45 some steps before (2026-12-28) */
#define AIM_CLOSE_MS 1000               /* .. there every step changes the direction, and one that is not clear any more is an old one */
#define AIM_STRONGER 6                  /* dB over what was heard when the last direction was kept: it is not the last word any more */
enum { AIM_NONE = 0, AIM_LIVE, AIM_KEPT };
typedef struct {
    aim_t looks;
    aim_dir_t rough, fit;       /* by the level; and the one that counts */
    aim_kept_t kept;
    int own;                    /* kept: found by this page, not read from the file */
    int state, seen;            /* AIM_NONE ..; sectors looked at */
    int close;                  /* aim_close(), from the page */
    float dir;                  /* the shown one, following */
    int64_t heard, fine_at;     /* fine_at: the last fine one, 0: never */
} aim_find_t;

/* 1: it is a few metres away. was: so it was just now */
static inline int aim_close(int was, int heard, float db) { return heard && db >= AIM_CLOSE - (was ? 4 : 0); }
static inline void aim_find_reset(aim_find_t *a) { memset(a, 0, sizeof *a); }

/* Five times a second. heard: finder_look()'s, picture: there is one; db: the antennas' mean; fine: the antennas' answer
 * (aim_wave.h) or NULL */
static inline void aim_find_look(aim_find_t *a, int64_t ms, int headed, float yaw, float db, int heard, int picture, const aim_dir_t *fine)
{
    if (heard) a->heard = ms;
    const int lately = a->heard && ms - a->heard <= AIM_SILENT_MS, was = a->state;
    /* silence says "not there" only while something was heard not long ago: a battery that is empty is heard nowhere */
    if (headed && lately) aim_add(&a->looks, ms, yaw, db);
    a->rough = aim_fit(&a->looks, ms, was == AIM_LIVE);
    a->seen = a->rough.seen;
    if (a->close && ms - a->fine_at >= AIM_CLOSE_MS) a->fine_at = 0;
    int ok = 0;
    if (fine && fine->ok) {
        a->fit = *fine;
        a->fine_at = ms;
        ok = 1;
    } else if (a->fine_at && ms - a->fine_at < AIM_HOLD_MS) ok = lately;
    else if (a->rough.ok && lately && !a->close) { a->fit = a->rough; a->fine_at = 0; ok = 1; }
    if (ok) {
        a->kept = (aim_kept_t){ AIM_MAGIC, AIM_FINDER, ms, a->fit.dir, a->fit.err, db };
        a->own = 1;
        /* follows, but does not wander round from one that has nothing to do with it */
        const float step = aim_turn(a->fit.dir - a->dir);
        a->dir = was != AIM_LIVE || fabsf(step) > 40 ? a->fit.dir : aim_turn(a->dir + step * 0.35f);
        a->state = AIM_LIVE;
    } else if (!a->close && aim_kept_ok(&a->kept, ms) && !(picture && !a->own) && !(heard && db > a->kept.db + AIM_STRONGER)) {
        /* from before a crash: with a picture, or much closer to it, a turn now says more */
        a->dir = a->kept.dir;
        a->state = AIM_KEPT;
    } else {
        a->state = AIM_NONE;
        if (!aim_kept_ok(&a->kept, ms)) a->own = 0;
    }
}
/* What was kept from the flight or by a finder before: the newest of them, but not over what this page found */
static inline void aim_find_keep(aim_find_t *a, const aim_kept_t *k, int64_t now)
{
    if (aim_kept_ok(k, now) && (!aim_kept_ok(&a->kept, now) || (!a->own && k->ms > a->kept.ms))) { a->kept = *k; a->own = 0; }
}
#endif
