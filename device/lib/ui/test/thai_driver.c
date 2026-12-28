/* Thai text and the Thai of tg_ui's screens on the host (Tangzlol-FPV Mod analog): draw.c with the display, keys and state
 * stubbed, driven by lines on stdin. SPDX-License-Identifier: AGPL-3.0-or-later
 *
 *   fonts <dir>                    load the five atlases
 *   shape <text>                   the code points draw.c chooses (hex, space separated)
 *   width <font> <text>            the width in px
 *   cut <at> <text>                cluster_start(text, at)
 *   wrap <font> <max_w> <text>     the detail view's lines (wrap_all), joined by "|"
 *   wrap3 <font> <max_w> <text>    the dialog's lines (wrap_lines), joined by "|"
 *   fit <font> <max_w> <text>      the width text_fit draws (ellipsis included)
 *   clear                          a black canvas
 *   text <font> <x> <y> <text>     draws text in white
 *   lang th|en                     the language of what follows (en: as written)
 *   tr <text>                      the text as the toolkit shows it
 *   missing <font> <text>          how many of the text's characters the font has no glyph for
 *   state mixed|channels|dialog|detail|dropdown|message
 *                                  that screen's texts as the toolkit gives them to ui.c, joined by "|"
 *   pane <file>                    a mod's page of the console, saved as PPM
 *   channels <file>                the analog channel list, saved as PPM
 *   dialog <file>                  a dialog over the mod's page, saved as PPM
 *   snap <file>                    the canvas as PPM
 * Fonts: 0 body, 1 strong, 2 small, 3 title, 4 mono. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../draw.c"

/* ---- what ui.c would provide ---- */
static const char *g_snap;   /* where tg_ui_present writes the canvas, or NULL */

static int write_ppm(tg_ui *ui, const char *path) {
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    fprintf(f, "P6\n%d %d\n255\n", TG_UI_W, TG_UI_H);
    for (size_t i = 0; i < (size_t)TG_UI_W * TG_UI_H; i++) {
        uint32_t p = ui->px[i];
        unsigned char rgb[3] = { (unsigned char)(p >> 16), (unsigned char)(p >> 8), (unsigned char)p };
        fwrite(rgb, 1, 3, f);
    }
    return fclose(f);
}

void ui_log(tg_ui *ui, char level, const char *fmt, ...) {
    (void)ui;
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "%c ", level);
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
    va_end(ap);
}
int tg_ui_present(tg_ui *ui) { return g_snap ? write_ppm(ui, g_snap) : 0; }
int tg_ui_key(tg_ui *ui, int timeout_ms) { (void)ui; (void)timeout_ms; return TG_UI_BACK; }
/* what the last screen call showed, as the toolkit gives it to ui.c: fields joined by "|" */
static char g_state[16384];
static void state_add(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void state_add(const char *fmt, ...) {
    size_t n = strlen(g_state);
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_state + n, sizeof g_state - n, fmt, ap);
    va_end(ap);
}
#define STR(s) ((s) ? (s) : "-")
void ui_state_pane(tg_ui *ui, const tg_ui_screen *s) {
    (void)ui;
    g_state[0] = 0;
    state_add("%s|%s|%s|%s", STR(s->head.title), STR(s->head.note), STR(s->head.status), STR(s->hint));
    for (int i = 0; i < s->ntabs; i++) state_add("|tab %s=%s", STR(s->tabs[i].label), STR(s->tabs[i].value));
    for (int i = 0; i < s->nlive; i++) state_add("|live %s=%s", STR(s->live[i].label), STR(s->live[i].value));
    for (int i = 0; i < s->n; i++)
        state_add("|%s;%s;%s;%s", STR(s->items[i].label), STR(s->items[i].detail), STR(s->items[i].value), STR(s->items[i].tag));
}
void ui_state_message(tg_ui *ui, const char *title, const char *text) {
    (void)ui;
    g_state[0] = 0;
    state_add("%s|%s", STR(title), STR(text));
}
void ui_state_dropdown(tg_ui *ui, const char *title, const char *const *options, int n, int current, int sel) {
    (void)ui; (void)current; (void)sel;
    g_state[0] = 0;
    state_add("%s", STR(title));
    for (int i = 0; i < n; i++) state_add("|%s", STR(options[i]));
}
void ui_state_dialog(tg_ui *ui, const char *title, const char *text, const char *ok, const char *alt, int danger, int focus) {
    (void)ui; (void)danger; (void)focus;
    g_state[0] = 0;
    state_add("%s|%s|%s|%s", STR(title), STR(text), STR(ok), STR(alt));
}
void ui_state_detail(tg_ui *ui, const char *title, const char *text, int first, int lines) {
    (void)ui; (void)first; (void)lines;
    g_state[0] = 0;
    state_add("%s|%s", STR(title), STR(text));
}
void ui_state_modal_end(tg_ui *ui) { (void)ui; }
void ui_pointer_anchor(tg_ui *ui) { (void)ui; }
void ui_touch_cancel(tg_ui *ui) { (void)ui; }

