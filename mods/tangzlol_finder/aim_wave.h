// SPDX-License-Identifier: AGPL-3.0-or-later
/* aim_wave — which way the drone is, from the phase between the headset's left and right antenna.
 *
 * The two fold-out antennas are some 17 cm apart, three waves of 5.8 GHz. Straight ahead both hear the drone at the same moment;
 * turned away, one hears it earlier, and the phase between them (analog.h) goes round about once for every 17 degrees of
 * turning. So one phase alone fits a whole row of directions, and the phase that the receivers and cables add is not known
 * either. But over a turn of the head only one direction explains them all.
 *
 * It is kept as a belief: how likely each direction is, together with the unknown first phase and with how fast the phase goes
 * round (the antennas' distance, and less of it the steeper the drone lies below). Every look multiplies it with how well
 * it fits, and time blurs it, as the pilot walks. Its peak is the direction, its width the error. Reflections bend single phases
 * but not a whole row of them. A second number says how well the looks were foretold, so that a wave without a direction
 * (reflections only, a wall between) gives no answer rather than a wrong one.
 *
 * Which side is which: A3 is the right antenna (covered by hand, Analog FPV's README), and the samples' spectrum is not mirrored, as the sync
 * pulses are the lowest frequency there (recording of 2026-12-24), as they are on the air. So the phase grows to the right.
 *
 * How much turning it takes: the first answer needs WAVE_ROUND sectors. Simulated (2026-12-28, the field of test/aim_wave_test.c, 400 searches
 * each) with the head going 45 degrees to each side and back in 5 s, for 24 s, the drone some 10 m away and within 60 degrees of the middle, the
 * direct wave 10 / 3 / 0 / -3 dB over all reflections: an answer in 400 / 400 / 385 / 235, half of them after 7 / 9 / 9 / 13 s, 9 of 10 after
 * 8 / 10 / 16 / 20 s; 9 of 10 within 14 degrees, over 25 off 0 / 0 / 2 / 7. With 30 degrees to each side in 340 at 10 dB and 284 at 3 dB. With
 * nothing but reflections there is an answer in 18 to 45 of 400, by how far the head is turned, and it may point anywhere.
 *
 * On goggles: two searches in the open (2026-12-28, the drone heard with -70 and -80 dB) had their first answer after 48 and 52 s, when it still
 * had to be a clear one. From the same logs the two steps have it after 11 and 21 s, 27 and 15 degrees from the way walked in the end; and with the
 * page opened at any other of their first 45 seconds, half of the times within 12 and 19 s instead of 26 and 33.
 *
 * Headings as in aim.h. No system calls, for the host test. */
#ifndef FINDER_AIM_WAVE_H
#define FINDER_AIM_WAVE_H

#include "aim.h"

#define WAVE_DIRS 180           /* of 2 degrees */
#define WAVE_SIZES 9            /* the phase's way in a quarter turn: 11 to 25 rad */
#define WAVE_FIRST 11.0f
#define WAVE_STEP 1.75f
#define WAVE_ZEROS 16           /* the phase straight ahead, a sixteenth of the circle each */
#define WAVE_SIZE 21.5f         /* 17.5 cm at 5.8 GHz: what is less than that is taken for a drone below */
#define WAVE_TAB 256
#define WAVE_SAYS 0.5f          /* what a look says, exp(this * cos(off)): little, as looks in a row hear the same reflections */
#define WAVE_STILL 0.25f        /* .. and one without turning, of that */
#define WAVE_DRIFT 4.0f         /* the direction wanders, degrees in a second */
#define WAVE_LEAK 0.1f          /* a second: size and first phase to their neighbours */
#define WAVE_FLOOR 0.02f        /* a second: back to all directions, so that it finds out of a wrong one */
#define WAVE_NEAR 5             /* the peak: so many directions to each side, 10 degrees */
#define WAVE_FEW 0.15f          /* antennas less alike than this hear noise */
#define WAVE_OLD_MS 60000       /* a sector looked at longer ago does not count as turned */
#define WAVE_ROUND 5            /* so many sectors turned, 75 degrees, before the first answer .. */
#define WAVE_SURE 0.7f          /* .. and sure at least, .. */
#define WAVE_ABOUT 0.31f        /* .. and fits, .. */
#define WAVE_ABOUT_MS 4000      /* .. for so long: about this way */
#define WAVE_CLEAR_MS 600       /* clear: more of both, for so long */
#define WAVE_GAP_MS 500         /* longer than this without a look does not count */
#define WAVE_WIDE 12.0f         /* the error, in degrees, while it is not clear: the widest frame */

