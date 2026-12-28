// SPDX-License-Identifier: AGPL-3.0-or-later
/* waves — how a signal lies across the headset's antennas, from the picture's program (view/view.c, view/hud.c) to the
 * direction page of the mod tangzlol_finder (Tangzlol-FPV Mod). The two fold-out antennas, A2 on the left and A3 on the right, hear one wave one after
 * the other unless it comes from straight ahead: the phase between them says how much (its aim_wave.h). The combining of the four
 * antennas measures it for each frame anyway: the radio's own (hook/cp_mrc4.h), which sends its weights along with the picture, or
 * the goggles' (view/mrc4.h) where they get the raw stream of all four.
 * No system calls, for the host test. */
#ifndef ANALOG_WAVES_H
#define ANALOG_WAVES_H

#include <math.h>
#include <stdint.h>
#include <string.h>

#define WAVES_SOCKET "analog/wave.sock"         /* in the run directory; there while the direction finder is open */
#define WAVES_MAGIC 0x31564157u                 /* "WAV1" */
#define WAVES_CELL_US 20000
#define WAVES_RING 32
#define WAVES_MOST WAVES_RING                   /* cells in a message, one message every 200 ms: ten, more after one that was late */

/* About 20 ms. The pairs are A3, R0 and R1, each against A2. re, im: 32767 where the two are alike, less with noise; their angle is
 * the phase. db: R0 R1 A2 A3, in tenths, the gain taken off (view.c's signal_db) */
typedef struct { uint64_t t_us; int16_t re[3], im[3], db[4]; int8_t gain; uint8_t frames, spare[2]; } waves_cell_t;
typedef struct { uint32_t magic, n; waves_cell_t cell[WAVES_MOST]; } waves_msg_t;
_Static_assert(sizeof(waves_cell_t) == 32, "waves_cell_t layout");

/* The radio's weights (IQP_IQ8_MRC4_WEIGHT): one comes with each frame, eight frames in a row have all. A weight is the conjugate of
 * what cr and ci are below, and all eight are to one scale. 1: the last of eight, whole. All of them zero: a hook that sends none */
typedef struct { int8_t w[8]; uint8_t n; uint16_t seq; } waves_set_t;
static inline int waves_set(waves_set_t *s, uint16_t seq, int8_t w, float cr[4], float ci[4])
{
    const unsigned i = seq & 7u;
    if (i && (s->n != i || seq != (uint16_t)(s->seq + 1))) { s->n = 0; return 0; }
    s->w[i] = w;
    s->seq = seq;
    s->n = (uint8_t)(i + 1);
    if (i < 7) return 0;
    int any = 0;
    for (int a = 0; a < 4; a++) { cr[a] = s->w[2 * a]; ci[a] = -(float)s->w[2 * a + 1]; any |= s->w[2 * a] | s->w[2 * a + 1]; }
    return any != 0;
}

typedef struct { float re[3], im[3], p[4]; int n; uint64_t first, last; } waves_sum_t;

/* A frame: each antenna's correlation with one of the four, whichever it is and to any scale (cr, ci), and its power (p), a sum over
 * `samples` samples of int8 I and Q; when it came, and its gain in dB. 1: a cell is full, *o */
static inline int waves_add(waves_sum_t *s, const float cr[4], const float ci[4], const float p[4], int samples, uint64_t t_us, int gain, waves_cell_t *o)
{
    static const int A[3] = { 3, 0, 1 };
    if (samples <= 0) return 0;
    /* the power of the one they are all held against, to the same scale: no other antenna has more in common with it than itself */
    float most = 0;
    for (int a = 0; a < 4; a++) if (p[a] > 0) most = fmaxf(most, (cr[a] * cr[a] + ci[a] * ci[a]) / p[a]);
    if (s->n && (t_us < s->last || t_us - s->last > 5 * WAVES_CELL_US)) s->n = 0;       /* the stream stood still */
    if (!s->n) { memset(s, 0, sizeof *s); s->first = t_us; }
    s->last = t_us;
    s->n++;
    for (int i = 0; i < 3; i++) {
        const int a = A[i];
        const float size = most * sqrtf(p[a] * p[2]);
        if (!(size > 0)) continue;
        s->re[i] += (cr[a] * cr[2] + ci[a] * ci[2]) / size;
        s->im[i] += (ci[a] * cr[2] - cr[a] * ci[2]) / size;
    }
    const float each = powf(10, -(float)gain / 10) / (float)samples;
    for (int a = 0; a < 4; a++) s->p[a] += p[a] * each;
    if (t_us - s->first < WAVES_CELL_US) return 0;
    *o = (waves_cell_t){ .t_us = s->first + (t_us - s->first) / 2, .gain = (int8_t)gain, .frames = (uint8_t)(s->n > 255 ? 255 : s->n) };
    for (int i = 0; i < 3; i++) {
        const float k = 32767.0f / (float)s->n, re = s->re[i] * k, im = s->im[i] * k;
        o->re[i] = (int16_t)lrintf(re > 32767 ? 32767 : re < -32767 ? -32767 : re);
        o->im[i] = (int16_t)lrintf(im > 32767 ? 32767 : im < -32767 ? -32767 : im);
    }
    for (int a = 0; a < 4; a++) {               /* full scale 128, as signal_db */
        const float db = s->p[a] > 0 ? 10 * log10f(s->p[a] / (float)s->n / (128.0f * 128.0f)) - 30 : -200;
        o->db[a] = (int16_t)lrintf(10 * (db < -200 ? -200 : db));
    }
    s->n = 0;
    return 1;
}

/* From the thread that has the samples to the HUD's, which sends them: one writer, one reader. Full: the newest is dropped */
typedef struct { waves_cell_t cell[WAVES_RING]; unsigned put, taken; } waves_ring_t;
static inline void waves_put(waves_ring_t *r, const waves_cell_t *c)
{
    const unsigned put = r->put;
    if (put - __atomic_load_n(&r->taken, __ATOMIC_ACQUIRE) >= WAVES_RING) return;
    r->cell[put % WAVES_RING] = *c;
    __atomic_store_n(&r->put, put + 1, __ATOMIC_RELEASE);
}
static inline void waves_take(waves_ring_t *r, waves_msg_t *m)
{
    const unsigned put = __atomic_load_n(&r->put, __ATOMIC_ACQUIRE);
    unsigned at = r->taken;
    memset(m, 0, sizeof *m);
    m->magic = WAVES_MAGIC;
    while (at != put && m->n < WAVES_MOST) m->cell[m->n++] = r->cell[at++ % WAVES_RING];
    __atomic_store_n(&r->taken, at, __ATOMIC_RELEASE);
}
#endif