/* ---- screens with the texts the programs write (English): the toolkit shows them in the chosen language ---- */
/* a mod's page of the console, as core.settings builds it from mods/analog/mod.json */
static void pane(tg_ui *ui) {
    static const tg_ui_tab tabs[] = {
        { "Home", TG_ICON_HOME, 0, NULL }, { "Mods", TG_ICON_APPS, 0, "6" }, { "Logs", TG_ICON_LOGS, 0, NULL },
        { "System", TG_ICON_SYSTEM, 0, NULL },
    };
    static const tg_ui_item items[] = {
        { .label = "Band and channel", .detail = "Tune the analog radio, search the band", .kind = TG_ITEM_SUBMENU },
        { .label = "Bandwidth", .value = "20 MHz", .kind = TG_ITEM_CHOICE },
        { .label = "Antennas", .value = "All four", .kind = TG_ITEM_CHOICE },
        { .label = "Picture shape", .value = "4:3", .kind = TG_ITEM_CHOICE },
        { .label = "Reception HUD", .value = "Center", .kind = TG_ITEM_CHOICE },
        { .label = "Click filter", .value = "Phase impulses", .kind = TG_ITEM_CHOICE },
        { .label = "Channel filter", .value = "1", .kind = TG_ITEM_TOGGLE },
        { .label = "Steady black level", .value = "1", .kind = TG_ITEM_TOGGLE },
        { .label = "Hold lost lines", .value = "0", .kind = TG_ITEM_TOGGLE },
        { .label = "No unsaved changes", .kind = TG_ITEM_BAR },
    };
    static const tg_ui_line live[] = { { "Analog", "Off", TG_UI_DOT_GREY } };
    tg_ui_screen s = {
        .tabs = tabs, .ntabs = 4, .tab = 1, .focus = 1,
        .head = { .title = "Analog FPV", .note = "Applied", .status = "Up 2h 5m  \xc2\xb7  Data 41% used" },
        .live = live, .nlive = 1, .items = items, .n = 10, .sel = 5, .hint = "BACK  mods",
    };
    tg_ui_pane(ui, &s);
}

/* the channel list, as mods/analog/channels.c builds it */
static void channels(tg_ui *ui) {
    static const tg_ui_item items[] = {
        { .label = "Search again", .detail = "Stops the picture  \xc2\xb7  about 13 s", .kind = TG_ITEM_ACTION },
        { .label = "CHANNELS", .kind = TG_ITEM_HEADER },
        { .label = "R5  \xc2\xb7  5806 MHz", .detail = "Video  \xc2\xb7  -61 dBm", .kind = TG_ITEM_ACTION, .tag = "on air" },
        { .label = "F4  \xc2\xb7  5800 MHz", .detail = "No video  \xc2\xb7  -84 dBm", .kind = TG_ITEM_ACTION },
        { .label = "A1  \xc2\xb7  5865 MHz", .detail = "Not in the last search", .kind = TG_ITEM_ACTION, .tag = "last" },
        { .label = "All channels", .detail = "37 more  \xc2\xb7  no video", .kind = TG_ITEM_SUBMENU },
    };
    static const tg_ui_tab tab = { .label = "Analog", .icon = TG_ICON_PICTURE, .dot = TG_UI_DOT_GREEN };
    static const tg_ui_line live[] = {
        { "Mode", "Analog", TG_UI_DOT_GREEN }, { "Channel", "R5  \xc2\xb7  5806 MHz", TG_UI_DOT_GREEN },
    };
    tg_ui_screen s = {
        .tabs = &tab, .ntabs = 1, .tab = 0, .focus = 1,
        .head = { .title = "Analog channels", .note = "On air: OK again", .status = "2 with video  \xc2\xb7  3 found" },
        .live = live, .nlive = 2, .items = items, .n = 6, .sel = 2, .hint = "BACK  close",
    };
    tg_ui_pane(ui, &s);
}

