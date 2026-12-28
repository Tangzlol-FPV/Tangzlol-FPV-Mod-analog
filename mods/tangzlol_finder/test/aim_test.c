// SPDX-License-Identifier: AGPL-3.0-or-later
/* The direction page's logic (aim.h) on made-up signals: a level that is weaker behind the pilot, with reflections. */
#include <stdio.h>
#include <stdlib.h>
#include "../aim.h"

static int fails;
#define CHECK(c) do { if (!(c)) { fails++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

static double u(void) { return (rand() + 0.5) / (RAND_MAX + 1.0); }
static double g(void) { return sqrt(-2 * log(u())) * cos(6.283185307 * u()); }

/* Four antennas, each with its own reflections that last a second or 12 degrees; k: the direct wave over them in dB */
typedef struct { double i[4], q[4], yaw; } air_t;
static void air_begin(air_t *a) { for (int n = 0; n < 4; n++) { a->i[n] = g(); a->q[n] = g(); } a->yaw = 0; }
static float air(air_t *a, double yaw, double drone, double depth, double k)
{
    const double r = exp(-0.2 - fabs(yaw - a->yaw) / 12), s = 1 / sqrt(2 * pow(10, k / 10));
    const double los = pow(10, depth * (cos((yaw - drone) * AIM_RAD) - 1) / 40);
    double db = 0;
    a->yaw = yaw;
    for (int n = 0; n < 4; n++) {
        a->i[n] = r * a->i[n] + sqrt(1 - r * r) * g();
        a->q[n] = r * a->q[n] + sqrt(1 - r * r) * g();
        const double x = los + s * a->i[n], q = s * a->q[n];
        db += 10 * log10(x * x + q * q + 1e-6) / 4;
    }
    return (float)lrint(-60 + db);
}

static void angles(void)
{
    CHECK(aim_turn(190) == -170 && aim_turn(-190) == 170 && aim_turn(180) == 180 && aim_turn(-180) == 180 && aim_turn(725) == 5);
    CHECK(aim_sector(-179.9f) == 0 && aim_sector(180) == 0 && aim_sector(179.9f) == AIM_SECTORS - 1 && aim_sector(0) == AIM_SECTORS / 2);
}

/* Turned round once in 12 to 20 s: how often there is an answer, and how good it is */
static void turns(double depth, double k, int least, int most, int most_off)
{
    enum { N = 300 };
    int shown = 0, wrong = 0;
    double sum = 0;
    for (int n = 0; n < N; n++) {
        aim_t a = { 0 };
        air_t w;
        srand(7919 * n + 1);
        air_begin(&w);
        const double drone = 360 * u() - 180, from = 360 * u(), secs = 12 + 8 * u();
        for (int i = 0; i <= secs * 5; i++) { const double y = from + 360 * i / (secs * 5); aim_add(&a, i * 200, (float)y, air(&w, y, drone, depth, k)); }
        const aim_dir_t d = aim_fit(&a, (int64_t)(secs * 1000), 0);
        if (!d.ok) continue;
        const double off = fabs(aim_turn((float)(d.dir - drone)));
        shown++; wrong += off > 45; sum += off;
    }
    printf("depth %2.0f dB, direct wave %+2.0f dB: shown %3d %%, mean error %3.0f deg, over 45 deg %d of %d\n", depth, k, 100 * shown / N, shown ? sum / shown : 0, wrong, shown);
    CHECK(100 * shown / N >= least && 100 * shown / N <= most);
    CHECK(!shown || (sum / shown <= most_off && wrong * 100 <= 8 * shown + 100));
}

