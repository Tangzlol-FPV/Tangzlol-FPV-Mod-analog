// SPDX-License-Identifier: AGPL-3.0-or-later
/* The direction from the headset's two outer antennas (aim_wave.h) in a made-up field: the drone's own wave and 24 reflections
 * of it, antennas that are not alike, a head in the way, a pilot who turns round once, or turns only the head to and fro, and then walks
 * to the frame. The whole of the page's logic (aim_find_look), five times a second. Its own random numbers: the same everywhere. */
#include <complex.h>
#include <stdio.h>
#include <stdlib.h>
#include "../aim_wave.h"

static int fails;
#define CHECK(c) do { if (!(c)) { fails++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)
#define PI 3.14159265358979

static uint64_t rs;
static double u(void)
{
    rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17;
    return ((double)(rs >> 12) + 0.5) / 4503599627370496.0;
}
static double g(void) { return sqrt(-2 * log(u())) * cos(2 * PI * u()); }

enum { PATHS = 24 };
typedef struct {
    double x, y, apart, wave, shade, sway[6], at[4], odd[4][3], az[PATHS], el[PATHS];
    double complex path[PATHS];
    int direct, top;            /* top: the strongest reflection */
} field_t;

/* k: the drone's own wave over the reflections together, dB at 10 m */
static void field(field_t *f, double k, double dist)
{
    memset(f, 0, sizeof *f);
    const double a = 2 * PI * u();
    double sum = 0;
    f->direct = k > -50;
    dist *= 0.7 + 0.6 * u();
    f->x = dist * sin(a); f->y = dist * cos(a);
    f->apart = 0.14 + 0.06 * u(); f->wave = 299.79 / (5650 + 300 * u()); f->shade = 6 + 6 * u();
    for (int i = 0; i < PATHS; i++) { f->az[i] = 2 * PI * u(); f->el[i] = asin(1.4 * u() - 0.7); f->path[i] = g() + I * g(); sum += creal(f->path[i] * conj(f->path[i])); }
    for (int i = 0; i < PATHS; i++) { f->path[i] *= sqrt(pow(10, -(f->direct ? k : 0) / 10) / sum); if (cabs(f->path[i]) > cabs(f->path[f->top])) f->top = i; }
    for (int i = 0; i < 6; i++) f->sway[i] = 2 * PI * u();
    for (int i = 0; i < 4; i++) { f->at[i] = 2 * PI * u(); for (int j = 0; j < 3; j++) f->odd[i][j] = 2 * PI * u(); }
}
/* What antenna i hears of a wave that comes from `rel` right of where the head points */
static double complex antenna(const field_t *f, int i, double rel)
{
    double dark = (fabs(remainder(rel - (i == 2 ? -0.6 : i == 3 ? 0.6 : 0), 2 * PI)) - 1.3) / 1.4;
    dark = dark < 0 ? 0 : dark > 1 ? 1 : dark;
    const double db = -f->shade * dark * dark * (3 - 2 * dark) + cos(2 * rel + f->odd[i][0]);
    return pow(10, db / 20) * cexp(I * 0.6 * (sin(rel + f->odd[i][1]) + sin(2 * rel + f->odd[i][2])));
}
static void hear(const field_t *f, double x, double y, double yaw, double roll, double complex h[4])
{
    static const double SIDE[4] = { -0.02, 0.02, -0.5, 0.5 };
    const double r0 = sqrt((f->x - x) * (f->x - x) + (f->y - y) * (f->y - y) + 1.6 * 1.6);
    for (int i = 0; i < 4; i++) {
        const double s = i < 2 ? SIDE[i] : SIDE[i] * f->apart, ax = x + 0.12 * sin(yaw) + s * cos(roll) * cos(yaw), ay = y + 0.12 * cos(yaw) - s * cos(roll) * sin(yaw), az = -s * sin(roll);
        const double dx = f->x - ax, dy = f->y - ay, dz = -1.6 - az, r = sqrt(dx * dx + dy * dy + dz * dz);
        h[i] = f->direct ? 10 / r * antenna(f, i, atan2(dx, dy) - yaw) * cexp(-I * 2 * PI / f->wave * (r - r0)) : 0;
        for (int j = 0; j < PATHS; j++) h[i] += f->path[j] * antenna(f, i, f->az[j] - yaw) * cexp(I * 2 * PI / f->wave * (cos(f->el[j]) * (ax * sin(f->az[j]) + ay * cos(f->az[j])) + az * sin(f->el[j])));
        h[i] *= cexp(I * f->at[i]);
    }
}