/* a Home-like screen with every kind of text: a user's own words, log lines, values the drawing reads */
static void mixed(tg_ui *ui) {
    static const tg_ui_tab tabs[] = { { "Home", TG_ICON_HOME, 0, NULL }, { "Logs", TG_ICON_LOGS, 0, "3" } };
    static const tg_ui_item items[] = {
        { .label = "STATUS", .kind = TG_ITEM_HEADER },
        { .label = "Analog", .value = "Off", .detail = "In Select Aircraft, pick ANALOG", .kind = TG_ITEM_HERO },
        { .label = "Network name", .value = "Home", .kind = TG_ITEM_ROW },
        { .label = "Password", .value = "not set", .kind = TG_ITEM_ROW, .tag = "live" },
        { .label = "192.168.1.7", .value = "a PC or phone", .kind = TG_ITEM_ROW, .tag = "watching" },
        { .label = "Channel filter", .value = "1", .kind = TG_ITEM_TOGGLE, .tag = "edited" },
        { .label = "Antennas", .value = "All four", .kind = TG_ITEM_CHOICE },
        { .label = "analog  \xc2\xb7  No video", .value = "12 s", .kind = TG_ITEM_ALERT },
        { .label = "Failed", .value = "Range", .kind = TG_ITEM_LOG },
        { .label = "Apply changes", .value = "2", .kind = TG_ITEM_BAR },
    };
    static const tg_ui_line live[] = { { "Analog", "Starting", TG_UI_DOT_AMBER }, { "Mode", "O4", 0 }, { "Channel", "Off", 0 } };
    tg_ui_screen s = {
        .tabs = tabs, .ntabs = 2, .tab = 0, .focus = 1,
        .head = { .title = "Home", .note = "Not applied", .note_failed = 1, .status = "Up 5m" },
        .live = live, .nlive = 3, .items = items, .n = 10, .sel = 5, .hint = "BACK  categories",
    };
    tg_ui_pane(ui, &s);
}

