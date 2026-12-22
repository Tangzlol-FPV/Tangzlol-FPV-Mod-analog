/*
 * adjust — brightness, contrast and colour of the analog picture, seen as they change (Tangzlol-FPV Mod).
 *
 * Opened from the quick bar: a bar at the foot of the screen over the live picture. Four cameras have a set each; which
 * one is in use is chosen here, the goggles cannot tell cameras apart. Every change goes to the viewer at once
 * (view/hud.c listens) and, a moment after the last one and when the bar closes, into picture.conf in the analog dir,
 * which the viewer reads when a picture starts.
 *
 * Left/Right choose, Up/Down change, OK on Reset takes this camera's set back to the picture as received. Back closes;
 * so does IDLE_MS without a key.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <unistd.h>

#include "adjust_draw.h"
#include "beep.h"
#include "tgc.h"

#define IDLE_MS 30000
#define SAVE_MS 1500            /* after the last change: not one write to flash for every step */

static char g_path[TGC_PATH_MAX];

static int save(const tone_file_t *t)
{
    char text[128];
    const int n = tone_print(text, sizeof text, t);
    if (n > 0 && tgc_write_atomic(g_path, text, (size_t)n, 0644) == 0) return 0;
    tgc_log('W', "analog", "adjust: not saved: %s", strerror(errno));
    return -1;
}

int main(void)
{
    char dir[TGC_PATH_MAX], text[256];
    tgc_path(dir, sizeof dir, TG_PATH_ANALOG_DIR);
    tgc_join(g_path, sizeof g_path, dir, TONE_FILE);
    tone_file_t t;
    tone_parse(&t, tgc_read(g_path, text, sizeof text) < 0 ? "" : text);

    /* the quick bar may still be closing: it holds the only popup there is */
    const int64_t from = tgc_mono_ms();
    tg_ui *ui;
    while (!(ui = tg_ui_open_popup_at("analog", AD_X, AD_Y, AD_W, AD_H)) && tgc_mono_ms() - from < 2000) usleep(100000);
    if (!ui) return 1;
    tg_ui_key_sounds(ui);
    const int out = dgram_open();
    int focus = AD_BRIGHT, unsaved = 0;
    const char *note = NULL;
    int64_t last = tgc_mono_ms();
    adjust_draw(ui, &t, focus, note);
    tg_ui_present(ui);
    for (;;) {
        const int k = tg_ui_key(ui, 250);
        const int64_t now = tgc_mono_ms();
        if (k == TG_UI_BACK || k == TG_UI_EXIT) break;
        int changed = 0;
        switch (k) {
        case TG_UI_LEFT: if (focus > 0) focus--; break;
        case TG_UI_RIGHT: if (focus < AD_TILES - 1) focus++; break;
        case TG_UI_UP: changed = adjust_step(&t, focus, 1); break;
        case TG_UI_DOWN: changed = adjust_step(&t, focus, -1); break;
        case TG_UI_OK: if (focus == AD_RESET) changed = adjust_reset(&t); break;
        }
        if (k != TG_UI_NONE) last = now;
        if (changed) {
            const uint32_t w = tone_pack(t.set[t.camera]);
            unsaved = 1;
            note = dgram_send(out, TONE_SOCKET, &w, sizeof w) ? NULL : "No analog picture to show it on";
        }
        if (unsaved && now - last >= SAVE_MS) {
            unsaved = 0;
            if (save(&t) < 0) { note = "Could not be saved"; adjust_draw(ui, &t, focus, note); tg_ui_present(ui); }
        }
        if (now - last > IDLE_MS) break;
        if (k != TG_UI_NONE) { adjust_draw(ui, &t, focus, note); tg_ui_present(ui); }
    }
    if (unsaved) save(&t);
    const tone_set_t *s = &t.set[t.camera];
    tgc_log('I', "analog", "adjust: camera %d: brightness %d, contrast %d, colour %d", t.camera + 1, s->bright, s->contrast, s->colour);
    if (out >= 0) close(out);
    tg_ui_close(ui);
    return 0;
}