static void needs_a_turn(void)
{
    aim_t a = { 0 };
    for (int i = 0; i < 600; i++) aim_add(&a, i * 200, 60 * sinf(i * 0.1f), -60 + 6 * cosf((60 * sinf(i * 0.1f) - 100) * AIM_RAD));
    aim_dir_t d = aim_fit(&a, 120000, 0);
    CHECK(!d.ok && d.seen >= 8 && d.seen < AIM_SEEN);
    aim_clear(&a);
    CHECK(aim_fit(&a, 0, 0).seen == 0);
    /* a clean wave: the direction to a few degrees, on both sides of the seam at 180; old looks do not count */
    for (int drone = -180; drone < 180; drone += 45) {
        aim_clear(&a);
        for (int i = 0; i < 72; i++) aim_add(&a, i * 200, (float)(i * 5), -60 + 5 * cosf((float)(i * 5 - drone) * AIM_RAD));
        d = aim_fit(&a, 15000, 0);
        CHECK(d.ok && fabsf(aim_turn(d.dir - (float)drone)) < 3 && d.err < 15);
        CHECK(!aim_fit(&a, 15000 + AIM_SPAN_MS + 1000, 0).ok);
    }
    /* standing still for a long time does not push the turn before it out */
    for (int i = 0; i < 400; i++) aim_add(&a, 15000 + i * 200, 135, -55);
    d = aim_fit(&a, 95000, 0);
    CHECK(d.ok && fabsf(aim_turn(d.dir - 135)) < 10);
}

/* the last direction, Analog FPV's or this mod's own: believed for half an hour, and only when all of it makes sense */
static void kept(void)
{
    const int64_t ms = 5000000;
    const aim_kept_t good = { AIM_MAGIC, AIM_FLIGHT, ms, -178, 40, -50 };
    CHECK(aim_kept_ok(&good, ms) && aim_kept_ok(&good, ms + AIM_KEEP_MS) && !aim_kept_ok(&good, ms + AIM_KEEP_MS + 1) && !aim_kept_ok(&good, ms - 1));
    aim_kept_t k = good; k.magic++; CHECK(!aim_kept_ok(&k, ms));
    k = good; k.from = 3; CHECK(!aim_kept_ok(&k, ms));
    k = good; k.from = 0; CHECK(!aim_kept_ok(&k, ms));
    k = good; k.ms = INT64_MIN; CHECK(!aim_kept_ok(&k, ms));
    const float odd[] = { NAN, INFINITY, -INFINITY, 181, -181 };
    for (int i = 0; i < 5; i++) {
        k = good; k.dir = odd[i]; CHECK(!aim_kept_ok(&k, ms));
        k = good; k.err = odd[i]; CHECK(!aim_kept_ok(&k, ms));
        if (i < 3) { k = good; k.db = odd[i]; CHECK(!aim_kept_ok(&k, ms)); }
    }
}

static void place(void)
{
    aim_place_t p = aim_place(0, 1, 0);
    CHECK(p.x == 960 && p.y == AIM_VIEW_Y && p.half == AIM_FRAME_MIN && !p.side);
    CHECK(aim_place(5, 1, 0).x > 960 && aim_place(-5, 1, 0).x < 960);       /* to the right of ahead: right of the middle */
    for (int e = 0, was = 0; e < 60; e++) {                                 /* the less is known the wider, and never over the card */
        p = aim_place(0, (float)e, 0);
        CHECK(p.half >= was && p.half >= AIM_FRAME_MIN && p.half <= AIM_FRAME_MAX);
        CHECK(p.y - p.half >= 30 && p.y + p.half <= 1080 - 230);
        was = p.half;
    }
    CHECK(aim_place(0, 3, 0).half < AIM_FRAME_MAX / 2 && aim_place(0, 20, 0).half == AIM_FRAME_MAX);
    CHECK(aim_place(40, 3, 0).side == 1 && aim_place(-40, 3, 0).side == -1);
    CHECK(aim_place(-170, 3, 1).side == 1 && aim_place(-160, 3, 1).side == -1);     /* no flutter right behind */
    /* "straight ahead": as well as it is known, and no flutter either */
    CHECK(aim_ahead(3, 1, 0) && !aim_ahead(5, 1, 0) && aim_ahead(-5, 1, 1) && !aim_ahead(-7, 1, 1));
    CHECK(aim_ahead(-9, 10, 0) && !aim_ahead(13, 40, 0));

    /* closer to it and stronger: never slower; never more than three flashes a second */
    for (int o = 0; o < 180; o += 5) {
        CHECK(aim_blink(aim_hot((float)o, 0.5f)) <= aim_blink(aim_hot((float)o + 5, 0.5f)));
        CHECK(aim_blink(aim_hot((float)o, 0.6f)) < aim_blink(aim_hot((float)o, 0.5f)));
        CHECK(fabsf(aim_hot((float)o, 0.3f) - aim_hot((float)-o, 0.3f)) < 1e-6f);
    }
    CHECK(aim_blink(aim_hot(0, 1)) == AIM_FAST_MS && aim_blink(aim_hot(180, 0)) == AIM_SLOW_MS && AIM_FAST_MS * 3 > 1000);
    float ph = 0;
    int on = 0, flips = 0, was = 1;
    for (int i = 0; i < 1000; i++) { const int s = aim_phase(&ph, 10, 500); on += s; flips += s != was; was = s; }
    CHECK(on > 580 && on < 660 && flips >= 38 && flips <= 41);
}

