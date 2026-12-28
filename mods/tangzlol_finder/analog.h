// SPDX-License-Identifier: AGPL-3.0-or-later
/* analog — what Analog FPV (the mod `analog`) sends to this one and takes from it: datagrams through sockets in its run directory
 * (dgram.h), and one file there. Copies of its own definitions (its finder.h, waves.h, aim.h and beep.h). Each begins with a number
 * of its own, so what has another layout is taken for nothing at all, on both sides. */
#ifndef FINDER_ANALOG_H
#define FINDER_ANALOG_H

#include <math.h>
#include <stdint.h>

/* Five times a second from the program that draws its picture, as long as this socket is there; its signal alarm is silent
 * meanwhile, as the finder beeps itself */
#define FINDER_SOCKET "analog/finder.sock"
#define FINDER_MAGIC 0x31444e46u                /* "FND1" */
#define FINDER_NO_DB (-128)
typedef struct {
    uint32_t magic;
    int16_t db;                 /* the strongest antenna's level; FINDER_NO_DB: no frame yet */
    uint8_t lines;              /* %, the last second's lines on time: a picture, whoever's it is */
    uint8_t four;               /* ant[] says each antenna's */
    int8_t ant[4];              /* dB as db: R0, R1 (the crossed pair in the middle), A2 (left), A3 (right); FINDER_NO_DB: not received */
    char channel[4];
} finder_sample_t;

/* How the signal lies across the headset's antennas: a message every 200 ms, as long as this socket is there and Analog FPV receives with
 * all four. The two fold-out ones, A2 on the left and A3 on the right, hear one wave one after the other unless it comes from
 * straight ahead: the phase between them says how much (aim_wave.h). A cell is about 20 ms; the pairs are A3, R0 and R1, each against
 * A2. re, im: 32767 where the two are alike, less with noise; their angle is the phase. db: R0 R1 A2 A3, in tenths */
#define WAVES_SOCKET "analog/wave.sock"
#define WAVES_MAGIC 0x31564157u                 /* "WAV1" */
#define WAVES_MOST 32                           /* ten, more after one that was late */
typedef struct { uint64_t t_us; int16_t re[3], im[3], db[4]; int8_t gain; uint8_t frames, spare[2]; } waves_cell_t;
typedef struct { uint32_t magic, n; waves_cell_t cell[WAVES_MOST]; } waves_msg_t;

/* The last direction, for when nothing is heard any more: a file that Analog FPV writes when the picture goes, and this mod when its
 * direction page closes. Headings have no fixed zero and drift: it counts only while Analog FPV runs, whose service keeps the zero and
 * removes the file when it comes and when it goes, and it is not believed for longer than AIM_KEEP_MS */
#define AIM_FILE "analog/aim.dir"
#define AIM_MAGIC 0x314d4941u                   /* "AIM1" */
#define AIM_KEEP_MS (30 * 60000)
/* from AIM_FLIGHT: where the pilot looked while the signal was at its best in the last seconds with a picture. Nobody turns
 * all round in flight, so that is all there is to know; AIM_FINDER: found by this mod */
enum { AIM_FLIGHT = 1, AIM_FINDER };
typedef struct { uint32_t magic; int32_t from; int64_t ms; float dir, err, db; } aim_kept_t;
static inline int aim_kept_ok(const aim_kept_t *k, int64_t now)
{
    return k->magic == AIM_MAGIC && isfinite(k->db) && (k->from == AIM_FLIGHT || k->from == AIM_FINDER) && k->ms >= 0 && k->ms <= now && now - k->ms <= AIM_KEEP_MS
        && k->dir >= -180 && k->dir <= 180 && k->err >= 0 && k->err <= 180;       /* no NaN passes */
}

/* To its library in DJI's UI, the only one that can use the buzzer: played at once, and once. So who sends has to keep the
 * time, and a program that dies is silent */
#define BEEP_SOCKET "analog/beep.sock"
#define BEEP_MAX 6
#define BEEP_MAGIC 0x50454231u                  /* "1BEP" */
typedef struct { uint16_t hz; uint8_t duty, ms; } beep_note;        /* duty in %, how loud; 0: a rest */
typedef struct { uint32_t magic, n; beep_note note[BEEP_MAX]; } beep_msg;
#endif
