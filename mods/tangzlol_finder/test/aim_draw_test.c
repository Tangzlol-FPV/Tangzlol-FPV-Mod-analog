// SPDX-License-Identifier: AGPL-3.0-or-later
/* Both cards and the direction's marks on the goggles' own drawing code (device/lib/ui/draw.c): what the page wipes is all that the
 * frame or the arrow drew, nothing is drawn without a direction, and every line of the cards fits into them. In the language that
 * $TG_UI_LANG says, where the toolkit has more than one.
 *   aim_draw_test <fonts> [file]      file: a row of screens as one PPM, to look at */
#include "../../../device/lib/ui/draw.c"
/* what ui.c gives it */
void ui_log(tg_ui *ui, char level, const char *fmt, ...) { (void)ui; fprintf(stderr, "%c %s\n", level, fmt); }
uint32_t *tg_ui_pixels(tg_ui *ui) { return ui->px; }
int tg_ui_present(tg_ui *ui) { (void)ui; return 0; }
int tg_ui_key(tg_ui *ui, int timeout_ms) { (void)ui; (void)timeout_ms; return TG_UI_BACK; }
void ui_state_pane(tg_ui *ui, const tg_ui_screen *s) { (void)ui; (void)s; }
void ui_state_message(tg_ui *ui, const char *title, const char *text) { (void)ui; (void)title; (void)text; }
void ui_state_dropdown(tg_ui *ui, const char *title, const char *const *options, int n, int current, int sel) { (void)ui; (void)title; (void)options; (void)n; (void)current; (void)sel; }
void ui_state_dialog(tg_ui *ui, const char *title, const char *text, const char *ok, const char *alt, int danger, int focus) { (void)ui; (void)title; (void)text; (void)ok; (void)alt; (void)danger; (void)focus; }
void ui_state_detail(tg_ui *ui, const char *title, const char *text, int first, int lines) { (void)ui; (void)title; (void)text; (void)first; (void)lines; }
void ui_state_modal_end(tg_ui *ui) { (void)ui; }
void ui_pointer_anchor(tg_ui *ui) { (void)ui; }          /* these two since tinkerglass's RC Motion console */
void ui_touch_cancel(tg_ui *ui) { (void)ui; }

#include "../aim_draw.h"

static int fails;
#define CHECK(c) do { if (!(c)) { if (fails++ < 20) printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)
static tg_ui a;
#define ALL ((size_t)TG_UI_W * TG_UI_H * 4)

static long inked(aim_box_t in, aim_box_t out)          /* pixels in one box and not in the other */
{
    long n = 0;
    for (int y = in.y0; y < in.y1; y++) for (int x = in.x0; x < in.x1; x++)
        n += a.px[(size_t)y * TG_UI_W + x] && !(y >= out.y0 && y < out.y1 && x >= out.x0 && x < out.x1);
    return n;
}
#define SCREEN ((aim_box_t){ 0, 0, TG_UI_W, TG_UI_H })
#define CARD ((aim_box_t){ AD2_X, AD2_Y, AD2_X + AD2_W, AD2_Y + AD2_H })

static void marks(void)
{
    aim_find_t f = { 0 }; finder_t s = { 0 };
    aim_view_t v = { .a = &f, .f = &s, .headed = 1 };
    long drawn = 0;
    memset(a.px, 0, ALL);
    aim_box_t b = aim_draw_mark(&a, &v, aim_place(0, 3, 0), 1);
    CHECK(b.x1 == b.x0 && inked(SCREEN, b) == 0);                                       /* no direction: nothing */
    for (int state = AIM_LIVE; state <= AIM_KEPT; state++) for (int off = -180; off <= 180; off += 6) for (int err = 1; err <= 31; err += 10) {
        f.state = state;
        const aim_place_t p = aim_place((float)off, (float)err, 0);
        long n[2];
        for (int shown = 0; shown < 2; shown++) {
            b = aim_draw_mark(&a, &v, p, shown);
            CHECK(b.x0 >= 0 && b.y0 >= 0 && b.x1 <= TG_UI_W && b.y1 <= TG_UI_H);
            CHECK(inked(SCREEN, b) == 0);
            CHECK(inked(CARD, (aim_box_t){ 0 }) == 0);                                  /* never on the card */
            n[shown] = inked(b, (aim_box_t){ 0 });
            drawn += n[shown];
            aim_wipe(&a, b);
            CHECK(inked(b, (aim_box_t){ 0 }) == 0);
        }
        CHECK(n[0] > 0 && n[1] > 2 * n[0]);                                             /* the middle stays, the frame or the arrow blinks */
    }
    f.state = AIM_LIVE; f.close = 1;                                                    /* very near: the frame stays, but no arrow to the side, nor a middle without either */
    for (int off = -90; off <= 90; off += 90) {
        long n[2];
        for (int shown = 0; shown < 2; shown++) {
            b = aim_draw_mark(&a, &v, aim_place((float)off, 5, 0), shown);
            CHECK(inked(SCREEN, b) == 0);
            n[shown] = inked(b, (aim_box_t){ 0 });
            aim_wipe(&a, b);
        }
        CHECK(off ? !n[1] && !n[0] : n[0] > 0 && n[1] > 2 * n[0]);
    }
    f.close = 0;
    memset(a.px, 1, ALL);                                                               /* wiping takes only the box, also one that hangs over */
    aim_wipe(&a, (aim_box_t){ -40, -5, 120, 30 }); aim_wipe(&a, (aim_box_t){ TG_UI_W - 50, TG_UI_H - 20, TG_UI_W + 40, TG_UI_H + 9 });
    long left = 0;
    for (size_t i = 0; i < (size_t)TG_UI_W * TG_UI_H; i++) left += a.px[i] != 0;
    CHECK(left == (long)TG_UI_W * TG_UI_H - 120 * 30 - 50 * 20);
    memset(a.px, 0, ALL);
    v.headed = 0;
    b = aim_draw_mark(&a, &v, aim_place(0, 3, 0), 1);
    CHECK(b.x1 == b.x0 && inked(SCREEN, b) == 0);
    printf("marks: %ld pixels drawn and wiped\n", drawn);
}

