// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (c) 2026 Tangzlol_FPV (Tangzlol-FPV Mod analog, a fork of tinkerglass)
/*
 * Four antennas against another transmitter on the channel (setting block_others, off by default).
 *
 * mrc4.c weighs each antenna by how well it hears, and whoever is loudest is the picture. The same four weights can be
 * chosen so that what another transmitter puts on the four antennas adds up to nothing, while ours does not: it only has
 * to be somewhere else than ours, by a few degrees or by its reflections. The sum over the samples stays mrc4.c's; only
 * where its weights come from is new, 2048 samples (0.13 ms) at a time, from every 16th of them:
 *
 * - An FM transmitter's wave has a constant size. Weights whose sum has one hear one transmitter alone, and they are found
 *   by turns: take the sum, make its size constant, fit the four antennas to that by least squares (least squares constant
 *   modulus). The turns begin where our transmitter was 0.13 ms ago.
 * - Two are followed at once, ours and the strongest other one. Without the second, whoever is there while ours fades would
 *   be taken for it.
 * - A transmitter has a camera: the tips of its syncs follow each other, a line apart. A burst has none, so it is nulled like
 *   anybody else, but it never counts as somebody who is there, neither as ours nor as another one.
 * - Who is who: by where each was, from one piece to the next, and by our camera's lines. A camera's lines come as evenly as
 *   its crystal swings: from the fields that were decoded, one can tell to some samples where its line syncs fall, for some
 *   three seconds without a field (measured: 1.7 samples rms after 2.5 s). What has a sync there is ours, whatever it was taken
 *   for, and a change-over that was wrong is taken back within some lines, or when ours comes back after having been gone.
 * - Gone for longer: who comes beside the other one is ours. When that does not hold (its lines do not go on from ours, as
 *   far as they are still known), the other one is tried for some fields. After ten seconds what is shown is ours.
 * - Nobody else there: every antenna by its own strength, as mrc4.c.
 * - Ours silent for a second and the other one there: the other one's picture, as without all this, until ours is back.
 *
 * What it cannot do: two transmitters in one direction with no reflections, one so strong that a receiver is overdriven, and
 * more than one other transmitter only in part. The one that is there first, or the stronger one at the start, is "ours".
 */
#ifndef ANALOG_NULL4_H
#define ANALOG_NULL4_H
#include <stdint.h>

typedef struct { float r, i; } n4_t;

/* A camera's lines, as the decoder told them (null4_lines) */
typedef struct {
    uint32_t line0;             /* where a field's line 0 began, in the stream's samples, */
    double over;                /* and so much of a sample later */
    double line, v[3];          /* a line's length; the variances of the place, of both together, and of the length */
    float field, sync;
    int told;                   /* fields that told it, going on from each other */
    int votes;                  /* lines in a row that say the other one is this camera; -1: the last one said ours is */
    int run, there;             /* lines that fitted the other one since one did not; and they did not fit what was to go out: the other one did instead */
    int unlike;                 /* lines that did not fit the other one since one did */
    int seen;                   /* lines seen in what is taken for ours, less those that were not, lately */
    uint32_t sight;             /* samples since they were */
} null4_cam_t;

typedef struct {
    n4_t p[2][4];               /* what ours [0] and the other one [1] put on the four antennas */
    int known;                  /* 0: nothing yet, 1: ours, 2: both */
    int heard[2];               /* in the last piece */
    uint32_t silent[2];         /* samples since each was heard */
    uint32_t again[2];          /* and samples for which it was, without a gap */
    int tips[2]; uint32_t tip[2];       /* lines whose sync's tips followed each other, less those whose did not; and where the last one was */
    uint32_t without;           /* samples since ours was there, or anybody with a camera in its name */
    int came;                   /* the other one was not there before those */
    int shown;                  /* 1: the other one's picture goes out */
    int other;                  /* the one in the other one's name is known to be another one */
    uint32_t stays;             /* samples for which it was heard alone while that was not so */
    /* Cameras: [0] ours; [1] the one that is decoded now, when it is not that: ours switched on anew, or another one while ours is gone; [2] the other one's, when
     * it was decoded: it was shown, or was taken for ours */
    null4_cam_t cam[3];
    int sure;                   /* ours was decoded once, for some fields */
    int deaf;                   /* fields */
    int strange;                /* fields of another camera than ours */
    int doubt, trying, tried;   /* the other one is to be shown; it is, for a trial; it was, and was not ours */
    uint32_t trial;             /* samples the trial has lasted */
    float edge;                 /* before the lines are known: above 0 while the other one is the stronger */
    int8_t W[8];                /* the last weights */
    float ant[4];               /* each antenna's power in the last piece, as mrc4_t's p of a frame */
} null4_t;

/* For the log, summed until it is taken */
typedef struct {
    unsigned pieces;            /* of 0.13 ms */
    unsigned with;              /* those with another transmitter heard beside ours */
    unsigned silent;            /* those without ours */
    unsigned shown;             /* those with the other one's picture */
    unsigned turned;            /* change-overs taken back or made by the lines */
    double level;               /* dB of the other one over ours, summed over `with` */
} null4_log_t;

void null4_reset(null4_t *m);

/* Our picture's lines, once a field from the decoder: line 0 of a field began at `line0`, a line and a field are that many
 * samples long, the sync's tip lies `sync` radians a sample under the blanking level */
void null4_lines(null4_t *m, uint32_t line0, float line, float field, float sync);

/* The weights for the n samples s (as mrc4.h's) that begin at `pos` in the stream, into m->W */
void null4_weights(null4_t *m, const int8_t *s, int n, uint32_t pos, int dc, null4_log_t *log);

/* So many samples are missing before the next ones */
void null4_gap(null4_t *m, uint32_t lost);

/* As mrc4_iq: a frame's combined samples */
void null4_iq(null4_t *m, const int8_t *s, int n, uint32_t pos, int dc, int16_t *yi, int16_t *yq, null4_log_t *log);
#endif