/* b: which way the line from the left to the right antenna points: north, east, up, of the headings' own zero. re, im: the right
 * antenna against the left, a unit vector. db: the two antennas' level */
typedef struct { int64_t ms; float b[3], yaw, re, im, db; } wave_look_t;
typedef struct { double re, im, db, yaw, b[3]; float yaw0; int n; int64_t ms; } wave_sum_t;
typedef struct {
    float p[WAVE_DIRS][WAVE_SIZES][WAVE_ZEROS];
    int64_t ms, at[AIM_SECTORS];        /* the last look, in all and in each sector of 15 degrees (+ 1: 0 is never) */
    int64_t asked;                      /* .. and what the last one was when wave_dir() was asked before */
    float level, fits;                  /* looks' mean level; how well they were foretold: 1 always, 0 by chance */
    int looks, good[2], on, clear;      /* good: for how long, ms, about and clear */
} wave_t;
/* ok: there is an answer; clear: a good one, not only about; sure: how much of the belief is within 10 degrees of dir; way: how far it is to
 * the first answer, 0 .. 1 */
typedef struct { int ok, clear; float dir, err, sure, fits; int turned; float way; } wave_dir_t;

/* What comes 50 times a second makes one look for each degree the head turns, or each quarter of a second without. re, im:
 * as long as the two antennas are alike. 1: *o is a look; *still: without turning */
static inline int wave_gather(wave_sum_t *s, int64_t ms, float yaw, const float b[3], float re, float im, float db, wave_look_t *o, int *still)
{
    if (s->n && ms - s->ms > 1000) s->n = 0;            /* a gap */
    if (!s->n) *s = (wave_sum_t){ .yaw0 = yaw, .ms = ms };
    s->re += re; s->im += im; s->db += db; s->yaw += aim_turn(yaw - s->yaw0); s->n++;
    for (int i = 0; i < 3; i++) s->b[i] += b[i];
    *still = fabsf(aim_turn(yaw - s->yaw0)) < 1;
    if (*still && ms - s->ms < 240) return 0;
    const double alike = hypot(s->re, s->im);
    const int n = s->n;
    s->n = 0;
    if (!isfinite(alike) || alike < WAVE_FEW * n) return 0;
    *o = (wave_look_t){ ms, { 0 }, aim_turn(s->yaw0 + (float)(s->yaw / n)), (float)(s->re / alike), (float)(s->im / alike), (float)(s->db / n) };
    for (int i = 0; i < 3; i++) o->b[i] = (float)(s->b[i] / n);
    return isfinite(o->yaw) && isfinite(o->db) && isfinite(o->b[0]) && isfinite(o->b[1]) && isfinite(o->b[2]);
}

static inline void wave_reset(wave_t *w)
{
    memset(w, 0, sizeof *w);
    float *p = &w->p[0][0][0];
    for (int i = 0; i < WAVE_DIRS * WAVE_SIZES * WAVE_ZEROS; i++) p[i] = 1.0f / (WAVE_DIRS * WAVE_SIZES * WAVE_ZEROS);
}

/* The upward part of the phase's way, for a drone below */
static inline float wave_deep(float size) { return size < WAVE_SIZE ? -sqrtf(WAVE_SIZE * WAVE_SIZE - size * size) : 0; }

