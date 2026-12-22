/*
 * finder — find a drone that is down by its video transmitter (Tangzlol-FPV Mod).
 *
 * Opened from the quick bar over the analog picture: a card at the foot of the screen with the level the goggles
 * receive, the strongest so far and the headset's sides, and a beep that comes faster the stronger the signal is.
 * The picture's program goes on receiving and sends its numbers five times a second (view/hud.c) to the socket this
 * program holds; the signal alarm is silent meanwhile. The beeps go to the UI (beeper.c), one at a time, so they
 * end with this program. It only listens: the drone's battery has to be connected and its transmitter on.
 *
 * OK: sound on or off. Left: the strongest so far starts anew. Back closes.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <unistd.h>

#include "beep.h"
#include "finder.h"
#include "finder_draw.h"
#include "tgc.h"

#define TICK_MS 60
#define STALE_MS 1500           /* no numbers for this long: the picture is starting again, or analog is off */
#define GONE_MS 15000           /* then the finder closes */

int main(void)
{
    /* the quick bar may still be closing: it holds the only popup there is */
    const int64_t from = tgc_mono_ms();
    tg_ui *ui;
    while (!(ui = tg_ui_open_popup_at("analog", FD_X, FD_Y, FD_W, FD_H)) && tgc_mono_ms() - from < 2000) usleep(100000);
    if (!ui) return 1;
    tg_ui_key_sounds(ui);
    const int in = dgram_listen(FINDER_SOCKET), out = dgram_open();
    if (in < 0) tgc_log('W', "analog", "finder: no socket: %s", strerror(errno));
    tgc_log('I', "analog", "finder: open");

    finder_t f = { 0 };
    int sound = 1, live = 0;
    int64_t heard_at = tgc_mono_ms(), beep_at = 0;
    finder_draw(ui, &f, 0, sound);
    tg_ui_present(ui);
    for (;;) {
        const int k = tg_ui_key(ui, TICK_MS);
        if (k == TG_UI_EXIT || k == TG_UI_BACK) break;
        const int64_t now = tgc_mono_ms();
        int draw = 0;
        if (k == TG_UI_OK) { sound = !sound; draw = 1; }
        if (k == TG_UI_LEFT) { f.found = 0; draw = 1; }
        finder_sample_t s;
        if (in >= 0 && dgram_newest(in, &s, sizeof s) && s.magic == FINDER_MAGIC) {
            finder_look(&f, &s);
            heard_at = now;
            live = draw = 1;
        } else if (live && now - heard_at > STALE_MS) {
            finder_gap(&f);
            live = 0;
            draw = 1;
        }
        if (!live && now - heard_at > GONE_MS) break;
        const int pace = live && sound ? finder_pace(&f) : 0;
        if (pace && now - beep_at >= pace) {
            const beep_msg m = finder_sound(&f);
            dgram_send(out, BEEP_SOCKET, &m, sizeof m);
            beep_at = now;
        }
        if (draw) { finder_draw(ui, &f, live, sound); tg_ui_present(ui); }
    }
    if (f.found) tgc_log('I', "analog", "finder: closed, the strongest was %d dB", (int)lrintf(f.best));
    else tgc_log('I', "analog", "finder: closed, nothing heard");
    if (in >= 0) { close(in); dgram_unlink(FINDER_SOCKET); }
    if (out >= 0) close(out);
    tg_ui_close(ui);
    return 0;
}