/* n .. shown: at the end of the turn, walking, beside it; off: over 20 degrees; clear: searches that got so far */
typedef struct { int never, first_off, clear, n[3], off[3], shown[3]; double after; } result_t;

/* `walk`: goes on for 50 s after the turn begins; level: what the level says counts, too; swing: not round, but the head so many
 * degrees to each side of where it was, there and back in 5 s, for 24 s at most, the drone within 60 degrees of there */
static result_t searches(int many, double k, double dist, int walk, int level, double swing)
{
    static wave_t w;
    static aim_find_t a;
    result_t o = { 0 };
    for (int t = 0; t < many; t++) {
        field_t f;
        rs = 88172645463325252ull + (uint64_t)t * 7919;
        for (int i = 0; i < 20; i++) u();
        field(&f, k, dist);
        wave_reset(&w);
        memset(&a, 0, sizeof a);
        wave_sum_t sum = { 0 };
        double turn = swing > 0 ? 24 : 12 + 8 * u();
        const double from = swing > 0 ? atan2(f.x, f.y) + (u() - 0.5) * 2 * PI / 3 : 2 * PI * u();
        double x = 0, y = 0, yaw = from;
        int have = 0, clear = 0;
        for (int i = 0; i < 2500; i++) {
            const double s = i / 50.0, px = x + 0.04 * sin(1.7 * s + f.sway[0]) + 0.03 * sin(0.6 * s + f.sway[1]), py = y + 0.04 * sin(1.5 * s + f.sway[2]) + 0.03 * sin(0.7 * s + f.sway[3]);
            const double truth = f.direct ? atan2(f.x - px, f.y - py) : f.az[f.top];
            const int part = s < turn ? 0 : hypot(f.x - x, f.y - y) > 1.5 ? 1 : 2;
            if (!part && swing > 0) yaw = from + swing * AIM_RAD * sin(2 * PI * s / 5);
            else if (!part) yaw = from + 2 * PI * s / turn + 0.12 * sin(1.3 * s + f.sway[4]);
            else if (!have || !walk) break;
            else {                              /* he looks at the frame, and round it, and walks */
                const double want = a.dir * AIM_RAD + (part == 1 ? 0.22 : 0.5) * sin(2 * PI * s / 3.5 + f.sway[4]), e = remainder(want - yaw, 2 * PI);
                yaw += e > 0.036 ? 0.036 : e < -0.036 ? -0.036 : e;
                if (part == 1 && s > turn + 3) { const double to = truth + 0.35 * sin(0.35 * s + f.sway[5]); x += 0.02 * sin(to); y += 0.02 * cos(to); }
            }
            const double roll = 0.09 * sin(0.9 * s + f.sway[5]);
            double complex h[4];
            hear(&f, px, py, yaw, roll, h);
            const double complex c = h[3] * conj(h[2]);
            const float b[3] = { (float)(-cos(roll) * sin(yaw)), (float)(cos(roll) * cos(yaw)), (float)-sin(roll) };
            wave_look_t l;
            int still;
            if (wave_gather(&sum, i * 20, (float)(yaw / AIM_RAD), b, (float)(creal(c) / cabs(c)), (float)(cimag(c) / cabs(c)), (float)(20 * log10(cabs(c)) / 2), &l, &still)) wave_look(&w, &l, still);
            if (i % 10 != 9) continue;
            double db = 0;
            for (int q = 0; q < 4; q++) db += 20 * log10(cabs(h[q])) / 4;
            const wave_dir_t d = wave_dir(&w, i * 20);
            CHECK(d.ok ? d.way == 1 : d.way >= 0 && d.way < 1);         /* the page's bar is full when there is a direction, not before */
            CHECK(d.clear ? d.ok && d.err < WAVE_WIDE : !d.ok || d.err == WAVE_WIDE);
            clear |= d.clear;
            const aim_dir_t fine = { .ok = d.ok, .dir = d.dir, .err = d.err };
            aim_find_look(&a, 1000 + i * 20, 1, (float)(yaw / AIM_RAD), (float)lrint(level ? -50 + db : -50), 2, 1, &fine);
            const double off = fabs(aim_turn((float)(a.dir - truth / AIM_RAD)));
            if (a.state == AIM_LIVE && !have) { have = 1; o.first_off += off > 20; o.after += s / many; if (swing > 0) turn = s; }
            if ((part || s > turn - 1) && (part != 1 || s > turn + 3)) { o.n[part]++; o.shown[part] += a.state == AIM_LIVE; o.off[part] += a.state == AIM_LIVE && off > 20; }
        }
        o.never += !have;
        o.clear += clear;
    }
    printf("%+4.0f dB, %2.0f m%s%s: none in %d of %d, the first one after %.1f s, off in %d, clear in %d;", k, dist, level ? "" : ", the antennas alone", swing > 0 ? ", the head only" : "", o.never, many, o.after, o.first_off, o.clear);
    for (int i = 0; i < 3; i++) if (o.n[i]) printf("  %s shown %d %%, off %.1f %%", i == 0 ? "turned" : i == 1 ? "walking" : "beside it", 100 * o.shown[i] / o.n[i], o.shown[i] ? 100.0 * o.off[i] / o.shown[i] : 0);
    printf("\n");
    return o;
}

