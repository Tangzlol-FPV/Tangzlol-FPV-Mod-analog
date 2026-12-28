// SPDX-License-Identifier: AGPL-3.0-or-later
/* The quick bar and its pages on the goggles' own drawing code (device/lib/ui/draw.c): what is drawn again after a key is, pixel
 * for pixel, what drawing all of it gives, in English and Thai; the pages stay inside the popup; and a popup frame written for
 * the changed rows only (tg_popup.h) is the frame written from all of them.
 *   pages_test <fonts> [file]      file: the bar and its pages as one PPM, to look at */
#define main driver_main                /* thai_driver.c: draw.c with what ui.c gives it stubbed */
#include "../../../device/lib/ui/test/thai_driver.c"
#undef main
uint32_t *tg_ui_pixels(tg_ui *ui) { return ui->px; }
tg_ui *tg_ui_open_popup_at(const char *app, int x, int y, int w, int h) { (void)app; (void)x; (void)y; (void)w; (void)h; return NULL; }
void tg_ui_close(tg_ui *ui) { (void)ui; }
void tg_ui_key_sounds(tg_ui *ui) { (void)ui; }
void tg_ui_key_sound(tg_ui *ui, int k) { (void)ui; (void)k; }
#include "tg_popup.h"
#define BEEP_NO_SOCKET
#undef PAD                              /* the toolkit has these of its own */
#undef POP_Y
#undef POP_H
#define main quickbar_main
#include "../quickbar.c"
#undef main
void finder_page(tg_ui *ui) { (void)ui; }
void adjust_page(tg_ui *ui) { (void)ui; }
void adjust_finish(void) { }
char *tgc_path(char *out, size_t n, const char *abs) { (void)n; (void)abs; return out; }              /* only its main asks */
char *tgc_join(char *out, size_t n, const char *dir, const char *name) { (void)n; (void)dir; (void)name; return out; }

static int fails;
#define CHECK(c) do { if (!(c)) { if (fails++ < 20) printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

static uint32_t rs = 7;
static int rnd(int n) { rs = rs * 1103515245u + 12345u; return (int)((rs >> 16 & 0x7fff) % (unsigned)n); }
static tg_ui a, b;                      /* the canvas as the keys leave it, and one drawn anew */
#define ALL ((size_t)TG_UI_W * TG_UI_H * 4)

static void outside(void)               /* nothing beside the popup */
{
    long n = 0;
    for (int y = 0; y < TG_UI_H; y++) for (int x = 0; x < TG_UI_W; x++)
        if (a.px[(size_t)y * TG_UI_W + x] && (y < POP_Y || y >= POP_Y + POP_H || x < BAR_X || x >= BAR_X + BAR_W)) n++;
    CHECK(n == 0);
}

static void bar_as(tg_ui *ui, const state_t *s, int focus, const char *sn, const char *an, int all)
{
    static char drawn[2][sizeof g_drawn];
    static uint32_t card[2];
    const int k = ui == &b;
    memcpy(g_drawn, drawn[k], sizeof g_drawn); g_card = card[k];
    draw(ui, s, focus, sn, an, all);
    memcpy(drawn[k], g_drawn, sizeof g_drawn); card[k] = g_card;
}

static void bar(void)
{
    static const char *const sn[] = { NULL, NULL, "OK?", "Armed", "Failed" }, *const an[] = { NULL, NULL, "Armed", "Range", "Failed" };
    state_t s = { .band = 4, .channel = 5, .tuned_band = 4, .tuned_channel = 5 };
    memset(a.px, 0, ALL);
    bar_as(&a, &s, T_BAND, NULL, NULL, 1);
    for (int i = 0; i < 150; i++) {
        switch (rnd(5)) {
        case 0: s.band = rnd(NBANDS); s.channel = rnd(8); break;
        case 1: s.tuned_band = s.band; s.tuned_channel = s.channel; break;
        case 2: s.link = rnd(2); s.video = rnd(2); s.has_status = rnd(4) > 0; break;
        case 3: s.sync = rnd(101); s.signal_db = -rnd(100); snprintf(s.standard, sizeof s.standard, "%s", rnd(2) ? "PAL" : "NTSC"); break;
        }
        const int focus = rnd(T_CHANNEL + 1), n = rnd(5), m = rnd(5);
        bar_as(&a, &s, focus, sn[n], an[m], 0);
        memset(b.px, 0, ALL);
        bar_as(&b, &s, focus, sn[n], an[m], 1);
        CHECK(!memcmp(a.px, b.px, ALL));
    }
    outside();
}

