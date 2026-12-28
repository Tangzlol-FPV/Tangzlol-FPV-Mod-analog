// SPDX-License-Identifier: AGPL-3.0-or-later
/* The last direction before the picture went (aim.h): when it is kept, and when it is believed. */
#include <stdio.h>
#include "../aim.h"

static int fails;
#define CHECK(c) do { if (!(c)) { fails++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

static void trail(void)
{
    aim_trail_t t = { 0 };
    aim_kept_t k = { 0 };
    int64_t ms = 0;
    int told = 0;
    /* he looks at 170 while it is strong, then away while it fades */
    for (int i = 0; i < 80; i++, ms += 200) told += aim_trail_look(&t, ms, 1, 170 + (float)(i % 5) * 6, -50, 1, &k);
    for (int i = 0; i < 15; i++, ms += 200) told += aim_trail_look(&t, ms, 1, 60, -75, 1, &k);
    CHECK(!told);
    for (int i = 0; i < AIM_GONE - 1; i++, ms += 200) CHECK(!aim_trail_look(&t, ms, 1, 60, -90, 0, &k));      /* a tear */
    CHECK(aim_trail_look(&t, ms, 1, 60, -90, 0, &k));
    CHECK(k.from == AIM_FLIGHT && k.ms == ms && fabsf(aim_turn(k.dir + 178)) < 8 && k.err >= 25 && k.err < 60 && k.db == -50);
    CHECK(aim_kept_ok(&k, ms) && aim_kept_ok(&k, ms + AIM_KEEP_MS) && !aim_kept_ok(&k, ms + AIM_KEEP_MS + 1) && !aim_kept_ok(&k, ms - 1));
    for (int i = 0; i < 50; i++) CHECK(!aim_trail_look(&t, ms += 200, 1, 0, -90, 0, &k));                      /* told once */
    CHECK(aim_kept_ok(&k, ms));
    k.dir = NAN;
    CHECK(!aim_kept_ok(&k, ms));

    /* too little of a picture, no heading, or looking all round: nothing is kept */
    memset(&t, 0, sizeof t);
    for (int i = 0; i < AIM_TRAIL_FEW - 1; i++) aim_trail_look(&t, i * 200, 1, 10, -50, 1, &k);
    CHECK(!aim_trail_dir(&t, 6000, &k));
    memset(&t, 0, sizeof t);
    for (int i = 0; i < 90; i++) aim_trail_look(&t, i * 200, 0, 10, -50, 1, &k);
    CHECK(!aim_trail_dir(&t, 18000, &k));
    for (int i = 0; i < 90; i++) aim_trail_look(&t, i * 200, 1, (float)(i * 8), -50, 1, &k);
    CHECK(!aim_trail_dir(&t, 18000, &k));
}

static void odd_numbers(void)
{
    static aim_trail_t t; aim_kept_t k;
    const float odd[] = { NAN, INFINITY, -INFINITY };
    for (int i = 0; i < 3; i++) { aim_trail_look(&t, 1, 1, odd[i], -50, 1, &k); aim_trail_look(&t, 1, 1, 0, odd[i], 1, &k); }
    CHECK(!t.n);
    k = (aim_kept_t){ AIM_MAGIC, AIM_FLIGHT, INT64_MIN, 0, 10, -50 };
    CHECK(!aim_kept_ok(&k, 1000));
    k = (aim_kept_t){ AIM_MAGIC, AIM_FLIGHT, 1000, 0, 10, -50 };
    CHECK(aim_kept_ok(&k, 1000));
    for (int i = 0; i < 3; i++) { k.db = odd[i]; CHECK(!aim_kept_ok(&k, 1000)); }
}

int main(void)
{
    CHECK(aim_turn(190) == -170 && aim_turn(-190) == 170 && aim_turn(180) == 180 && aim_turn(-180) == 180 && aim_turn(725) == 5);
    trail();
    odd_numbers();
    if (fails) { printf("%d failed\n", fails); return 1; }
    printf("aim: ok\n");
    return 0;
}