/* Looks out of thin air, a plain wave: the direction, the error and the numbers it needs */
static void feed(wave_t *w, wave_sum_t *s, int64_t *ms, double *yaw, double to, double speed, double drone, double first)
{
    while (fabs(to - *yaw) > 1e-9) {
        const double left = to - *yaw, step = speed / 50;
        *yaw += fabs(left) < step ? left : left < 0 ? -step : step;
        const double a = *yaw * AIM_RAD, p = 21.5 * sin(drone * AIM_RAD - a) + first;
        const float b[3] = { (float)-sin(a), (float)cos(a), 0 };
        wave_look_t l;
        int still;
        if (wave_gather(s, *ms += 20, (float)*yaw, b, (float)cos(p), (float)sin(p), -50, &l, &still)) wave_look(w, &l, still);
    }
}

static void plain(void)
{
    static wave_t w;
    for (int drone = -180; drone < 180; drone += 40) {
        wave_sum_t s = { 0 };
        int64_t ms = 5000;
        double yaw = 0;
        wave_reset(&w);
        wave_dir_t d = wave_dir(&w, ms);
        CHECK(!d.ok && d.turned == 0 && d.way < 0.1f);
        int ok = 0;
        for (int to = 5; to <= 180; to += 5) {
            feed(&w, &s, &ms, &yaw, to, 30, drone, drone * 0.1);
            d = wave_dir(&w, ms);
            CHECK(!d.ok || to > 60);                                    /* so little turned: other directions fit as well */
            CHECK(d.way > 0 && d.way <= 1 && d.way <= (float)d.turned / WAVE_ROUND && (d.ok ? ok || d.way == 1 : d.way < 1));
            ok = d.ok;
        }
        CHECK(ok);
        feed(&w, &s, &ms, &yaw, 360, 30, drone, drone * 0.1);
        d = wave_dir(&w, ms);
        CHECK(d.way == 1 && d.clear);
        CHECK(d.ok && fabsf(aim_turn(d.dir - (float)drone)) < 2 && d.err < 5 && d.sure > 0.9f && d.fits > 0.7f && d.turned == AIM_SECTORS);
        CHECK(wave_dir(&w, ms + 2900).ok);
        d = wave_dir(&w, ms + 3100);
        CHECK(!d.ok && d.way == 0);                                     /* nothing comes any more */
        const wave_look_t faded = { .ms = ms + 2900, .b = { 0, 1, 0 }, .yaw = 0, .re = 1, .db = -110 };
        wave_look(&w, &faded, 0);
        CHECK(!wave_dir(&w, ms + 3100).ok);                             /* and a look that says nothing does not make it last */
        /* the drone is somewhere else, or another one: it finds out of the old direction */
        for (int to = 365; to <= 1080; to += 5) { feed(&w, &s, &ms, &yaw, to, 30, drone + 90, 1); d = wave_dir(&w, ms); }
        CHECK(d.ok && fabsf(aim_turn(d.dir - (float)drone - 90)) < 4);
    }
}

