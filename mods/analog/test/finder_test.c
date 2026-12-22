// SPDX-License-Identifier: AGPL-3.0-or-later
/* The signal alarm (view/alarm.h), the finder's logic (finder.h) and the beeps they send (beep.h, without its sockets). */
#define BEEP_NO_SOCKET
#include <stdio.h>
#include "../view/alarm.h"
#include "../finder.h"

static int fails;
#define CHECK(c) do { if (!(c)) { fails++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

/* `n` looks alike: how many alarms, and the last one's level */
static int looks(alarm_t *a, int n, int video, int quality, int *level)
{
    int k = 0;
    for (int i = 0; i < n; i++) { const int l = alarm_look(a, video, quality); if (l) { k++; if (level) *level = l; } }
    return k;
}
static alarm_t armed(void) { alarm_t a = { 0 }; looks(&a, ALARM_ARM, 1, 3, NULL); return a; }

static void alarms(void)
{
    int l = 0;
    /* nothing before a good picture: an empty channel, a transmitter that comes up, one that is always weak */
    alarm_t a = { 0 };
    CHECK(looks(&a, 500, 0, 1, &l) == 0 && looks(&a, 500, 1, 1, &l) == 0 && looks(&a, 500, 1, 2, &l) == 0);
    CHECK(looks(&a, ALARM_ARM - 1, 1, 3, &l) == 0 && !a.armed && looks(&a, 1, 1, 3, &l) == 0 && a.armed);
    CHECK(looks(&a, 3000, 1, 3, &l) == 0);

    /* near the end of range: after a second, then every 10 s */
    a = armed();
    CHECK(looks(&a, 4, 1, 2, &l) == 0 && looks(&a, 1, 1, 2, &l) == 1 && l == ALARM_WEAK);
    CHECK(looks(&a, ALARM_REMIND - 1, 1, 2, &l) == 0 && looks(&a, 1, 1, 2, &l) == 1);
    CHECK(looks(&a, 1000, 1, 3, &l) == 0);              /* good again */
    CHECK(looks(&a, 5, 1, 2, &l) == 1);                 /* and weak again: heard again */

    /* two looks torn are a burst of Wi-Fi; three are an alarm; over it the weak one is not heard */
    a = armed();
    for (int i = 0; i < 50; i++) CHECK(looks(&a, 2, 1, 1, &l) == 0 && looks(&a, 1, 1, 3, &l) == 0);
    a = armed();
    CHECK(looks(&a, 3, 1, 1, &l) == 1 && l == ALARM_BAD);
    CHECK(looks(&a, ALARM_OFTEN, 1, 1, &l) == 1 && l == ALARM_BAD);
    /* worse than weak sounds at once, whatever the weak one's turn */
    a = armed();
    CHECK(looks(&a, 5, 1, 2, &l) == 1 && l == ALARM_WEAK && looks(&a, 3, 1, 1, &l) == 1 && l == ALARM_BAD);
    /* it does not go on that often for ever */
    a = armed();
    looks(&a, 3 + ALARM_OFTEN * ALARM_TIMES, 1, 1, &l);
    CHECK(looks(&a, ALARM_SELDOM * 4, 1, 1, &l) == 4);
    /* a picture that flutters between torn and good: no alarm for each time */
    a = armed();
    int k = looks(&a, 3, 1, 1, &l);
    for (int i = 0; i < 100; i++) k += looks(&a, 4, 1, 3, &l) + looks(&a, 3, 1, 1, &l);
    CHECK(k > 1 && k <= 1 + 700 / ALARM_OFTEN);

    /* gone: at once, for 5 s, then silence, also after hours; and all of it again after the next good picture */
    a = armed();
    CHECK(looks(&a, 1, 0, 1, &l) == 1 && l == ALARM_LOST);
    k = looks(&a, ALARM_LOST_FOR, 0, 1, &l);
    CHECK(k == 3 && l == ALARM_LOST && !a.armed);
    CHECK(looks(&a, 100000, 0, 1, &l) == 0);
    CHECK(looks(&a, ALARM_ARM, 1, 3, &l) == 0 && looks(&a, 1, 0, 1, &l) == 1);
    /* gone and back, still torn: that is said */
    a = armed();
    looks(&a, 3, 0, 1, &l);
    l = 0;
    CHECK(looks(&a, ALARM_CALM + ALARM_OFTEN, 1, 1, &l) >= 1 && l == ALARM_BAD);
}

static finder_sample_t at(int db, int lines) { return (finder_sample_t){ .magic = FINDER_MAGIC, .db = (int16_t)db, .lines = (uint8_t)lines, .channel = "R6" }; }
static void hear(finder_t *f, int n, int db, int lines) { const finder_sample_t s = at(db, lines); while (n--) finder_look(f, &s); }

