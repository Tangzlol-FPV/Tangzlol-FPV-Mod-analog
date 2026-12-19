// SPDX-License-Identifier: AGPL-3.0-or-later
/* The picture's settings from mod.json's config: the file the console and `tg config analog` write
 * (key=value, only the keys someone set). The viewer reads it at start and again every second. */
#ifndef ANALOG_SETTINGS_H
#define ANALOG_SETTINGS_H

#define SETTINGS_FILE "analog.conf"     /* in TG_PATH_CONFIG, as for every mod's config */

enum { PIC_SHAPE_43 = 0, PIC_SHAPE_169 = 1, PIC_SHAPE_2X = 2 };

/* Tangzlol-FPV Mod: antenna presets, named after the antennas they use. All four receivers stream and the goggles combine
 * (IQP_F_FOUR without CP offload); a preset weighs only its own (mrc4_t's use) and says where the two switches stay
 * (IQP_F_HEADBAND). Receivers: A0 and A1 the crossed pair in the middle, A2 left and A3 right, each with a switch between a
 * fold-out antenna and one in the headband (headband.h) */
enum {
    ANT_PRESET_NONE = 0,        /* combine says it */
    ANT_PRESET_FOLDOUTS,        /* the two fold-outs, left and right (A2, A3 on the fold-outs) */
    ANT_PRESET_MIDDLE,          /* the crossed pair in the middle (A0, A1) */
    ANT_PRESET_HEADBAND,        /* the two in the headband, left and right (A2, A3 on the headband) */
    ANT_PRESET_MIDDLE_HEADBAND, /* the crossed pair and the two in the headband (all four, A2, A3 on the headband) */
    ANT_PRESETS
};
/* the label in mod.json, the receivers combined (bit a: Aa), whether the switches are on the headband */
typedef struct { const char *label; unsigned use; int headband; } ant_preset_t;
extern const ant_preset_t ANT_PRESET[ANT_PRESETS];

typedef struct {
    int wide;           /* bandwidth: 20 MHz instead of 10 */
    int shape;          /* picture_shape: PIC_SHAPE_43 (1440x1080), PIC_SHAPE_169 (1920x1080), PIC_SHAPE_2X (1280x960) */
    int combine;        /* antennas: 0 the best one, 1 the best two combined, 2 all four combined */
    int preset;         /* antennas: ANT_PRESET_* (then combine is 2, without CP offload); ANT_PRESET_NONE: combine */
    int click_filter;   /* fm_cvbs_demod's CVBS_CLICK_*: off, single samples (despike), phase impulses */
    int channel_filter; /* four antennas: a low-pass on the combined I/Q before its phase (iqlp.h) */
    int steady_black;   /* each line takes the smoothed blanking level (fm_cvbs_demod's steady_black) */
    int temporal;       /* mix still parts of the picture with the frame before (field_calm) */
    int flywheel;       /* line and field flywheel (fm_cvbs_demod's flywheel) */
    int hold_lost;      /* lines with nothing of the picture left show the frame before's (field_calm) */
    int cp_offload;     /* four antennas: run MRC on Sparrow2 CP core (IQP_F_CP_OFFLOAD) */
    /* the reception HUD (hud.c), g3_analog_hud.h's G3H_* values */
    int hud_side, hud_vpos, hud_size;
} analog_settings_t;

/* Defaults for what the file does not say, or when there is no file */
void settings_read(const char *path, analog_settings_t *s);
void settings_apply(const analog_settings_t *s, int *despike, int *steady, int *calm, int *lowpass, int *flywheel, int *hold);
#endif