/* The page asks on for so long, a look each time */
static wave_dir_t goes(wave_t *w, int ms, int each)
{
    wave_dir_t d = { 0 };
    for (int t = 0; t < ms; t += each) {
        w->ms += each;
        for (int s = 0; s < AIM_SECTORS; s++) if (w->at[s]) w->at[s] = w->ms;
        d = wave_dir(w, w->ms);
    }
    return d;
}

/* Two steps: about this way, after four good seconds, while reflections still spoil how well the looks are foretold; and clear, after 0.6
 * better ones. What was not good is taken off. Either stays until it is much worse, and what was lost for a moment is back in half the time */
static void steps(void)
{
    static wave_t w;
    wave_reset(&w);
    memset(w.p, 0, sizeof w.p);
    w.looks = 50; w.ms = 9000;
    for (int s = 0; s < WAVE_ROUND; s++) w.at[s] = 9000;
#define BELIEF(sure, says) (w.p[130][4][3] = (sure), w.p[20][4][3] = w.p[60][4][3] = (1 - (sure)) / 2, w.fits = (says))
    wave_dir_t d;
    BELIEF(1, 0.30f); d = goes(&w, 6000, 200); CHECK(!d.ok && !d.clear && d.way > 0.5f && d.way < 1);
    BELIEF(0.69f, 0.5f); d = goes(&w, 6000, 200); CHECK(!d.ok && d.way > 0.5f && d.way < 1);
    for (int each = 100; each <= 400; each += 100) {                                    /* however slow the page is, and its bar goes on all the while */
        BELIEF(0.72f, 0.32f);
        for (int t = each; t < 4000; t += each) { const float was = d.way; d = goes(&w, each, each); CHECK(!d.ok && d.way > was && d.way < 1); }
        d = goes(&w, each, each); CHECK(d.ok && !d.clear && d.err == WAVE_WIDE && d.way == 1 && fabsf(d.dir - 80) < 0.1f);
        BELIEF(0.51f, 0.24f); d = goes(&w, 6000, each); CHECK(d.ok && !d.clear);
        BELIEF(1, 0.22f); d = goes(&w, each, each); CHECK(!d.ok && d.way < 0.7f);       /* gone for a moment: the page still shows where it was */
        int t = 0;
        for (BELIEF(0.72f, 0.32f); !(d = goes(&w, each, each)).ok && t < 9000; t += each) { }
        CHECK(t < 2000 && t + each >= 2000 && !d.clear);
        BELIEF(1, 0.22f); d = goes(&w, 4000, each); CHECK(!d.ok && d.way < 0.5f);       /* gone for long: all of it again */
    }
    BELIEF(0.72f, 0.32f); CHECK(!goes(&w, 3800, 200).ok);
    BELIEF(0.72f, 0.30f); CHECK(!goes(&w, 200, 200).ok);
    BELIEF(0.72f, 0.32f); CHECK(!goes(&w, 200, 200).ok && goes(&w, 200, 200).ok);
    BELIEF(0.49f, 0.32f); CHECK(!goes(&w, 4000, 200).ok);
    /* without looks nothing is learned: that time does not count, but for half a second, and after three seconds all begins anew */
    BELIEF(0.72f, 0.32f); CHECK(!goes(&w, 3000, 200).ok);
    for (int i = 1; i < 30; i++) CHECK(!wave_dir(&w, w.ms + i * 100).ok);
    CHECK(!goes(&w, 2800, 2800).ok && !goes(&w, 400, 200).ok && goes(&w, 200, 200).ok);
    d = wave_dir(&w, w.ms + 3000); CHECK(!d.ok && !d.clear && d.way == 0);
    BELIEF(0.51f, 0.24f); CHECK(!goes(&w, 1000, 200).ok);
    BELIEF(0.72f, 0.32f); CHECK(!goes(&w, 3800, 200).ok && goes(&w, 200, 200).ok);

    BELIEF(1, 0.54f); d = goes(&w, 4000, 200); CHECK(d.ok && !d.clear && d.err == WAVE_WIDE);
    BELIEF(1, 0.56f); CHECK(!goes(&w, 400, 200).clear);
    BELIEF(1, 0.54f); CHECK(!goes(&w, 200, 200).clear);
    BELIEF(1, 0.56f); CHECK(!goes(&w, 200, 200).clear);
    d = goes(&w, 200, 200); CHECK(d.ok && d.clear && d.err < 1);
    BELIEF(0.51f, 0.33f); d = goes(&w, 4000, 200); CHECK(d.ok && d.clear);
    BELIEF(1, 0.31f); d = goes(&w, 200, 200); CHECK(d.ok && !d.clear && d.err == WAVE_WIDE);     /* and back to about */
    BELIEF(1, 0.56f); CHECK(!goes(&w, 200, 200).clear && goes(&w, 200, 200).clear);
    BELIEF(1, 0.31f); CHECK(!goes(&w, 1000, 200).clear);
    BELIEF(0.84f, 0.6f); d = goes(&w, 4000, 200); CHECK(d.ok && !d.clear);
    for (int s = 0; s < 2 * WAVE_ROUND; s++) w.at[s] = w.ms;                            /* more turned: less will do */
    BELIEF(1, 0.41f); d = goes(&w, 4000, 200); CHECK(d.ok && !d.clear);
    BELIEF(0.72f, 0.43f); d = goes(&w, 600, 200); CHECK(d.ok && d.clear);
    d = wave_dir(&w, w.ms + 3000); CHECK(!d.ok && !d.clear);
    BELIEF(0.72f, 0.43f); CHECK(!goes(&w, 400, 200).ok);
    d = goes(&w, 200, 200); CHECK(d.ok && d.clear);                                     /* a clear one need not be about first */
#undef BELIEF
}

