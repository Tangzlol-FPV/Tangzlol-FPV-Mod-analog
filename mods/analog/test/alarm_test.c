// SPDX-License-Identifier: AGPL-3.0-or-later
/* The signal alarm (view/alarm.h) and what the UI's player accepts (beep.h, without its sockets). */
#define BEEP_NO_SOCKET
#include <stdio.h>
#include "../view/alarm.h"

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
    beeps();
    if (fails) return 1;
    printf("alarm: ok\n");
    return 0;
}
