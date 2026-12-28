/*
 * aim — the direction page: which way a drone that is down lies, over the picture.
 *
 * Up on the level page (finder.c) leads here, to a popup as large as the screen that is empty but for a mark in the middle, a
 * blinking frame, a small card at the foot and, when the frame would be outside, an arrow at the edge. The pilot looks slowly far
 * to the left and to the right; the head's heading (heading.h) and the phase between the headset's left and right antenna (analog.h,
 * aim_wave.h) give the direction of the drone's signal, or where that is not clear and the pilot has turned all round, its level alone a
 * rough one (aim.h). The frame stays there while the head turns, wider the less is known, and blinks faster the closer the head points
 * to it and the stronger the signal. A wide one comes first: it is enough to start walking, which helps more than turning on. No frame at
 * all rather than a guess, and beside the drone, where every step changes the direction, soon none that is not clear any more.
 *
 * When nothing is heard any more it shows the last direction: this page's own, or the one that Analog FPV kept when the picture
 * went (aim_file.h).
 *
 * The picture goes on as it is. The phases come along with it as long as it is received with all four antennas (Antennas in Analog FPV's
 * settings); with fewer the level is all there is.
 *
 * What came in and what was made of it goes to aim.log in the mod's data directory, to try other ways on it afterwards.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "aim.h"
#include "aim_draw.h"
#include "aim_file.h"
#include "aim_wave.h"
#include "analog.h"
#include "dgram.h"
#include "finder.h"
#include "heading.h"
#include "later.h"
#include "pages.h"
#include "tgc.h"

#define TICK_MS 40
#define SLOW_MS 200             /* between two ticks: noted in aim.log */
#define STALE_MS 1500
#define GONE_MS 60000           /* no numbers for this long: closes. Longer than the level page's: the last direction needs none */
#define WAIT_MS 1500            /* the phases come five times a second: with none for this long, the level is all there is .. */
#define WAVES_MS 3000           /* .. later on, when there have been some */
#define VAIN_MS 15000           /* turned enough, and so long no direction (aim_wave.h: 9 of 10 come within 18 s, the turning included) */

/* The clock of the hub, of Analog FPV's messages and of the last direction's file */
static int64_t now_ms(void) { return (int64_t)(heading_us() / 1000); }

/* The antennas' mean: one alone fades where the others do not. An antenna that is not heard counts as noise */
static float level_of(const finder_sample_t *s)
{
    float sum = 0;
    if (!s->four) return s->db < FIND_FAR ? FIND_FAR : s->db;
    for (int i = 0; i < 4; i++) sum += s->ant[i] < FIND_FAR ? FIND_FAR : s->ant[i];
    return sum / 4;
}

/* aim.log, with the one before it 4 MB at most. Flash can keep a writer waiting for seconds, and this page has keys to answer: the
 * lines are gathered here and written by later.h's thread. What does not fit in while that waits is left out */