/* Time blurs the belief; s: up to WAVE_PASS */
#define WAVE_PASS 0.15f
static inline void wave_pass(wave_t *w, float s)
{
    enum { ROW = WAVE_SIZES * WAVE_ZEROS };
    static float t[WAVE_DIRS][WAVE_SIZES][WAVE_ZEROS];
    const float bin = 360.0f / WAVE_DIRS;
    const float a = WAVE_DRIFT * WAVE_DRIFT * s / (2 * bin * bin), l = WAVE_LEAK * s, f = WAVE_FLOOR * s;
    const float each = f / (WAVE_DIRS * ROW);
    for (int d = 0; d < WAVE_DIRS; d++) {
        const float *at = &w->p[d][0][0], *le = &w->p[(d + WAVE_DIRS - 1) % WAVE_DIRS][0][0], *ri = &w->p[(d + 1) % WAVE_DIRS][0][0];
        float *to = &t[d][0][0];
        for (int i = 0; i < ROW; i++) to[i] = ((1 - 2 * a) * at[i] + a * (le[i] + ri[i])) * (1 - f) + each;
    }
    for (int d = 0; d < WAVE_DIRS; d++) for (int k = 0; k < WAVE_SIZES; k++) {
        const float *at = t[d][k], *up = t[d][k < WAVE_SIZES - 1 ? k + 1 : k], *dn = t[d][k ? k - 1 : k];
        for (int z = 0; z < WAVE_ZEROS; z++)
            w->p[d][k][z] = (1 - 4 * l) * at[z] + l * (up[z] + dn[z] + at[(z + 1) % WAVE_ZEROS] + at[(z + WAVE_ZEROS - 1) % WAVE_ZEROS]);
    }
}

static inline void wave_look(wave_t *w, const wave_look_t *l, int still)
{
    enum { STRONG = 8 };                /* tables of what a look says, in eighths of WAVE_SAYS */
    static float tab[STRONG + 1][WAVE_TAB][WAVE_ZEROS], way[WAVE_DIRS][2];
    static int built;
    if (!built) {
        for (int s = 0; s <= STRONG; s++) {
            float one[WAVE_TAB], mean = 0;
            for (int i = 0; i < WAVE_TAB; i++) mean += (one[i] = expf(WAVE_SAYS * (float)s / STRONG * cosf((float)i * 2 * 3.14159265f / WAVE_TAB))) / WAVE_TAB;
            for (int i = 0; i < WAVE_TAB; i++) for (int z = 0; z < WAVE_ZEROS; z++) tab[s][i][z] = one[(i - z * WAVE_TAB / WAVE_ZEROS) & (WAVE_TAB - 1)] / mean;
        }
        for (int d = 0; d < WAVE_DIRS; d++) { const float t = ((float)d * 360 / WAVE_DIRS - 180) * AIM_RAD; way[d][0] = cosf(t); way[d][1] = sinf(t); }
        built = 1;
    }
    w->level = w->looks ? w->level + 0.05f * (l->db - w->level) : l->db;
    /* where the direct wave fades the reflections are what is left; a deep fade says nothing and does not count as looked at */
    const float weak = w->level - l->db, says = (still ? WAVE_STILL : 1) * (weak > 0 ? powf(10, -weak / 20) : 1);
    const int s = (int)lrintf(says * STRONG);
    if (s <= 0) return;
    const float gone = w->looks ? (float)(l->ms - w->ms) * 0.001f : 0;
    w->looks++;
    w->ms = l->ms;
    w->at[aim_sector(l->yaw)] = l->ms + 1;
    for (float left = fminf(gone, 20); left > 0; left -= WAVE_PASS) wave_pass(w, fminf(left, WAVE_PASS));

    const float unit = WAVE_TAB / (2 * 3.14159265f), phase = atan2f(l->im, l->re) * unit;
    float sum = 0;
    for (int d = 0; d < WAVE_DIRS; d++) {
        const float x = (way[d][0] * l->b[0] + way[d][1] * l->b[1]) * unit;
        for (int k = 0; k < WAVE_SIZES; k++) {
            const float size = WAVE_FIRST + WAVE_STEP * (float)k;
            const float *t = tab[s][(int)lrintf(phase - size * x - wave_deep(size) * l->b[2] * unit) & (WAVE_TAB - 1)];
            float *p = w->p[d][k], part = 0;
            for (int z = 0; z < WAVE_ZEROS; z++) { p[z] *= t[z]; part += p[z]; }
            sum += part;
        }
    }
    if (!(sum > 0) || !isfinite(sum)) { const int looks = w->looks; wave_reset(w); w->looks = looks; w->ms = l->ms; w->level = l->db; return; }
    float *p = &w->p[0][0][0];
    const float one = 1 / sum;
    for (int i = 0; i < WAVE_DIRS * WAVE_SIZES * WAVE_ZEROS; i++) p[i] *= one;
    /* sum: this look's likelihood before it was known, over chance; as the mean cosine it stands for */
    const float k = WAVE_SAYS * (float)s / STRONG;
    w->fits += (says > 1 ? 1 : says) / 60 * ((logf(sum) + k * k / 4) / k - w->fits);
}