static void odd(void)
{
    static wave_t w;
    wave_sum_t s = { 0 };
    wave_look_t l;
    int still = 0;
    const float b[3] = { 0, 1, 0 }, bad[] = { NAN, INFINITY, -INFINITY };
    /* a look for each degree, or each quarter of a second; none of noise, nor of odd numbers */
    int64_t ms = 0;
    int n = 0;
    for (int i = 0; i < 100; i++) n += wave_gather(&s, ms += 20, 0, b, 1, 0, -50, &l, &still);
    CHECK(n >= 7 && n <= 9 && still && l.re == 1 && l.im == 0 && l.yaw == 0);
    s.n = 0; n = 0;
    for (int i = 0; i < 100; i++) n += wave_gather(&s, ms += 20, (float)i, b, 0, 1, -50, &l, &still);
    CHECK(n >= 48 && n <= 100 && !still && l.im == 1);
    s.n = 0; n = 0;
    for (int i = 0; i < 100; i++) n += wave_gather(&s, ms += 20, 0, b, 0.1f, 0, -50, &l, &still);
    CHECK(!n);
    for (int i = 0; i < 3; i++) for (int j = 0; j < 5; j++) {
        s.n = 0; n = 0;
        const float bb[3] = { 0, j == 4 ? bad[i] : 1, 0 };
        for (int q = 0; q < 50; q++) n += wave_gather(&s, ms += 20, j == 0 ? bad[i] : 0, bb, j == 1 ? bad[i] : 1, j == 2 ? bad[i] : 0, j == 3 ? bad[i] : -50, &l, &still);
        CHECK(!n);
    }
    /* a sector where nothing was heard but a deep fade is not one that was looked at */
    wave_reset(&w);
    wave_look(&w, &(wave_look_t){ .ms = 100, .b = { 0, 1, 0 }, .yaw = 0, .re = 1, .db = -50 }, 0);
    wave_look(&w, &(wave_look_t){ .ms = 200, .b = { 0, 1, 0 }, .yaw = 90, .re = 1, .db = -110 }, 0);
    CHECK(wave_dir(&w, 300).turned == 1);
    wave_look(&w, &(wave_look_t){ .ms = 300, .b = { 0, 1, 0 }, .yaw = 90, .re = 1, .db = -52 }, 0);
    CHECK(wave_dir(&w, 300).turned == 2);
    wave_reset(&w);
    double yaw = 0;
    ms = 1000;
    feed(&w, &s, &ms, &yaw, 400, 30, 77, 0);
    /* an hour later nothing at all, then something; and time that goes backwards */
    const wave_look_t none = { .ms = ms + 3600000, .b = { 0, 1, 0 }, .re = 0, .im = 0, .db = -300 }, late = { .ms = ms + 3600100, .b = { 0, 1, 0 }, .re = 0, .im = 0, .db = -50 };
    const wave_look_t back = { .ms = 5, .b = { 0, 1, 0 }, .re = 1, .db = 100 };
    wave_look(&w, &none, 0);
    wave_look(&w, &late, 0);
    CHECK(w.ms == late.ms);
    wave_look(&w, &back, 1);
    double sum = 0;
    for (int i = 0; i < WAVE_DIRS * WAVE_SIZES * WAVE_ZEROS; i++) { const float p = (&w.p[0][0][0])[i]; CHECK(p >= 0 && p <= 1); sum += p; }
    CHECK(fabs(sum - 1) < 1e-2 && isfinite(w.fits) && isfinite(w.level));
}

