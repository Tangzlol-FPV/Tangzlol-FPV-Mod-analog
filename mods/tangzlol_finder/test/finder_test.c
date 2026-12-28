// SPDX-License-Identifier: AGPL-3.0-or-later
/* The finder's logic (finder.h): what counts as heard, the pace of the beeps, the trend and the headset's sides. And its page
 * (finder.c) on a clock of its own: the beeps that are really sent, what the keys do, and what happens when the numbers stop. */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../finder.h"
#include "tg_ui.h"
#include "tgc.h"

static int fails;
#define CHECK(c) do { if (!(c)) { fails++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

/* What Analog FPV plays of what comes through its socket (its beep.h): no more than a second, nothing the piezo cannot do */
static int beep_ok(const beep_msg *m, size_t len)
{
    if (len != sizeof *m || m->magic != BEEP_MAGIC || m->n < 1 || m->n > BEEP_MAX) return 0;
    unsigned ms = 0;
    for (uint32_t i = 0; i < m->n; i++) {
        const beep_note *b = &m->note[i];
        if (b->duty > 50 || !b->ms || (b->duty && (b->hz < 1500 || b->hz > 5000))) return 0;
        ms += b->ms;
    }
    return ms <= 1000;
}

/* What the page stands on, in ms: a key wait lasts its whole time, as the toolkit's does, and a drawing 5 ms; a number comes
 * every 200 ms until `stop`, 30 dB weaker from `fade` on, a press of `key` at `at`, Back at `back`; best: the last one drawn */
static struct { int64_t now, number, stop, fade, at, back, first, last; int key, db, beeps, open; float best; } W;
int64_t tgc_mono_ms(void) { return W.now; }
void tgc_log(char level, const char *comp, const char *fmt, ...) { (void)level; (void)comp; (void)fmt; }
int tg_ui_present(tg_ui *ui) { (void)ui; W.now += 5; return 0; }
int tg_ui_key(tg_ui *ui, int timeout_ms)
{
    (void)ui;
    W.now += timeout_ms;
    if (W.at && W.now >= W.at) { W.at = 0; return W.key; }
    return W.now < W.back ? TG_UI_NONE : TG_UI_BACK;
}
#define FINDER_DGRAM_H
static int dgram_open(void) { return dup(1); }
static int dgram_listen(const char *name) { CHECK(!strcmp(name, "analog/finder.sock")); W.open++; return dup(1); }
static void dgram_unlink(const char *name) { CHECK(!strcmp(name, "analog/finder.sock")); W.open--; }
static int dgram_newest(int fd, void *p, size_t len)
{
    (void)fd;
    if (W.now < W.number || W.number >= W.stop) return 0;
    const finder_sample_t s = { .magic = FINDER_MAGIC, .db = (int16_t)(W.fade && W.now >= W.fade ? W.db - 30 : W.db), .lines = 95, .channel = "R6" };
    CHECK(len == sizeof s);
    memcpy(p, &s, sizeof s);
    W.number += 200;
    return 1;
}
static int dgram_send(int fd, const char *name, const void *p, size_t len)
{
    (void)fd;
    CHECK(!strcmp(name, "analog/beep.sock") && beep_ok(p, len));
    if (!W.beeps++) W.first = W.now;
    W.last = W.now;
    return 1;
}
#define FINDER_DRAW_H
static void finder_draw(tg_ui *ui, const finder_t *f, int live, int sound) { (void)ui; (void)live; (void)sound; W.best = f->found ? f->best : 0; }
#include "../finder.c"