/* A step is there after `need` ms that were good, those that were not taken off, and until it is much worse. ms: how long it has been good.
 * Lost for a moment it is back in half the time: until then the page shows where it was, and the looks may know better by now */
static inline int wave_step(int there, int *ms, int good, int step, int need)
{
    *ms = there && !good ? need / 2 : *ms + (good ? step : -step);
    if (*ms < 0) *ms = 0;
    return there ? good : *ms >= need;
}

/* What it says at `now`, asked several times a second. In two steps: where reflections are as strong as the direct wave, the looks agree on
 * one way long before they are foretold well, and a pilot who sees about where to go walks, which helps more than turning */
static inline wave_dir_t wave_dir(wave_t *w, int64_t now)
{
    enum { N = WAVE_NEAR, ROW = WAVE_SIZES * WAVE_ZEROS };
    wave_dir_t o = { .fits = w->fits };
    float m[WAVE_DIRS];
    for (int s = 0; s < AIM_SECTORS; s++) o.turned += w->at[s] && now - w->at[s] < WAVE_OLD_MS;
    if (!w->looks) return o;
    for (int d = 0; d < WAVE_DIRS; d++) { const float *p = &w->p[d][0][0]; m[d] = 0; for (int i = 0; i < ROW; i++) m[d] += p[i]; }
    int at = 0;
    for (int d = 0; d < WAVE_DIRS; d++) {
        float s = 0;
        for (int i = -N; i <= N; i++) s += m[(d + i + WAVE_DIRS) % WAVE_DIRS];
        if (s > o.sure) { o.sure = s; at = d; }
    }
    float c = 0, v = 0;
    for (int again = 0; again < 3; again++) {           /* its middle where the weight is */
        c = o.sure = 0;
        for (int i = -N; i <= N; i++) { const float p = m[(at + i + WAVE_DIRS) % WAVE_DIRS]; c += (float)i * p; o.sure += p; }
        c /= o.sure;
        if (again == 2 || fabsf(c) < 0.5f) break;
        at = (at + (int)lrintf(c) + WAVE_DIRS) % WAVE_DIRS;
    }
    for (int i = -N; i <= N; i++) v += ((float)i - c) * ((float)i - c) * m[(at + i + WAVE_DIRS) % WAVE_DIRS];
    o.dir = aim_turn(((float)at + c) * 360 / WAVE_DIRS - 180);
    o.err = sqrtf(v / o.sure) * 360 / WAVE_DIRS;
    if (now - w->ms >= 3000) { w->on = w->clear = w->good[0] = w->good[1] = 0; o.err = WAVE_WIDE; return o; }      /* heard again, it begins anew */
    /* clear: before 150 degrees of turning a second row of directions may still fit nearly as well */
    const int enough = o.turned >= WAVE_ROUND, early = o.turned < 2 * WAVE_ROUND;
    const int clear = w->clear ? o.sure > 0.5f && o.fits > 0.32f : enough && o.sure > (early ? 0.85f : 0.7f) && o.fits > (early ? 0.55f : 0.42f);
    const int about = w->on ? o.sure > 0.5f && o.fits > 0.23f : enough && o.sure > WAVE_SURE && o.fits > WAVE_ABOUT;
    /* by the looks' own time: the page is asked less often than it wants to be, and without looks nothing is learned */
    const int64_t gone = w->ms - w->asked;
    const int step = (int)(gone < 0 ? 0 : gone > WAVE_GAP_MS ? WAVE_GAP_MS : gone);
    w->asked = w->ms;
    w->clear = wave_step(w->clear, &w->good[1], clear, step, WAVE_CLEAR_MS);
    w->on = wave_step(w->on, &w->good[0], about, step, WAVE_ABOUT_MS) || w->clear;
    o.ok = w->on;
    o.clear = w->clear;
    if (!o.clear) o.err = WAVE_WIDE;
    /* for the page's bar: first what is still to come, then how long it has been good; full is the direction itself */
    const float part = fminf(1, fminf((float)o.turned / WAVE_ROUND, fminf(o.sure / WAVE_SURE, o.fits / WAVE_ABOUT)));
    o.way = o.ok ? 1 : fmaxf(0, 0.6f * part + 0.35f * (float)w->good[0] / WAVE_ABOUT_MS);
    return o;
}
#endif
