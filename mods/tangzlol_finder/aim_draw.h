// SPDX-License-Identifier: AGPL-3.0-or-later
/* What the direction page shows (aim.c): the frame or the arrow, and a card at the foot. Apart from the program so that a host test
 * can draw it. */
#ifndef FINDER_AIM_DRAW_H
#define FINDER_AIM_DRAW_H

#include <stdlib.h>
#include "aim.h"
#include "finder.h"
#include "finder_draw.h"

#define AD2_W 1240
#define AD2_H 148
#define AD2_X ((TG_UI_W - AD2_W) / 2)
#define AD2_Y (TG_UI_H - AD2_H - 36)
#define AIM_BLUE 0xff5aa9ffu            /* a direction from before */
#define AIM_SHADE 0xa0101214u           /* round every line: it must be seen on snow and on grass */

typedef struct { int x0, y0, x1, y1; } aim_box_t;

typedef struct {
    const aim_find_t *a;
    const finder_t *f;
    int live;                   /* samples come */
    int headed;                 /* the head's direction is known */
    int sound;
    int ahead;                  /* the pilot looks at it */
    int waiting;                /* the page has just opened */
    int waves;                  /* the antennas' phases come: turning the head is enough */
    float way;                  /* then: how far it is to a direction, 0 .. 1 */
    int vain;                   /* .. and it has turned for a while without one */
    int fine;                   /* the direction is the antennas' */
    int wide;                   /* .. and only about there (aim_wave.h, WAVE_WIDE) */
    int64_t now;
} aim_view_t;

static inline void aim_wipe(tg_ui *ui, aim_box_t b)
{
    uint32_t *px = tg_ui_pixels(ui);
    if (b.x0 < 0) b.x0 = 0;
    if (b.x1 > TG_UI_W) b.x1 = TG_UI_W;
    for (int y = b.y0 < 0 ? 0 : b.y0; y < b.y1 && y < TG_UI_H; y++) if (b.x1 > b.x0) memset(px + (size_t)y * TG_UI_W + b.x0, 0, (size_t)(b.x1 - b.x0) * 4);
}

/* A flat triangle pointing left (-1) or right (1), its tip at x */
static inline void aim_triangle(tg_ui *ui, int x, int y, int size, int dir, uint32_t argb)
{
    uint32_t *px = tg_ui_pixels(ui);
    for (int c = 0; c < size; c++) for (int r = -c; r <= c; r++) {
        const int xx = x - dir * c, yy = y + r;
        if (xx >= 0 && xx < TG_UI_W && yy >= 0 && yy < TG_UI_H) px[(size_t)yy * TG_UI_W + xx] = argb;
    }
}

/* The four corners of a square, `grow` pixels thicker on each side */
static inline void aim_corners(tg_ui *ui, int x, int y, int half, int grow, uint32_t argb)
{
    const int len = half * 2 / 5, w = 10;
    for (int i = 0; i < 4; i++) {
        const int left = !(i & 1), top = !(i & 2);
        const int cx = left ? x - half : x + half - w, cy = top ? y - half : y + half - w;
        const int hx = left ? x - half : x + half - len, vy = top ? y - half : y + half - len;
        tg_ui_rect(ui, hx - grow, cy - grow, len + 2 * grow, w + 2 * grow, 0, argb);
        tg_ui_rect(ui, cx - grow, vy - grow, w + 2 * grow, len + 2 * grow, 0, argb);
    }
}

static inline uint32_t aim_color(const aim_view_t *v)
{
    return v->a->state == AIM_KEPT ? AIM_BLUE : v->f->heard == FIND_PICTURE ? FD_GOOD : FD_AMBER;
}

/* A mark in the middle: there the drone is straight ahead */
#define AIM_MARK 34
static inline void aim_middle(tg_ui *ui, uint32_t argb)
{
    const int x = AIM_VIEW_W / 2, y = AIM_VIEW_Y;
    for (int grow = 3; grow >= 0; grow -= 3) {
        const uint32_t c = grow ? AIM_SHADE : argb;
        for (int s = -1; s <= 1; s += 2) {
            tg_ui_rect(ui, x + (s < 0 ? -AIM_MARK : 12) - grow, y - 2 - grow, AIM_MARK - 12 + 2 * grow, 4 + 2 * grow, 0, c);
            tg_ui_rect(ui, x - 2 - grow, y + (s < 0 ? -AIM_MARK : 12) - grow, 4 + 2 * grow, AIM_MARK - 12 + 2 * grow, 0, c);
        }
    }
}

/* The mark in the middle, and the frame or the arrow, which blink (shown); returns what is to be wiped before the next. Nothing
 * without a direction, nor very near it while it is to the side: every step changes where the arrow would point, and the card says to look
 * round */