static void finds(void)
{
    aim_find_t a = { 0 };
    aim_find_reset(&a);
    int64_t ms = 1000;
    float yaw = 0;
    /* a direction from the flight is shown at once, and gives way to what is found */
    const aim_kept_t flight = { AIM_MAGIC, AIM_FLIGHT, 500, -90, 30, -50 };
    aim_find_look(&a, ms, 1, yaw, -90, 0, 0, NULL);
    CHECK(a.state == AIM_NONE);
    aim_find_keep(&a, &flight, ms);
    aim_find_look(&a, ms += 200, 1, yaw, -90, 0, 0, NULL);
    CHECK(a.state == AIM_KEPT && a.dir == -90 && a.seen == 0);
    for (int i = 0; i < 100; i++) { yaw += 5; aim_find_look(&a, ms += 200, 1, yaw, -60 + 5 * cosf((yaw - 40) * AIM_RAD), 1, 0, NULL); }
    CHECK(a.state == AIM_LIVE && fabsf(aim_turn(a.dir - 40)) < 5 && a.kept.from == AIM_FINDER && !a.fine_at);
    aim_find_keep(&a, &flight, ms);
    CHECK(a.kept.from == AIM_FINDER);
    /* the battery is empty: whatever way he turns now, the last direction stays */
    for (int i = 0; i < 300; i++) { yaw += 7; aim_find_look(&a, ms += 200, 1, yaw, -92, 0, 0, NULL); }
    CHECK(a.state == AIM_KEPT && fabsf(aim_turn(a.dir - 40)) < 25);
    for (int i = 0; i < 10; i++) aim_find_look(&a, ms += AIM_KEEP_MS / 5, 1, yaw, -92, 0, 0, NULL);
    CHECK(a.state == AIM_NONE && !a.own);
    aim_find_keep(&a, &(aim_kept_t){ AIM_MAGIC, AIM_FLIGHT, ms, 70, 30, -50 }, ms);      /* too old to stand in the way of a later flight's */
    aim_find_look(&a, ms += 200, 1, yaw, -92, 0, 0, NULL);
    CHECK(a.state == AIM_KEPT && a.dir == 70);
    /* the newest wins: what an earlier page found gives way to a flight after it, not the other way round */
    aim_find_reset(&a);
    const aim_kept_t before = { AIM_MAGIC, AIM_FINDER, ms - 60000, 100, 10, -50 }, after = { AIM_MAGIC, AIM_FLIGHT, ms + 1000, -90, 30, -50 };
    aim_find_keep(&a, &before, ms);
    aim_find_look(&a, ms, 1, 0, -92, 0, 0, NULL);
    CHECK(a.state == AIM_KEPT && a.dir == 100);
    aim_find_keep(&a, &after, ms += 2000);
    CHECK(a.kept.from == AIM_FLIGHT);
    aim_find_keep(&a, &before, ms);
    CHECK(a.kept.from == AIM_FLIGHT && !a.own);
    for (int i = 0; i < 40; i++) aim_find_look(&a, ms += 200, 1, 0, -92, 0, 0, NULL);
    CHECK(a.state == AIM_KEPT && fabsf(aim_turn(a.dir + 90)) < 1);
    /* the direction before the picture went says nothing while there is one, nor much closer to the drone than then */
    aim_find_look(&a, ms += 200, 1, 0, -50, 2, 1, NULL);
    CHECK(a.state == AIM_NONE);
    aim_find_look(&a, ms += 200, 1, 0, -50 + AIM_STRONGER, 1, 0, NULL);
    CHECK(a.state == AIM_KEPT);
    aim_find_look(&a, ms += 200, 1, 0, -50 + AIM_STRONGER + 1, 1, 0, NULL);
    CHECK(a.state == AIM_NONE);
    /* what this page found stays, whatever comes later */
    aim_find_reset(&a);
    for (int i = 0; i < 100; i++) { yaw += 5; aim_find_look(&a, ms += 200, 1, yaw, -60 + 5 * cosf((yaw - 40) * AIM_RAD), 1, 0, NULL); }
    const aim_kept_t late = { AIM_MAGIC, AIM_FLIGHT, ms + 100, -90, 30, -50 };
    aim_find_keep(&a, &late, ms + 200);
    CHECK(a.state == AIM_LIVE && a.kept.from == AIM_FINDER && a.own);
    /* without a heading there is none */
    aim_find_reset(&a);
    for (int i = 0; i < 100; i++) aim_find_look(&a, i * 200, 0, 0, -50, 1, 0, NULL);
    CHECK(a.state == AIM_NONE && a.seen == 0);
}