static void adjuster(void)
{
    static const char *const notes[] = { NULL, NULL, "Could not be saved", "No analog picture to show it on" };
    tone_file_t t;
    tone_parse(&t, "");
    wipe(&a);
    for (int i = 0; i < 80; i++) {
        /* its memory of what is drawn is one: the bar as the keys leave it, a few steps on, then the same drawn anew */
        adjust_draw(&a, &t, rnd(AD_TILES), NULL, 1);
        int focus = 0;
        const char *note = NULL;
        for (int k = 0; k < 4; k++) {
            focus = rnd(AD_TILES);
            if (rnd(2)) adjust_step(&t, focus, rnd(2) ? 1 : -1);
            if (rnd(9) == 0) adjust_reset(&t);
            note = notes[rnd(4)];
            adjust_draw(&a, &t, focus, note, 0);
        }
        memset(b.px, 0, ALL);
        adjust_draw(&b, &t, focus, note, 1);
        CHECK(!memcmp(a.px, b.px, ALL));
    }
    outside();
    wipe(&a);
    finder_t f = { 0 };
    const finder_sample_t s = { .magic = FINDER_MAGIC, .db = -60, .lines = 90, .channel = "R6" };
    finder_look(&f, &s);
    finder_draw(&a, &f, 1, 1);
    outside();
    wipe(&a);
    long left = 0;
    for (size_t i = 0; i < ALL / 4; i++) left += a.px[i] != 0;
    CHECK(left == 0);
}

/* A popup of which only the rows that differ are handed on (tg_popup.h) is the same as one written whole */
static void rows(void)
{
    enum { W = 90, H = 40 };
    static uint32_t now[H][W], was[H][W];
    tg_popup_hdr *x = calloc(1, sizeof *x + W * H * 4), *y = calloc(1, sizeof *y + W * H * 4);
    *x = *y = (tg_popup_hdr){ .magic = TG_POPUP_MAGIC, .w = W, .h = H };
    for (int i = 0; i < 400; i++) {
        for (int k = rnd(4); k > 0; k--) now[rnd(H)][rnd(W)] = (uint32_t)rnd(256) << 24 | (uint32_t)rnd(0x7fff) * 511u % 0xffffffu;
        int r0 = 0, r1 = H;
        if (i) {
            while (r0 < H && !memcmp(now[r0], was[r0], sizeof now[0])) r0++;
            while (r1 > r0 && !memcmp(now[r1 - 1], was[r1 - 1], sizeof now[0])) r1--;
        }
        const tg_popup_rect area = { 0, r0, W, r1 };
        const int p = tg_popup_write_card(x, now[0], W, 0), q = r0 == r1 ? 0 : tg_popup_write_areas(y, now[0], W, 0, &area, 1);
        CHECK(p == q && !memcmp(x, y, sizeof *x + W * H * 4));
        memcpy(was, now, sizeof now);
    }
    free(x);
    free(y);
}

static void shot(FILE *f)
{
    for (int y = POP_Y; y < POP_Y + POP_H; y++) for (int x = BAR_X; x < BAR_X + BAR_W; x++) {
        const uint32_t p = a.px[(size_t)y * TG_UI_W + x];
        const unsigned k = p >> 24;
        for (int c = 16; c >= 0; c -= 8) fputc((int)(((p >> c & 255) * k + 90 * (255 - k)) / 255), f);
    }
}

int main(int argc, char **argv)
{
    (void)driver_main;
    a.px = calloc(1, ALL);
    b.px = calloc(1, ALL);
    if (argc < 2 || !a.px || !b.px || ui_fonts_load(&a, argv[1]) < 0 || ui_fonts_load(&b, argv[1]) < 0) return 2;
    if (argc > 2) {
        FILE *f = fopen(argv[2], "wb");
        if (!f) return 2;
        fprintf(f, "P6\n%d %d\n255\n", BAR_W, POP_H * 6);
        for (g_lang = 0; g_lang < 2; g_lang++) {
            state_t s = { .band = 4, .channel = 5, .tuned_band = 4, .tuned_channel = 5, .link = 1, .video = 1, .sync = 100, .signal_db = -41, .has_status = 1, .standard = "NTSC" };
            draw(&a, &s, T_PICTURE, NULL, NULL, 1); shot(f);
            wipe(&a);
            tone_file_t t;
            tone_parse(&t, "1=2 -3 0\n");
            adjust_draw(&a, &t, AD_CONTRAST, NULL, 1); shot(f);
            wipe(&a);
            finder_t fd = { 0 };
            const finder_sample_t m = { .magic = FINDER_MAGIC, .db = -55, .lines = 95, .four = 1, .ant = { -70, -66, -55, -61 }, .channel = "R6" };
            for (int i = 0; i < 20; i++) finder_look(&fd, &m);
            finder_draw(&a, &fd, 1, 1); shot(f);
        }
        return fclose(f) == 0 ? 0 : 2;
    }
    for (g_lang = 0; g_lang < 2; g_lang++) { bar(); adjuster(); }
    rows();
    if (fails) { printf("%d failed\n", fails); return 1; }
    printf("pages: ok\n");
    return 0;
}