int main(void)
{
    plain();
    steps();
    odd();
    result_t r = searches(12, 10, 10, 1, 1, 0);         /* open ground */
    CHECK(!r.never && !r.first_off && r.off[0] == 0 && r.off[1] * 50 <= r.shown[1] && r.off[2] * 20 <= r.shown[2] && r.shown[2] * 10 >= r.n[2] * 9);
    r = searches(12, 3, 10, 1, 1, 0);                   /* many reflections, further off */
    CHECK(r.never <= 1 && r.first_off <= 2 && r.off[1] * 20 <= r.shown[1] && r.off[2] * 20 <= r.shown[2]);
    r = searches(12, -3, 3, 1, 1, 0);                   /* in a room */
    CHECK(r.never <= 1 && r.first_off <= 1 && r.off[1] * 20 <= r.shown[1] && r.off[2] * 20 <= r.shown[2]);
    r = searches(20, -99, 10, 0, 0, 0);                 /* reflections only: nothing, or the strongest of them */
    CHECK(r.never >= 18 && !r.first_off && !r.off[0]);
    r = searches(12, 10, 10, 1, 1, 45);                 /* the head turned 45 degrees to each side is enough */
    CHECK(!r.never && !r.first_off && r.after < 9 && r.off[1] * 50 <= r.shown[1] && r.off[2] * 20 <= r.shown[2] && r.shown[2] * 10 >= r.n[2] * 9);
    r = searches(12, 3, 10, 1, 1, 45);
    CHECK(r.never <= 1 && r.first_off <= 1 && r.after < 12 && r.off[1] * 20 <= r.shown[1] && r.off[2] * 20 <= r.shown[2]);
    r = searches(12, 3, 10, 1, 1, 30);                  /* only 30 degrees: not always */
    CHECK(r.never <= 8 && r.first_off <= 1 && r.off[1] * 20 <= r.shown[1] && r.off[2] * 10 <= r.shown[2]);
    r = searches(12, 0, 10, 1, 1, 45);                  /* reflections as strong as the drone's own wave: about this way, and clear in half of them on the way there */
    CHECK(r.never <= 1 && r.first_off <= 1 && r.clear >= 5 && r.off[1] * 20 <= r.shown[1] && r.off[2] * 10 <= r.shown[2]);
    r = searches(24, -3, 10, 1, 1, 60);                 /* stronger than it: in most */
    CHECK(r.never <= 10 && r.first_off <= 2 && r.clear >= 12 && r.off[1] * 10 <= r.shown[1] && r.off[2] * 10 <= r.shown[2]);
    r = searches(20, -99, 10, 0, 0, 45);
    CHECK(r.never >= 17 && !r.clear);
    if (fails) { printf("%d failed\n", fails); return 1; }
    printf("aim wave: ok\n");
    return 0;
}