int main(void) {
    static tg_ui ui;
    ui.px = calloc((size_t)TG_UI_W * TG_UI_H, 4);
    if (!ui.px) return 1;
    char line[8192];
    while (fgets(line, sizeof line, stdin)) {
        size_t n = strlen(line);
        while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
        int font = 0, a = 0, b = 0, off = 0;
        if (!strncmp(line, "fonts ", 6)) {
            printf("%s\n", ui_fonts_load(&ui, line + 6) == 0 ? "ok" : "error");
        } else if (!strncmp(line, "shape ", 6)) {
            const char *s = line + 6;
            thai_state st = { 0, 0 };
            int first = 1;
            while (*s) {
                const char *at = s;
                uint32_t c = utf8_next(&at);
                if (zero_width(c)) { s = at; continue; }
                printf(first ? "%x" : " %x", thai_next(&s, &st));
                first = 0;
            }
            printf("\n");
        } else if (!strncmp(line, "width ", 6) && sscanf(line, "width %d %n", &font, &off) == 1 && off) {
            printf("%d\n", tg_ui_text_width(&ui, font, line + off));
        } else if (!strncmp(line, "cut ", 4) && sscanf(line, "cut %d %n", &a, &off) == 1 && off) {
            int n = (int)strlen(line + off);
            printf("%d\n", cluster_start(line + off, a < 0 ? 0 : a > n ? n : a));
        } else if (!strncmp(line, "wrap3 ", 6) && sscanf(line, "wrap3 %d %d %n", &font, &a, &off) == 2 && off) {
            char out[3][WRAP_LINE];
            int nl = 0;
            wrap_lines(&ui, font, line + off, a, out, &nl);
            for (int i = 0; i < nl; i++) printf("%s%s", i ? "|" : "", out[i]);
            printf("\n");
        } else if (!strncmp(line, "wrap ", 5) && sscanf(line, "wrap %d %d %n", &font, &a, &off) == 2 && off) {
            static int start[DETAIL_LINES], len[DETAIL_LINES];
            int nl = wrap_all(&ui, font, line + off, a, start, len);
            for (int i = 0; i < nl; i++) printf("%s%.*s", i ? "|" : "", len[i], line + off + start[i]);
            printf("\n");
        } else if (!strncmp(line, "fit ", 4) && sscanf(line, "fit %d %d %n", &font, &a, &off) == 2 && off) {
            memset(ui.px, 0, (size_t)TG_UI_W * TG_UI_H * 4);
            printf("%d\n", text_fit(&ui, font, 10, 10, line + off, a, 0xffffffffu));
        } else if (!strcmp(line, "clear")) {
            for (size_t i = 0; i < (size_t)TG_UI_W * TG_UI_H; i++) ui.px[i] = 0xff000000u;
            printf("ok\n");
        } else if (!strncmp(line, "text ", 5) && sscanf(line, "text %d %d %d %n", &font, &a, &b, &off) == 3 && off) {
            printf("%d\n", tg_ui_text(&ui, font, a, b, line + off, 0xffffffffu));
        } else if (!strncmp(line, "pane ", 5)) {
            pane(&ui);
            printf("%s\n", write_ppm(&ui, line + 5) == 0 ? "ok" : "error");
        } else if (!strncmp(line, "channels ", 9)) {
            channels(&ui);
            printf("%s\n", write_ppm(&ui, line + 9) == 0 ? "ok" : "error");
        } else if (!strncmp(line, "dialog ", 7)) {
            pane(&ui);
            g_snap = line + 7;
            tg_ui_dialog(&ui, "Stop tinkerglass?", "The mods stop now and start again after the next reboot. Settings stay.",
                         "Stop", NULL, 0);
            g_snap = NULL;
            printf("ok\n");
        } else if (!strcmp(line, "state mixed")) {
            mixed(&ui);
            printf("%s\n", g_state);
        } else if (!strcmp(line, "state channels")) {
            channels(&ui);
            printf("%s\n", g_state);
        } else if (!strcmp(line, "state dialog")) {
            tg_ui_dialog(&ui, "Reboot the goggles?", "The mods start again after the reboot.", "Reboot now", NULL, 1);
            printf("%s\n", g_state);
        } else if (!strcmp(line, "state detail")) {
            tg_ui_detail(&ui, "Error", "Range", 2);
            printf("%s\n", g_state);
        } else if (!strcmp(line, "state dropdown")) {
            static const char *const levels[] = { "All levels", "Warnings + errors", "Errors" };
            tg_ui_dropdown(&ui, "Level", levels, 3, 0);
            printf("%s\n", g_state);
        } else if (!strcmp(line, "state message")) {
            tg_ui_message(&ui, "Applying\xe2\x80\xa6", NULL);
            printf("%s|depth %d\n", g_state, g_tr_depth);
        } else if (!strncmp(line, "lang ", 5)) {
            g_lang = !strcmp(line + 5, "th");
            printf("ok\n");
        } else if (!strncmp(line, "missing ", 8) && sscanf(line, "missing %d %n", &font, &off) == 1 && off) {
            /* the code points of the text that the font has no glyph for */
            int none = 0;
            glyph_t g;
            for (const char *s = line + off; *s;) {
                uint32_t cp = utf8_next(&s);
                if (!zero_width(cp) && glyph_exact(&ui.font[font], cp, &g) < 0) none++;
            }
            printf("%d\n", none);
        } else if (!strncmp(line, "tr ", 3)) {
            char thai[1024];
            printf("%s\n", tr(line + 3, thai, sizeof thai));
        } else if (!strncmp(line, "snap ", 5)) {
            printf("%s\n", write_ppm(&ui, line + 5) == 0 ? "ok" : "error");
        } else {
            printf("?\n");
        }
        fflush(stdout);
    }
    return 0;
}
