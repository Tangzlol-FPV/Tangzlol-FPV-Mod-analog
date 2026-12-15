/* Thai text in tg_ui on the host (Tangzlol-FPV Mod analog): draw.c with the display, keys and state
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
 *   pane <file>                    a two-pane console screen in Thai, saved as PPM
 *   dialog <file>                  a dialog in Thai over that screen, saved as PPM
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
void ui_state_pane(tg_ui *ui, const tg_ui_screen *s) { (void)ui; (void)s; }
void ui_state_message(tg_ui *ui, const char *title, const char *text) { (void)ui; (void)title; (void)text; }
void ui_state_dropdown(tg_ui *ui, const char *title, const char *const *options, int n, int current, int sel) {
    (void)ui; (void)title; (void)options; (void)n; (void)current; (void)sel;
}
void ui_state_dialog(tg_ui *ui, const char *title, const char *text, const char *ok, const char *alt, int danger, int focus) {
    (void)ui; (void)title; (void)text; (void)ok; (void)alt; (void)danger; (void)focus;
}
void ui_state_detail(tg_ui *ui, const char *title, const char *text, int first, int lines) {
    (void)ui; (void)title; (void)text; (void)first; (void)lines;
}
void ui_state_modal_end(tg_ui *ui) { (void)ui; }

/* ---- a console screen in Thai (the strings of the first translation, for a look at them) ---- */
static void pane(tg_ui *ui) {
    static const tg_ui_tab tabs[] = {
        { "หน้าหลัก", 0, 0, NULL }, { "ม็อด", 0, 0, "6" }, { "บันทึก", 0, 0, NULL }, { "เกี่ยวกับ", 0, 0, NULL },
    };
    static const tg_ui_item items[] = {
        { .label = "แบนด์และช่อง", .value = "R5 · 5806 MHz", .kind = TG_ITEM_SUBMENU },
        { .label = "ความกว้างช่องสัญญาณ", .value = "20 MHz", .kind = TG_ITEM_CHOICE },
        { .label = "เสาอากาศ", .value = "รวมทั้งสี่ต้น", .kind = TG_ITEM_CHOICE },
        { .label = "สัดส่วนภาพ", .value = "4:3", .kind = TG_ITEM_CHOICE },
        { .label = "ตัวกรองจุดรบกวน", .detail = "ตัดจุดขาวดำเมื่อสัญญาณอ่อน ใช้ทันที", .value = "พัลส์เฟส", .kind = TG_ITEM_CHOICE },
        { .label = "ตัวกรองช่องสัญญาณ", .kind = TG_ITEM_TOGGLE, .pos = 1 },
        { .label = "ระดับดำคงที่", .kind = TG_ITEM_TOGGLE, .pos = 1 },
        { .label = "ซิงก์ฟลายวีล", .kind = TG_ITEM_TOGGLE, .pos = 1 },
        { .label = "คงเส้นที่หายไว้", .kind = TG_ITEM_TOGGLE, .pos = 0 },
    };
    static const tg_ui_line live[] = { { "อนาล็อก", "R5 · ภาพชัด", TG_UI_DOT_GREEN } };
    tg_ui_screen s = {
        .tabs = tabs, .ntabs = 4, .tab = 1, .focus = 1,
        .head = { .title = "อนาล็อก FPV", .note = NULL, .status = "ทดสอบบน PC" },
        .live = live, .nlive = 1, .items = items, .n = 9, .sel = 4, .hint = "BACK  ปิด",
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
            char out[3][160];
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
        } else if (!strncmp(line, "dialog ", 7)) {
            pane(&ui);
            g_snap = line + 7;
            tg_ui_dialog(&ui, "เปลี่ยนช่อง?", "การค้นหาจะหยุดภาพประมาณ 13 วินาที​กด OK เพื่อค้นหา​หรือ BACK เพื่อยกเลิก",
                         "ค้นหา", "ยกเลิก", 0);
            g_snap = NULL;
            printf("ok\n");
        } else if (!strncmp(line, "snap ", 5)) {
            printf("%s\n", write_ppm(&ui, line + 5) == 0 ? "ok" : "error");
        } else {
            printf("?\n");
        }
        fflush(stdout);
    }
    return 0;
}