/* The antennas' answer (aim_wave.h) goes before the level's */
static void fine(void)
{
    aim_find_t a = { 0 };
    int64_t ms = 1000;
    float yaw = 0;
    aim_dir_t f = { .ok = 1, .dir = 170, .err = 3 };
    aim_find_look(&a, ms, 1, yaw, -90, 0, 0, &f);               /* at once, also where the level is nothing */
    CHECK(a.state == AIM_LIVE && a.dir == 170 && a.fit.err == 3 && a.fine_at == ms && a.own && a.kept.dir == 170 && a.kept.err == 3);
    f.dir = -175;
    aim_find_look(&a, ms += 200, 1, yaw, -90, 0, 0, &f);
    CHECK(aim_turn(a.dir - 170) > 2 && aim_turn(a.dir - 170) < 8);                      /* it follows, over the seam */
    for (int i = 0; i < 20; i++) aim_find_look(&a, ms += 200, 1, yaw, -60, 1, 0, &f);
    CHECK(fabsf(aim_turn(a.dir + 175)) < 0.5f);
    /* not clear any more: ten seconds longer, then as the last one, until the signal is much stronger than it was then */
    f.ok = 0;
    for (int i = 0; i < 49; i++) { aim_find_look(&a, ms += 200, 1, yaw, -60, 1, 0, &f); CHECK(a.state == AIM_LIVE); }
    aim_find_look(&a, ms += 200, 1, yaw, -60, 1, 0, &f);
    CHECK(a.state == AIM_KEPT && fabsf(aim_turn(a.dir + 175)) < 0.5f);
    aim_find_look(&a, ms += 200, 1, yaw, -50, 1, 1, &f);
    CHECK(a.state == AIM_NONE);
    aim_find_look(&a, ms += 200, 1, yaw, -61, 1, 1, &f);
    CHECK(a.state == AIM_KEPT);
    /* the level's rough one from a turn, and the fine one in its place as soon as there is one */
    for (int i = 0; i < 100; i++) { yaw += 5; aim_find_look(&a, ms += 200, 1, yaw, -60 + 5 * cosf((yaw - 40) * AIM_RAD), 1, 1, &f); }
    CHECK(a.state == AIM_LIVE && !a.fine_at && fabsf(aim_turn(a.dir - 40)) < 5);
    f = (aim_dir_t){ .ok = 1, .dir = 30, .err = 3 };
    aim_find_look(&a, ms += 200, 1, yaw, -60, 1, 1, &f);
    CHECK(a.fine_at == ms && a.fit.dir == 30);
    /* so it is with one that has nothing to do with the last: there at once, not by way of all between */
    f.dir = -80;
    aim_find_look(&a, ms += 200, 1, yaw, -60, 1, 1, &f);
    CHECK(a.dir == -80);
}