/* every state of the card */
static void cards(void)
{
    int widest = 0;
    for (int i = 0; i < 2 * 2 * 2 * 2 * 2 * 2 * 2 * 2 * 2 * 2 * 2 * 3 * 3 * 2 * 3; i++) {
        int k = i;
#define PICK(n) (k % (n)); k /= (n)
        aim_find_t f = { 0 };
        finder_t s = { .known = 1 };
        aim_view_t v = { .a = &f, .f = &s, .now = 100 * 60000 };
        v.live = PICK(2); v.headed = PICK(2); v.sound = PICK(2); v.ahead = PICK(2); v.waiting = PICK(2); v.fine = PICK(2); v.waves = PICK(2); v.vain = PICK(2);
        v.wide = PICK(2); f.close = PICK(2);
        s.db = k % 2 ? -100 : -20; k /= 2;
        f.state = PICK(3); s.heard = PICK(3);
        f.kept.from = k % 2 ? AIM_FINDER : AIM_FLIGHT; k /= 2;
        f.kept.ms = v.now - (k == 0 ? 0 : k == 1 ? 60000 : 29 * 60000);
        f.seen = i % 25; v.way = (float)(i / 25 % 25) / 24;
        if (i % 653 == 0) {                              /* the drawing is slow: some of them, the widths of all */
            memset(a.px, 0, ALL);
            aim_draw_card(&a, &v);
            CHECK(inked(SCREEN, CARD) == 0);
        }
        char t[160];
        const char *says = aim_advice(&v, t, sizeof t);
        CHECK(!strstr(says, "walk") || strstr(says, "lift the goggles"));       /* nobody walks with the screen before the eyes */
        const int w = tg_ui_text_width(&a, TG_FONT_STRONG, says) + tg_ui_text_width(&a, TG_FONT_STRONG, "-100 dB");
        if (w > widest) widest = w;
        const int fw = tg_ui_text_width(&a, TG_FONT_SMALL, AIM_FOOT) + tg_ui_text_width(&a, TG_FONT_SMALL, aim_keys(&v));
        if (fw > widest) widest = fw;
        CHECK(w <= AD2_W - 60 - 24); CHECK(fw <= AD2_W - 60 - 24);
    }
    CHECK(!strcmp(FD_FOOT, "Lift the goggles, go where it beeps faster"));
    for (int i = 0; i < 2; i++) {                        /* the level page */
        const int w = tg_ui_text_width(&a, TG_FONT_SMALL, FD_FOOT) + tg_ui_text_width(&a, TG_FONT_SMALL, finder_keys(i));
        if (w > widest) widest = w;
        CHECK(w <= FD_W - 60 - 24);
    }
    printf("cards: the widest line %d of %d\n", widest, AD2_W - 60 - 24);
}

