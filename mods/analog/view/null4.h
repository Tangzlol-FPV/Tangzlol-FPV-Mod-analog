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
 * - A transmitter has a camera: the tips of its syncs follow each other, a line apart, as evenly as its crystal swings. Sixteen of them in a row (1 ms) are a
 *   camera, and then its lines are followed, from piece to piece, to a sample or two; for some three seconds one can tell where they will be (measured: 1.7 samples
 *   rms after 2.5 s). Where its fields begin is seen at the first field sync. A burst has nothing of that: beside ours it is
 *   nulled like anybody else, and it is never another pilot. Heard alone for 20 ms it gets ours' name, until somebody with a camera comes.
 * - Do no harm: as long as there is no proof that there are two cameras on the channel, whoever has one is ours, at once, in whose name ever it was found, and
 *   nothing with a camera is ever held back.
 * - The proof: two cameras, seen in the same pieces for 5 ms, whose lines are too far apart for an echo (100 samples) or whose field syncs are in other lines (less than
 *   nine apart that is said some fields later, unless both were known before, as a new echo's may seem to begin too late). It is about that other one, and it ends as soon
 *   as that one was not seen for 6 ms, or has the lines and fields of ours.
 * - Who is who: by the lines and the field syncs of the two, piece by piece, also when both are in one place; by where each was when those do not say it. Who comes
 *   beside the other one is ours. A camera that was there for a tenth of a second is remembered when it is gone, and who was ours first is ours again when its lines and its
 *   field syncs go on from where they were, by the direct way or by one that is up to 0.6 km longer.
 * - A camera that is known is followed by its lines in what hardly sounds like a transmitter any more.
 * - Nobody else there: every antenna by its own strength, as mrc4.c.
 * - Ours gone for a quarter of a second and the other one there: the other one's picture, as without all this, until ours is back. Without the proof it is shown at once.
 *
 * What it cannot do: two transmitters in one direction with no reflections, one so strong that a receiver is overdriven, and
 * more than one other transmitter only in part. The one that is there first is "ours", or the stronger one at the start, which is until our camera was seen for 60 ms
 * in all. Who came on only while ours was off, and has never been seen beside it, takes its name: nobody can tell then, but the pilot. It has it again when it goes and comes back within
 * some 40 s, also when ours was switched on anew meanwhile. An echo by a way that is over 2 km longer is another camera to it.
 */
#ifndef ANALOG_NULL4_H
#define ANALOG_NULL4_H
#include <stdint.h>

#define NULL4_LEFT 8
typedef struct { float r, i; } n4_t;

/* A camera, known by its lines */
typedef struct {
    uint32_t line0;             /* where one of its lines began, in the stream's samples, */
    double over;                /* and so much of a sample later */
    float late;                 /* how much later than they had to its lines come, lately */
    double line, v[3];          /* a line's length; the variances of the place, of both together, and of the length */
    float sync;                 /* radians a sample that its sync's tip lies under the blanking level. 0: nobody is known */
    float field; uint32_t field0, longs;        /* lines a field has (0: not known), and where one began; where a line began with a long pulse */
    int pulses, strikes;        /* such lines seen where they had to be since it was found, or found again; and how many were not, in a row */
    int asked;                  /* whether it is one that was here before, since its fields are known: once, and twice or answered */
    int seen;                   /* lines that were where they had to be, less twice those that were not, lately */
    uint32_t sight;             /* samples since these were enough for a camera */
    uint32_t mine;              /* samples since this camera became ours, seen or not. 0: it never was */
    int beside;                 /* it was seen beside ours: it is another pilot's. 1: it is so now; 2: it was so before */
} null4_cam_t;

typedef struct {
    n4_t p[2][4];               /* what ours [0] and the other one [1] put on the four antennas */
    int known;                  /* 0: nothing yet, 1: ours, 2: both */
    int heard[2];               /* in the last piece */
    uint32_t silent[2];         /* samples since each was heard */
    uint32_t again[2];          /* and samples for which it was, without a gap */
    null4_cam_t cam[2];         /* ours, and the other one's */
    null4_cam_t left[NULL4_LEFT];       /* cameras that had one of the names, and what they were */
    int tips[2], lines[2]; uint32_t tip[2], start[2]; float fall[2];    /* a camera that is not known yet: lines whose syncs follow each other, less those that do
                                 * not; how many lines went by, where the last one and the first one began, and how far they fall */
    int votes;                  /* lines in a row that say the two have each other's names */
    uint32_t both;              /* samples for which two cameras were seen at once */
    int held;                   /* the proof that there are two: they were seen at once, and the other one was followed since then without a gap */
    int apart;                  /* and that further apart than any echo comes: they are two for good, also while their lines pass each other */
    int wrong;                  /* who was ours first has the other one's name, or another pilot ours, */
    int alone;                  /* and nobody else is there */
    uint32_t stays;             /* samples for which the other one was heard alone, and was no camera that is known */
    uint32_t without;           /* samples since ours was there */
    int shown;                  /* 1: the other one's picture goes out */
    uint32_t sure; float edge;  /* samples for which ours was seen; at the start: above 0 while the other one is the stronger */
    int8_t W[8];                /* the last weights */
    float ant[4];               /* each antenna's power in the last piece, as mrc4_t's p of a frame */
} null4_t;

/* For the log, summed until it is taken */
typedef struct {
    unsigned pieces;            /* of 0.13 ms */
    unsigned with;              /* those with something else heard beside ours: a transmitter, a burst, an echo of ours */
    unsigned silent;            /* those without the one that has ours' name */
    unsigned shown;             /* those with another pilot's picture, as far as one can tell */
    unsigned turned;            /* names or waves exchanged: by the lines, by who was first, or because one was heard alone for 20 ms */
    double level;               /* dB of the other one over ours, summed over `with` */
} null4_log_t;

void null4_reset(null4_t *m);

/* The picture that goes out is another pilot's, as far as one can tell. An echo of ours in the other one's name is not */
static inline int null4_other(const null4_t *m) { return m->shown && m->cam[1].beside; }

/* The weights for the n samples s (as mrc4.h's) that begin at `pos` in the stream, into m->W */
void null4_weights(null4_t *m, const int8_t *s, int n, uint32_t pos, int dc, null4_log_t *log);

/* So many samples are missing before the next ones */
void null4_gap(null4_t *m, uint32_t lost);

/* As mrc4_iq: a frame's combined samples */
void null4_iq(null4_t *m, const int8_t *s, int n, uint32_t pos, int dc, int16_t *yi, int16_t *yq, null4_log_t *log);
#endif
