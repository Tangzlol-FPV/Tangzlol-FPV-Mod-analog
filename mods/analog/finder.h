// SPDX-License-Identifier: AGPL-3.0-or-later
/* finder — what the picture's program (view/hud.c) tells the mod tangzlol_finder five times a second, as long as its socket is there
 * (Tangzlol-FPV Mod). The signal alarm is silent meanwhile: the finder beeps by itself. That mod has a copy of this (its analog.h);
 * test/finder_mod.test.ts holds the two together. */
#ifndef ANALOG_FINDER_H
#define ANALOG_FINDER_H

#include <stdint.h>
#include "beep.h"

#define FINDER_SOCKET "analog/finder.sock"      /* in the run directory; it is there while the finder is open */
#define FINDER_MAGIC 0x31444e46u                /* "FND1" */
#define FINDER_NO_DB (-128)
typedef struct {
    uint32_t magic;
    int16_t db;                 /* analog.status's signal_db: the strongest antenna's; FINDER_NO_DB: no frame yet */
    uint8_t lines;              /* %, the last second's lines on time: a picture, whoever's it is */
    uint8_t four;               /* ant[] says each antenna's */
    int8_t ant[4];              /* dB as db, by mask bit R0 R1 A2 A3; FINDER_NO_DB: not received */
    char channel[4];
} finder_sample_t;

#define FIND_LINES_ON 55        /* % of the lines on time: from here on it is a picture */
#endif