/* Beside the drone every step changes the direction: one that the antennas do not give any more goes after a second, not after ten, and
 * neither the rough nor an older one comes in its place */
static void beside_it(void)
{
    CHECK(!aim_close(0, 1, -36.5f) && aim_close(0, 1, -35.5f) && aim_close(1, 1, -39.5f) && !aim_close(1, 1, -40.5f) && !aim_close(1, 0, -20));
    for (int turned = 0; turned < 2; turned++) {
        aim_find_t a = { 0 };
        int64_t ms = 1000;
        float yaw = 0;
        aim_dir_t f = { .ok = 1, .dir = 30, .err = 3 };
        a.close = 1;
        for (int i = 0; i < 150; i++) {
            if (turned) yaw += 5;
            aim_find_look(&a, ms += 200, 1, yaw, -33 + 5 * cosf((yaw - 40) * AIM_RAD), 2, 1, &f);
            CHECK(a.state == AIM_LIVE && a.dir == 30);                                  /* the antennas' own stays as long as they give it */
        }
        CHECK(a.rough.ok == turned);
        f.ok = 0;
        for (int i = 0; i < 4; i++) { aim_find_look(&a, ms += 200, 1, yaw, -33, 2, 1, &f); CHECK(a.state == AIM_LIVE); }
        for (int i = 0; i < 80; i++) { aim_find_look(&a, ms += 200, 1, yaw, -33, 2, 1, &f); CHECK(a.state == AIM_NONE); }
        f.ok = 1;
        aim_find_look(&a, ms += 200, 1, yaw, -33, 2, 1, &f);
        CHECK(a.state == AIM_LIVE && a.fine_at == ms);
        f.ok = 0;
        for (int i = 0; i < 5; i++) aim_find_look(&a, ms += 200, 1, yaw, -33, 2, 1, &f);
        CHECK(a.state == AIM_NONE);
        a.close = 0;                                                                    /* further away again: the rough one, or the last as what it is */
        aim_find_look(&a, ms += 200, 1, yaw, -42, 2, 1, &f);
        CHECK(a.state == (turned ? AIM_LIVE : AIM_KEPT) && !a.fine_at);
    }
}

/* The level is the rough one, and in a room or after a walk past the drone it can point the other way for minutes: it never moves the
 * antennas' answer. Left forgets everything */
static void not_by_the_level(void)
{
    for (int side = 0; side < 360; side += 60) {
        aim_find_t a = { 0 };
        float yaw = 0;
        const aim_dir_t f = { .ok = 1, .dir = aim_turn(40.0f + (float)side), .err = 3 };
        for (int i = 0; i < 300; i++) {
            yaw += 5;
            aim_find_look(&a, 1000 + i * 200, 1, yaw, -60 + 6 * cosf((yaw - 40) * AIM_RAD), 1, 1, &f);
            CHECK(a.state == AIM_LIVE && fabsf(aim_turn(a.dir - f.dir)) < 0.1f);
        }
        CHECK(a.rough.ok && fabsf(aim_turn(a.rough.dir - 40)) < 5);
        aim_find_reset(&a);
        CHECK(!a.fine_at && !a.own && a.state == AIM_NONE && !a.looks.n[0]);
    }
}

static void odd_numbers(void)
{
    static aim_t a;
    const float odd[] = { NAN, INFINITY, -INFINITY };
    for (int i = 0; i < 3; i++) { aim_add(&a, 1, odd[i], -50); aim_add(&a, 1, 10, odd[i]); }
    for (int s = 0; s < AIM_SECTORS; s++) CHECK(!a.n[s]);
}

int main(void)
{
    angles();
    needs_a_turn();
    turns(10, 10, 95, 100, 15);
    turns(6, 6, 70, 100, 15);
    turns(10, 0, 0, 100, 25);
    turns(0, 6, 0, 3, 180);     /* nothing in the way of the signal: no answer rather than a wrong one */
    kept();
    place();
    finds();
    fine();
    beside_it();
    not_by_the_level();
    odd_numbers();
    if (fails) { printf("%d failed\n", fails); return 1; }
    printf("aim: ok\n");
    return 0;
}