static inline aim_box_t aim_draw_mark(tg_ui *ui, const aim_view_t *v, aim_place_t p, int shown)
{
    aim_box_t b = { 0 };
    if (v->a->state == AIM_NONE || !v->headed || (p.side && v->a->close)) return b;
    const uint32_t color = aim_color(v);
    const int m = AIM_MARK + 4;
    b = (aim_box_t){ AIM_VIEW_W / 2 - m, AIM_VIEW_Y - m, AIM_VIEW_W / 2 + m, AIM_VIEW_Y + m };
    if (shown && p.side) {
        const int x = p.side < 0 ? 40 : TG_UI_W - 40, size = 56;
        aim_triangle(ui, x + p.side * 8, p.y, size + 14, p.side, AIM_SHADE);
        aim_triangle(ui, x, p.y, size, p.side, color);
        if (p.side < 0) b.x0 = 0; else b.x1 = TG_UI_W;
        b.y0 = p.y - 80; b.y1 = p.y + 80;
    } else if (shown) {
        aim_corners(ui, p.x, p.y, p.half, 3, AIM_SHADE);
        aim_corners(ui, p.x, p.y, p.half, 0, color);
        const aim_box_t f = { p.x - p.half - 4 < 0 ? 0 : p.x - p.half - 4, p.y - p.half - 4, p.x + p.half + 4 > TG_UI_W ? TG_UI_W : p.x + p.half + 4, p.y + p.half + 4 };
        b = (aim_box_t){ f.x0 < b.x0 ? f.x0 : b.x0, f.y0 < b.y0 ? f.y0 : b.y0, f.x1 > b.x1 ? f.x1 : b.x1, f.y1 > b.y1 ? f.y1 : b.y1 };
    }
    aim_middle(ui, v->ahead ? color : FD_VALUE);
    return b;
}

/* What to do now, in one line. The goggles cover the eyes: whoever is to walk is told to lift them first */
static inline const char *aim_advice(const aim_view_t *v, char *t, size_t n)
{
    const aim_find_t *a = v->a;
    if (v->waiting) return "One moment";
    if (!v->live && a->state == AIM_NONE) return "Analog is not running";
    if (a->close) return "Very near: look round you";
    if (!v->headed) return "The goggles do not tell which way they point";
    if (a->state == AIM_KEPT) {
        const int min = (int)((v->now - a->kept.ms) / 60000);
        if (min < 1) return a->kept.from == AIM_FLIGHT ? "You looked this way before the picture went" : "The signal was strongest this way";
        snprintf(t, n, a->kept.from == AIM_FLIGHT ? "You looked this way before the picture went, %d min ago" : "The signal was strongest this way, %d min ago", min);
        return t;
    }
    if (a->state == AIM_LIVE) return !v->fine ? "Roughly there. Another turn makes it better" : !v->ahead ? "Turn until the frame is in the middle"
                                     : v->wide ? "Probably this way: lift the goggles, walk, look again" : "Straight ahead: lift the goggles and walk this way";
    if (!v->f->heard) return "Nothing heard yet";
    if (v->waves && !v->vain) return "Look slowly far to the left, then to the right";
    if (!v->waves && a->seen < AIM_SEEN) return "Turn round once, slowly, with your whole body";
    return "No clear direction: turn again, or try another spot";
}
#define AIM_FOOT "Not a compass: about this way"
static inline const char *aim_keys(const aim_view_t *v)
{
    return v->sound ? "OK  sound off  \xc2\xb7  LEFT  reset  \xc2\xb7  BACK  close" : "OK  sound on  \xc2\xb7  LEFT  reset  \xc2\xb7  BACK  close";
}

static inline void aim_draw_card(tg_ui *ui, const aim_view_t *v)
{
    char t[160];
    const int heard = v->live ? v->f->heard : FIND_NOTHING;
    aim_wipe(ui, (aim_box_t){ AD2_X, AD2_Y, AD2_X + AD2_W, AD2_Y + AD2_H });
    tg_ui_rect(ui, AD2_X, AD2_Y, AD2_W, AD2_H, 28, FD_CARD);
    tg_ui_outline(ui, AD2_X, AD2_Y, AD2_W, AD2_H, 28, 1, FD_EDGE);

    tg_ui_text(ui, TG_FONT_STRONG, AD2_X + 30, AD2_Y + 18, aim_advice(v, t, sizeof t), FD_VALUE);
    if (heard) snprintf(t, sizeof t, "%d dB", (int)lrintf(v->f->db));
    else snprintf(t, sizeof t, "--");
    tg_ui_text(ui, TG_FONT_STRONG, AD2_X + AD2_W - 30 - tg_ui_text_width(ui, TG_FONT_STRONG, t), AD2_Y + 18, t, heard ? FD_VALUE : FD_CAPTION);

    /* how far it is to a direction: a bar, or without the phases 24 pieces, those looked at; with a direction, or very near, the signal's bar */
    const int x = AD2_X + 30, w = AD2_W - 60, y = AD2_Y + 66;
    const int none = v->a->state == AIM_NONE && !v->a->close;
    if (none && !v->waves) {
        for (int s = 0; s < AIM_SECTORS; s++)
            tg_ui_rect(ui, x + s * w / AIM_SECTORS, y, w / AIM_SECTORS - 6, 14, 4, s < v->a->seen ? finder_color(heard) : FD_DIM);
    } else {
        tg_ui_rect(ui, x, y, w, 14, 6, FD_DIM);
        const int fill = heard ? (int)((none ? v->way : finder_near(v->f->db)) * w) : 0;
        if (fill > 12) tg_ui_rect(ui, x, y, fill, 14, 6, finder_color(heard));
    }

    const int foot = AD2_Y + AD2_H - 46;
    tg_ui_text(ui, TG_FONT_SMALL, AD2_X + 30, foot, AIM_FOOT, FD_CAPTION);
    const char *keys = aim_keys(v);
    tg_ui_text(ui, TG_FONT_SMALL, AD2_X + AD2_W - 30 - tg_ui_text_width(ui, TG_FONT_SMALL, keys), foot, keys, FD_CAPTION);
}
#endif
