// SPDX-License-Identifier: AGPL-3.0-or-later
/* aim — the last direction before the picture went (Tangzlol-FPV Mod): where the pilot looked while the signal was strong, kept for
 * the mod tangzlol_finder, which shows it when nothing is heard any more and keeps its own there (its analog.h has a copy of the
 * file's part; test/finder_mod.test.ts holds the two together).
 *
 * Headings are degrees, right is plus. They have no fixed zero (tg_hub.h) and drift: only differences count.
 * No system calls, for the host test. */
#ifndef ANALOG_AIM_H
#define ANALOG_AIM_H

#include <math.h>
#include <stdint.h>
#include <string.h>

#define AIM_RAD 0.01745329252f

typedef struct { int64_t ms; float yaw, db; } aim_look_t;

static inline float aim_turn(float deg)         /* to -180 .. 180 */
{
    deg = fmodf(deg, 360);
    return deg > 180 ? deg - 360 : deg <= -180 ? deg + 360 : deg;
}

#define AIM_FILE "analog/aim.dir"       /* in the run directory; it does not outlive the radio's service (view/service.c) */
#define AIM_MAGIC 0x314d4941u           /* "AIM1" */
#define AIM_KEEP_MS (30 * 60000)        /* the heading drifts: older than this it says nothing */
enum { AIM_FLIGHT = 1, AIM_FINDER };
/* from AIM_FLIGHT: where the pilot looked while the signal was at its best in the last seconds with a picture. Nobody turns
 * all round in flight, so that is all there is to know; AIM_FINDER: found by the finder's direction page */
typedef struct { uint32_t magic; int32_t from; int64_t ms; float dir, err, db; } aim_kept_t;

static inline int aim_kept_ok(const aim_kept_t *k, int64_t now)
{
    return k->magic == AIM_MAGIC && isfinite(k->db) && (k->from == AIM_FLIGHT || k->from == AIM_FINDER) && k->ms >= 0 && k->ms <= now && now - k->ms <= AIM_KEEP_MS
        && k->dir >= -180 && k->dir <= 180 && k->err >= 0 && k->err <= 180;       /* no NaN passes */
}

#define AIM_TRAIL 100           /* looks with a picture, five a second */
#define AIM_TRAIL_MS 20000
#define AIM_TRAIL_FEW 25
#define AIM_GONE 5              /* looks without a picture in a row: a second, longer than a tear */
typedef struct { aim_look_t look[AIM_TRAIL]; unsigned n; int gone, told; } aim_trail_t;

/* The heading of the strong looks up to `now`; 0: too few, or the pilot looked everywhere */
static inline int aim_trail_dir(const aim_trail_t *t, int64_t now, aim_kept_t *out)
{
    const unsigned n = t->n < AIM_TRAIL ? t->n : AIM_TRAIL;
    float best = -1000;
    unsigned k = 0;
    double c = 0, s = 0, all = 0;
    for (unsigned i = 0; i < n; i++) if (now - t->look[i].ms <= AIM_TRAIL_MS) { k++; if (t->look[i].db > best) best = t->look[i].db; }
    if (k < AIM_TRAIL_FEW) return 0;
    for (unsigned i = 0; i < n; i++) {
        if (now - t->look[i].ms > AIM_TRAIL_MS) continue;
        const double w = pow(10, (t->look[i].db - best) / 10);
        c += w * cos(t->look[i].yaw * AIM_RAD); s += w * sin(t->look[i].yaw * AIM_RAD); all += w;
    }
    const double r = hypot(c, s) / all;
    if (r < 0.7) return 0;
    const double spread = sqrt(r < 1 ? -2 * log(r) : 0) / AIM_RAD;
    *out = (aim_kept_t){ AIM_MAGIC, AIM_FLIGHT, now, (float)(atan2(s, c) / AIM_RAD), (float)(spread < 25 ? 25 : spread), best };
    return 1;
}

/* A look, five a second; headed: `yaw` is known. 1: the picture has just been lost and *out says where to look */
static inline int aim_trail_look(aim_trail_t *t, int64_t ms, int headed, float yaw, float db, int picture, aim_kept_t *out)
{
    if (picture) {
        t->gone = t->told = 0;
        if (headed && isfinite(yaw) && isfinite(db)) t->look[t->n++ % AIM_TRAIL] = (aim_look_t){ ms, aim_turn(yaw), db };
        return 0;
    }
    if (t->told || ++t->gone < AIM_GONE) return 0;
    t->told = 1;
    return aim_trail_dir(t, ms, out);
}
#endif