/* The page from 1 s on; returns how far apart its beeps were on average */
static int64_t page(int db, int64_t stop, int64_t fade, int key, int64_t at, int64_t back)
{
    memset(&W, 0, sizeof W);
    W.now = W.number = 1000; W.db = db; W.stop = stop; W.fade = fade; W.key = key; W.at = at; W.back = back;
    const int up = finder_page(NULL);
    CHECK(W.open == 0 && up == (key == TG_UI_UP));      /* its socket has gone with it */
    return W.beeps > 1 ? (W.last - W.first) / (W.beeps - 1) : 0;
}
static void pages(void)
{
    /* the pace that is asked for is the pace that is heard, also where it is faster than the numbers come */
    for (int db = -88; db <= -28; db += 4) {
        finder_t f = { 0 };
        const finder_sample_t s = { .magic = FINDER_MAGIC, .db = (int16_t)db, .lines = 95 };
        finder_look(&f, &s);
        const int64_t asked = finder_pace(&f), heard = page(db, 61000, 0, 0, 0, 61000);
        CHECK(heard >= asked && heard <= asked + 6);
    }
    /* OK: silent from there on */
    page(-28, 61000, 0, TG_UI_OK, 31000, 61000);
    CHECK(W.last > 30000 && W.last <= 31100);
    /* the strongest so far stays when the signal gets weaker; Left: it starts anew from what is heard now */
    page(-40, 61000, 21000, 0, 0, 61000);
    CHECK(W.best == -40);
    page(-40, 61000, 21000, TG_UI_LEFT, 31000, 61000);
    CHECK(fabsf(W.best + 70) < 0.1f);
    /* Up: at once on to the direction page, which holds the socket itself */
    page(-40, 61000, 0, TG_UI_UP, 31000, 61000);
    CHECK(W.now >= 31000 && W.now < 31100);
    /* the numbers stop: silent after 1.5 s, closed after 15 s */
    page(-28, 11000, 0, 0, 0, 61000);
    CHECK(W.last > 12000 && W.last < 12500 && W.now > 25500 && W.now < 26000);
    /* none at all: closed after 15 s too, without a sound */
    page(-28, 0, 0, 0, 0, 61000);
    CHECK(!W.beeps && W.now > 15900 && W.now < 16500);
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
    CHECK(finder_side((int[3]){ -50, -52, -70 }) == -1 && finder_side((int[3]){ -50, -53, -70 }) == 0);
    finder_sample_t s = at(-50, 95);
    s.four = 1; s.ant[0] = -70; s.ant[1] = -60; s.ant[2] = -50; s.ant[3] = FINDER_NO_DB;
    finder_look(&f, &s);
    CHECK(finder_sides(&f, side) && side[0] == -50 && side[1] == -60 && side[2] == FINDER_NO_DB);
    /* fading does not light one side after the other, a side that stays stronger is lit within a second */
    f = (finder_t){ 0 };
    s.ant[0] = s.ant[1] = s.ant[2] = s.ant[3] = -60;
    finder_look(&f, &s);
    int lit = 0;
    for (int i = 0; i < 30; i++) {
        s.ant[2] = i % 2 ? -56 : -62; s.ant[3] = i % 2 ? -62 : -56;
        finder_look(&f, &s);
        lit += !finder_sides(&f, side) || finder_side(side) != -1;
    }
    CHECK(!lit);
    s.ant[2] = -52; s.ant[3] = -60;
    for (int i = 0; i < 5; i++) finder_look(&f, &s);
    CHECK(finder_sides(&f, side) && finder_side(side) == 0);
    /* an antenna that hears nothing has no level: it does not sink there step by step, nor climb out of it */
    f = (finder_t){ 0 };
    s.ant[0] = s.ant[1] = s.ant[2] = s.ant[3] = -60;
    finder_look(&f, &s);
    s.ant[3] = FINDER_NO_DB;
    finder_look(&f, &s);
    CHECK(finder_sides(&f, side) && side[0] == -60 && side[1] == -60 && side[2] == FINDER_NO_DB && finder_side(side) == -1);
    s.ant[3] = -60;
    finder_look(&f, &s);
    CHECK(finder_sides(&f, side) && side[2] == -60 && finder_side(side) == -1);
    /* the numbers begin anew: the sides too */
    finder_gap(&f);
    CHECK(!finder_sides(&f, side));
    s.ant[2] = -70; s.ant[3] = -60; s.ant[0] = -50;
    finder_look(&f, &s);
    CHECK(finder_sides(&f, side) && side[0] == -70 && side[1] == -50 && side[2] == -60 && finder_side(side) == 1);
}

int main(void)
{
    finds();
    pages();
    if (fails) return 1;
    printf("finder: ok\n");
    return 0;
}