/* what the pilot is told, and the bar that says how far it is: with the antennas' phases the head is enough, without them it takes a whole turn */
static long bar(const aim_view_t *v, uint32_t color)
{
    long n = 0;
    memset(a.px, 0, ALL);
    aim_draw_card(&a, v);
    for (int x = AD2_X; x < AD2_X + AD2_W; x++) n += a.px[(size_t)(AD2_Y + 73) * TG_UI_W + x] == color;
    return n;
}
static void words(void)
{
    char t[160];
    aim_find_t f = { 0 };
    finder_t s = { .known = 1, .db = -70, .heard = FIND_PICTURE };
    aim_view_t v = { .a = &f, .f = &s, .live = 1, .headed = 1, .now = 100 * 60000 };
#define SAYS(w) (!strcmp(aim_advice(&v, t, sizeof t), w))
    v.waiting = 1; CHECK(SAYS("One moment")); v.waiting = 0;
    CHECK(SAYS("Turn round once, slowly, with your whole body"));
    f.seen = AIM_SEEN; CHECK(SAYS("No clear direction: turn again, or try another spot"));
    v.waves = 1; CHECK(SAYS("Look slowly far to the left, then to the right"));
    long was = bar(&v, FD_GOOD);
    CHECK(was < 20);
    for (int i = 1; i <= 10; i++) { v.way = (float)i / 10; const long n = bar(&v, FD_GOOD); CHECK(n > was); was = n; }
    CHECK(was > AD2_W - 80);
    v.vain = 1; CHECK(SAYS("No clear direction: turn again, or try another spot"));
    /* very near it, before anything else: from there on it is a matter of looking. The bar is the signal's */
    s.db = -35; f.close = 1; CHECK(SAYS("Very near: look round you"));
    v.vain = 0; CHECK(SAYS("Very near: look round you"));
    v.way = 0.1f; CHECK(bar(&v, FD_GOOD) > AD2_W / 2);
    v.waves = 0; f.seen = 3; CHECK(SAYS("Very near: look round you") && bar(&v, FD_GOOD) > AD2_W / 2);
    v.headed = 0; CHECK(SAYS("Very near: look round you")); v.headed = 1; v.waves = 1;
    f.close = 0; CHECK(SAYS("Look slowly far to the left, then to the right"));
    s.heard = 0; CHECK(SAYS("Nothing heard yet")); s.heard = FIND_PICTURE;
    f.state = AIM_LIVE; f.fit.err = 5; v.fine = 1; CHECK(SAYS("Turn until the frame is in the middle"));
    v.ahead = 1; CHECK(SAYS("Straight ahead: lift the goggles and walk this way"));
    f.close = 1; CHECK(SAYS("Very near: look round you")); f.close = 0;
    v.wide = 1; CHECK(SAYS("Probably this way: lift the goggles, walk, look again"));
    v.ahead = 0; CHECK(SAYS("Turn until the frame is in the middle"));
    v.ahead = 1; v.wide = 0;
    v.fine = 0; CHECK(SAYS("Roughly there. Another turn makes it better"));
}

static void behind(FILE *o)                              /* over a made-up field and sky */
{
    for (int y = 0; y < TG_UI_H; y++) for (int x = 0; x < TG_UI_W; x++) {
        const uint32_t p = a.px[(size_t)y * TG_UI_W + x], al = p >> 24;
        const int far = y < 500, g = far ? 150 + y / 10 : 90 + (y - 500) / 12;
        const int bg[3] = { far ? g - 20 : g - 30, far ? g : g, far ? g + 25 : g - 55 };
        for (int c = 0; c < 3; c++) fputc((int)(((p >> (16 - 8 * c) & 255) * al + (unsigned)bg[c] * (255 - al)) / 255), o);
    }
}
static void shot(FILE *o, aim_find_t *f, finder_t *s, float off, int waiting)
{
    const float err = f->state == AIM_KEPT ? f->kept.err : f->fit.err;
    const aim_view_t v = { .a = f, .f = s, .live = s->heard > 0, .headed = 1, .sound = 1, .ahead = f->state && aim_ahead(off, err, 0), .waiting = waiting, .waves = 1, .way = 0.6f, .fine = err < 10, .now = 5 * 60000 };
    memset(a.px, 0, ALL);
    aim_draw_mark(&a, &v, aim_place(off, err, 0), 1);
    aim_draw_card(&a, &v);
    behind(o);
}

int main(int argc, char **argv)
{
    a.px = calloc(1, ALL);
    a.clip = (ui_box){ 0, 0, TG_UI_W, TG_UI_H };             /* as ui.c opens it: nothing is drawn outside */
    if (argc < 2 || !a.px || ui_fonts_load(&a, argv[1]) < 0) return 2;
    marks();
    words();
    cards();
    if (argc > 2) {
        FILE *o = fopen(argv[2], "wb");
        if (!o) return 2;
        fprintf(o, "P6 %d %d 255\n", TG_UI_W, TG_UI_H * 8);
        aim_find_t f = { .seen = 9 };
        finder_t s = { .db = -74, .known = 1, .heard = FIND_PICTURE };
        memset(a.px, 0, ALL);
        finder_draw(&a, &s, 1, 1);
        behind(o);
        shot(o, &f, &s, 0, 1);
        shot(o, &f, &s, 0, 0);
        f.state = AIM_LIVE; f.fit.err = 5; f.seen = 24; s.db = -61;
        shot(o, &f, &s, 12, 0);
        s.db = -45; shot(o, &f, &s, 2, 0);
        f.fit.err = 18; s.db = -79; s.heard = FIND_CARRIER; shot(o, &f, &s, -9, 0);
        shot(o, &f, &s, 70, 0);
        f.state = AIM_KEPT; f.kept.from = AIM_FLIGHT; f.kept.ms = 3 * 60000; f.kept.err = 25; s.heard = 0;
        shot(o, &f, &s, -15, 0);
        if (fclose(o)) return 2;
    }
    printf(fails ? "%d failed\n" : "aim draw: ok\n", fails);
    return fails != 0;
}