static void finds(void)
{
    finder_t f = { 0 };
    CHECK(finder_pace(&f) == 0 && finder_trend(&f) == 0);
    /* the noise of an empty channel, as measured: silent */
    for (int db = -92; db <= -83; db++) { f = (finder_t){ 0 }; hear(&f, 100, db, 8); CHECK(f.heard == FIND_NOTHING && !finder_pace(&f) && !f.found); }
    /* a level without lines is a signal, with lines a picture, also down in the noise */
    hear(&f, 50, -70, 5); CHECK(f.heard == FIND_CARRIER && finder_pace(&f) > 0 && finder_sound(&f).note[0].hz == 1800);
    hear(&f, 50, -70, 90); CHECK(f.heard == FIND_PICTURE && finder_sound(&f).note[0].hz == 2730);
    hear(&f, 50, -89, 60); CHECK(f.heard == FIND_PICTURE && finder_pace(&f) == FIND_SLOW_MS);
    hear(&f, 50, -89, 50); CHECK(f.heard == FIND_PICTURE);
    hear(&f, 50, -89, 40); CHECK(f.heard == FIND_NOTHING);
    /* nearer is faster, step by step, within the ends */
    int was = 1 << 20;
    for (int db = -86; db <= -30; db += 4) { f = (finder_t){ 0 }; hear(&f, 30, db, 95); const int p = finder_pace(&f); CHECK(p < was && p >= FIND_FAST_MS && p <= FIND_SLOW_MS); was = p; }
    f = (finder_t){ 0 }; hear(&f, 30, 0 - 5, 95); CHECK(finder_pace(&f) == FIND_FAST_MS);
    /* one loud frame does not make the way */
    f = (finder_t){ 0 }; hear(&f, 30, -70, 95); hear(&f, 1, -50, 95); CHECK(f.db > -63 && f.db < -61);
    /* the trend over 2.4 s, the strongest so far, and a break of the numbers */
    f = (finder_t){ 0 }; hear(&f, 30, -70, 95); CHECK(finder_trend(&f) == 0);
    hear(&f, 8, -60, 95); CHECK(finder_trend(&f) == 1); hear(&f, 30, -60, 95); CHECK(finder_trend(&f) == 0);
    hear(&f, 8, -75, 95); CHECK(finder_trend(&f) == -1 && f.best > -60.5f && f.best < -59.5f);
    finder_gap(&f); CHECK(!finder_pace(&f) && finder_trend(&f) == 0 && f.best > -60.5f);
    hear(&f, 1, -80, 95); CHECK(f.db == -80 && finder_trend(&f) == 0);
    /* no frame of the radio yet: no level, no beep, and it does not count as one afterwards either */
    f = (finder_t){ 0 };
    hear(&f, 10, FINDER_NO_DB, 0); CHECK(!f.known && !f.heard && !f.found && !finder_pace(&f) && !finder_trend(&f));
    hear(&f, 1, -88, 5); CHECK(f.db == -88 && !f.heard && !f.found);
    hear(&f, 30, -50, 95); hear(&f, 1, FINDER_NO_DB, 0); CHECK(!finder_pace(&f) && f.found && f.best > -51);
    /* right beside it a level can be 0 or more */
    f = (finder_t){ 0 }; hear(&f, 1, 0, 95); CHECK(f.found && f.best == 0); hear(&f, 60, 8, 95); CHECK(f.best > 7 && finder_pace(&f) == FIND_FAST_MS);
    /* the headset's sides; none stands out when two are alike */
    int side[3];
    f = (finder_t){ 0 };
    hear(&f, 1, -80, 95);
    CHECK(!finder_sides(&f, side));
    CHECK(finder_side((int[3]){ -50, -60, -70 }) == 0 && finder_side((int[3]){ -60, -50, -70 }) == 1 && finder_side((int[3]){ -60, -61, -50 }) == 2);
    CHECK(finder_side((int[3]){ -50, -50, -70 }) == -1 && finder_side((int[3]){ FINDER_NO_DB, FINDER_NO_DB, FINDER_NO_DB }) == -1);
    finder_sample_t s = at(-50, 95);
    s.four = 1; s.ant[0] = -70; s.ant[1] = -60; s.ant[2] = -50; s.ant[3] = FINDER_NO_DB;
    finder_look(&f, &s);
    CHECK(finder_sides(&f, side) && side[0] == -50 && side[1] == -60 && side[2] == FINDER_NO_DB);
}

static void beeps(void)
{
    for (int l = ALARM_WEAK; l < ALARM_LEVELS; l++) for (int loud = 1; loud <= 2; loud++) { const beep_msg m = alarm_sound(l, loud); CHECK(beep_ok(&m, sizeof m)); }
    CHECK(alarm_sound(ALARM_WEAK, 1).n == 3 && alarm_sound(ALARM_BAD, 1).n == 5 && alarm_sound(ALARM_LOST, 1).n == 3);
    CHECK(alarm_sound(ALARM_BAD, 2).note[0].duty > alarm_sound(ALARM_BAD, 1).note[0].duty);
    beep_msg m = beep_row(1, 2730, 25, 35, 0);
    CHECK(m.n == 1 && beep_ok(&m, sizeof m) && !beep_ok(&m, sizeof m - 1));
    beep_msg b = m; b.magic++; CHECK(!beep_ok(&b, sizeof b));
    b = m; b.n = 0; CHECK(!beep_ok(&b, sizeof b)); b.n = BEEP_MAX + 1; CHECK(!beep_ok(&b, sizeof b)); b.n = 0xffffffffu; CHECK(!beep_ok(&b, sizeof b));
    b = m; b.note[0].duty = 51; CHECK(!beep_ok(&b, sizeof b));
    b = m; b.note[0].hz = 100; CHECK(!beep_ok(&b, sizeof b)); b.note[0].hz = 9000; CHECK(!beep_ok(&b, sizeof b));
    b = m; b.note[0].ms = 0; CHECK(!beep_ok(&b, sizeof b));
    b = beep_row(3, 2730, 25, 255, 255); CHECK(b.n == 5 && !beep_ok(&b, sizeof b));      /* over a second */
    CHECK(beep_row(9, 2730, 25, 35, 10).n == BEEP_MAX);
}

int main(void)
{
    alarms();
    finds();
    beeps();
    if (fails) return 1;
    printf("finder: ok\n");
    return 0;
}