typedef struct { char path[TGC_PATH_MAX], text[LATER_TEXT]; int n, out; } log_t;
static void log_line(log_t *l, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static void log_line(log_t *l, const char *fmt, ...)
{
    va_list ap;
    const int room = (int)sizeof l->text - l->n;
    va_start(ap, fmt);
    const int n = vsnprintf(l->text + l->n, (size_t)room, fmt, ap);
    va_end(ap);
    if (n >= 0 && n < room) l->n += n;
    else { l->text[l->n] = 0; l->out++; }
}
/* Never waits. 0: the last piece is still being written */
static int log_give(log_t *l)
{
    if (!g_later.running) return 1;
    if (l->n && !later_add(l->path, l->text)) return 0;
    l->n = 0;
    if (l->out) { const int out = l->out; l->out = 0; log_line(l, "# %d lines left out\n", out); }
    return 1;
}
static void log_open(log_t *l)
{
    const char *dir = getenv("TG_DATA_DIR");            /* from whoever starts a mod's program (core.menu) */
    l->n = l->out = 0;
    if (!dir || !*dir) return;
    tgc_join(l->path, sizeof l->path, dir, "aim.log");
    if (later_start() < 0) tgc_log('W', "finder", "direction: no aim.log: its thread did not start");
}
/* The rest, for a second at most */
static void log_close(log_t *l)
{
    for (int i = 0; i < 20 && g_later.running && (!log_give(l) || later_busy()); i++) usleep(50000);
}

/* A cell of the antennas' phases, with where the head was then: into the log and into the belief */
static void cell(log_t *l, wave_t *w, wave_sum_t *sum, const heading_t *h, const waves_cell_t *c)
{
    heading_look_t at;
    const int64_t ms = (int64_t)(c->t_us / 1000);
    const int known = heading_at(h, c->t_us, &at);
    if (!known) at = (heading_look_t){ .yaw = 999 };
    log_line(l, "C %lld %.1f %.1f %.1f %d %d %d %d %d %d %d %d %d %d %d\n", (long long)ms, at.yaw, at.pitch, at.roll, c->gain,
             c->db[0], c->db[1], c->db[2], c->db[3], c->re[0] / 33, c->im[0] / 33, c->re[1] / 33, c->im[1] / 33, c->re[2] / 33, c->im[2] / 33);
    wave_look_t look;
    int still;
    if (known && wave_gather(sum, ms, at.yaw, at.b, c->re[0] / 32767.0f, c->im[0] / 32767.0f, (float)(c->db[2] + c->db[3]) / 20, &look, &still))
        wave_look(w, &look, still);
}

void aim_page(tg_ui *ui)
{
    static aim_find_t a;
    static wave_t w;
    static heading_t h;
    static log_t log;
    const int in = dgram_listen(FINDER_SOCKET), waves = dgram_listen(WAVES_SOCKET), out = dgram_open();
    wave_sum_t sum = { 0 };
    wave_dir_t wd = { 0 };
    finder_t f = { 0 };
    aim_kept_t kept;
    aim_box_t was = { 0 };
    int sound = 1, live = 0, side = 0, headed = 0, anew = 0, ahead = 0;
    int64_t last = now_ms(), heard_at = last, beep_at = 0, kept_at = 0, given_at = last, card_at = 0, cells_at = 0, told_at = 0, short_at = last;
    const int64_t opened = last;
    float phase = 0;
    h = HEADING_NONE;
    aim_find_reset(&a);
    wave_reset(&w);
    if (in < 0 || waves < 0) tgc_log('W', "finder", "direction: no socket: %s", strerror(errno));
    log_open(&log);
    log_line(&log, "# open, unix time %lld, at %lld\n", (long long)time(NULL), (long long)opened);
    tgc_log('I', "finder", "direction: open");

    for (;;) {
        const int k = tg_ui_key(ui, TICK_MS);
        if (k == TG_UI_EXIT || k == TG_UI_BACK) break;
        const int64_t now = now_ms(), step = now - last;
        last = now;
        if (step > SLOW_MS) log_line(&log, "# %lld ms between two ticks\n", (long long)step);
        int card = k != TG_UI_NONE || now - card_at >= 1000;
        if (k == TG_UI_OK) sound = !sound;
        if (k == TG_UI_LEFT) { aim_find_reset(&a); wave_reset(&w); wd = (wave_dir_t){ 0 }; sum.n = 0; f.found = 0; anew = 1; short_at = now; aim_file_forget(); log_line(&log, "# reset\n"); }

        const int knew = headed;
        headed = heading_now(&h, "tangzlol_finder");
        card |= headed != knew;
        if (now - given_at >= 1000) { given_at = now; log_give(&log); }
        if (live && now - kept_at >= 1000) {            /* without Analog FPV the file is from headings that have ended */
            kept_at = now;
            /* after Left it may write once more what it remembers from before */
            if (!anew && aim_file_read(&kept, now)) aim_find_keep(&a, &kept, now);
        }
        waves_msg_t m;
        while (waves >= 0 && dgram_next(waves, &m, sizeof m)) {
            if (m.magic != WAVES_MAGIC || !m.n || m.n > WAVES_MOST) continue;
            if (!cells_at) tgc_log('I', "finder", "direction: the antennas' phases come after %lld ms", (long long)(now - opened));
            cells_at = now;
            for (unsigned i = 0; i < m.n; i++) cell(&log, &w, &sum, &h, &m.cell[i]);
        }
        finder_sample_t s;
        const int got = in >= 0 && dgram_newest(in, &s, sizeof s) && s.magic == FINDER_MAGIC;
        const float yaw = h.yaw;
        if (got || now - told_at >= 400) {
            told_at = now;
            wd = wave_dir(&w, now);
            const aim_dir_t fine = { .ok = wd.ok, .dir = wd.dir, .err = wd.err };
            if (got) { finder_look(&f, &s); heard_at = now; live = 1; }
            else if (live && now - heard_at > STALE_MS) { finder_gap(&f); live = 0; }
            a.close = aim_close(a.close, f.heard, f.db);
            aim_find_look(&a, now, headed && got && f.known, yaw, got && f.known ? level_of(&s) : FIND_FAR, got && f.heard, live && f.heard == FIND_PICTURE, &fine);
            if (wd.turned < WAVE_ROUND || a.state != AIM_NONE || now - cells_at > WAVES_MS) short_at = now;
            card = 1;
            log_line(&log, "R %lld %d %.1f %.1f fine %d %.1f %.1f %.2f %.2f %d rough %d %.1f %.1f %.1f %d heard %d %.1f cpu %ld close %d\n",
                     (long long)now, a.state, a.dir, yaw, wd.ok + wd.clear, wd.dir, wd.err, wd.sure, wd.fits, wd.turned,
                     a.rough.ok, a.rough.dir, a.rough.err, a.rough.wave, a.rough.seen, f.heard, f.db, (long)(clock() / (CLOCKS_PER_SEC / 1000)), a.close);
        }
        if (!live && now - heard_at > GONE_MS && a.state == AIM_NONE) break;

        const int pace = live && sound ? finder_pace(&f) : 0;
        if (pace && now - beep_at >= pace) {
            const beep_msg b = finder_sound(&f);
            dgram_send(out, BEEP_SOCKET, &b, sizeof b);
            beep_at = now;
        }

        const float off = aim_turn(a.dir - yaw), err = a.state == AIM_KEPT ? a.kept.err : a.fit.err;
        const int looks = a.state != AIM_NONE && headed && aim_ahead(off, err, ahead);
        card |= looks != ahead;
        ahead = looks;
        const aim_view_t v = { .a = &a, .f = &f, .live = live, .headed = headed, .sound = sound, .ahead = ahead,
                               .waiting = !cells_at && now - opened < WAIT_MS, .waves = cells_at && now - cells_at < WAVES_MS, .way = wd.way,
                               .vain = now - short_at > VAIN_MS, .fine = a.fine_at != 0, .wide = a.fit.err >= WAVE_WIDE, .now = now };
        const aim_place_t p = aim_place(off, err, side);
        side = p.side;
        const int shown = aim_phase(&phase, step, aim_blink(aim_hot(off, live && f.heard ? finder_near(f.db) : 0)));
        aim_wipe(ui, was);
        was = aim_draw_mark(ui, &v, p, shown);
        tg_ui_present(ui);
        if (card) { aim_draw_card(ui, &v); tg_ui_present(ui); card_at = now; }      /* a frame of its own: only what changed is drawn */
    }
    /* An Analog FPV that sends the phases also keeps the hub's stream going between two pages, and removes the file when it comes and
     * goes: with another one, or with none, the headings' zero may not be the same any more when the file is read */
    if (a.own && live && cells_at && aim_file_write(&a.kept) < 0) tgc_log('W', "finder", "direction: it could not be kept");
    tgc_log('I', "finder", "direction: closed, %s, %d of %d sectors", a.state == AIM_LIVE ? "a direction" : a.state == AIM_KEPT ? "the last direction" : "no direction", a.seen, AIM_SECTORS);
    log_line(&log, "# closed\n");
    log_close(&log);
    heading_close(&h);
    if (in >= 0) { close(in); dgram_unlink(FINDER_SOCKET); }
    if (waves >= 0) { close(waves); dgram_unlink(WAVES_SOCKET); }
    if (out >= 0) close(out);
}
