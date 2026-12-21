// SPDX-License-Identifier: AGPL-3.0-or-later
/* dclock.c: the goggles' date, put back into the clock DJI keeps in its 2.4 GHz module (Tangzlol-FPV Mod).
 *
 * The Goggles 3 have no RTC chip: dji_sys stores the time in the 2.4 GHz module ("TIME_SYNC: sync time to GFSK
 * success" in its log) and reads it back at boot ("recover utc from GFSK success"), as measured by Dmitrii
 * Galantsev for tinkerglass-mod-clock on fw 01.00.1600. gfsk_quiet() holds that module in reset while analog is
 * on, so the time it keeps is (inferred, not yet measured) lost and every later boot starts at a wrong date. Once the module's agent runs
 * again, dclock_set() sends DJI's own set-date message (dji_sys's sys_event_set_date, 00/4a) with the system's
 * time, and dji_sys writes it to the module.
 *
 * The message part is ported, with changes made for this fork in December 2026, from tinkerglass-mod-clock
 * src/clock.c (AGPL-3.0-or-later, Dmitrii Galantsev,
 * https://github.com/dmitrii-galantsev/tinkerglass-mod-clock): the payload, the duss_shell route through the
 * agent's channel 0x0e03, the shared config put back and duss_shell's flock files removed. */
#ifndef ANALOG_DCLOCK_H
#define ANALOG_DCLOCK_H

#include <stddef.h>

#define TZ_DATE_SHELL        "/system/bin/duss_shell"
#define TZ_DATE_CONFIG       "/data/dji/duss_shell.conf"
#define TZ_DATE_TMP          "/tmp"
#define TZ_DATE_FLOCK_PREFIX "dji_mb_ctrl_"
#define TZ_DATE_FLOCK_SUFFIX ".flock"
#define TZ_DATE_CONFIG_MAX   1024
#define TZ_DATE_TARGET_HOST  "0x0e03"      /* dji_gfsk_agent's channel: refused while the agent is stopped */
#define TZ_DATE_REMOTE_HOST  "0x1c01"
#define TZ_DATE_CMD_SET      "0x0"
#define TZ_DATE_CMD_ID       "0x4a"
#define TZ_DATE_RUN_MS       8000          /* one duss_shell call */
#define TZ_DATE_LEAD_MS      200           /* measured: msg_send reaches dji_sys about 0.2 s after it starts */
#define TZ_DATE_OFFSET_MAX   840           /* minutes east or west of UTC */
#define TZ_DATE_YEAR_MIN     2024          /* an earlier system time is not one to keep */
#define TZ_DATE_YEAR_MAX     2099
#define TZ_DATE_AGENT_PROP   "init.svc.dji_gfsk_agent"
#ifndef TZ_DATE_AGENT_MS                  /* the host test waits less */
#define TZ_DATE_AGENT_MS     15000         /* the agent back after gfsk_back() */
#endif
#ifndef TZ_DATE_SETTLE_MS                  /* the host test waits less */
#define TZ_DATE_SETTLE_MS    1500          /* measured: its channel answered within 0.9 s of leaving analog */
#endif
#define TZ_DATE_TRIES        3
#ifndef TZ_DATE_RETRY_MS                  /* the host test waits less */
#define TZ_DATE_RETRY_MS     1500
#endif
#define TZ_DATE_TOLERANCE_S  2             /* the clock read back after a set */
#define TZ_DATE_READBACK_TRIES 5
#define TZ_DATE_READBACK_MS  500
#define TZ_DATE_ALARM_S      100           /* the detached set's limit: every wait above, and room to spare */
#define TZ_DATE_LOCK         "date.lock"   /* in TG_PATH_ANALOG_DIR: one set at a time */
#define TZ_DATE_RESULT       "date.status" /* in TG_PATH_ANALOG_DIR: the last outcome, for a look over ADB */
#define TZ_DATE_PENDING      "date.pending" /* in TG_PATH_ANALOG_DIR: the module was held in reset, not set since */

/* The 9-byte payload: year (LE16), month, day, hour, minute, second in local time, the offset in minutes east of
 * UTC (LE16). 0, or -1 for a time or offset out of range. */
int dclock_payload(long long epoch_s, int offset_min, unsigned char out[9]);

/* Sets DJI's date to epoch_ms (right at the call) and offset_min (whole hours kept), waiting first for the
 * module's agent when wait_agent (else refused at once without it), and reads the clock back. *sent (may be NULL):
 * the second that went out. 0, or -1 with the reason in err. A stale system time (a boot's old date, tgd's floor
 * after a power-off in analog) cannot be told from a right one: it is set as it is, and a host corrects it. */
int dclock_set(long long epoch_ms, int offset_min, int wait_agent, long long *sent, char *err, size_t n);

/* `analog_view set-date [--epoch=MS --offset=MIN] [--wait]`: the system's time and zone without the two. One at a
 * time (TZ_DATE_LOCK); a stop signal or the alarm ends it with the shared config put back. Writes the outcome to
 * TZ_DATE_RESULT and, on success, clears TZ_DATE_PENDING if it is still the mark it found and the agent runs. */
int dclock_cli(int argc, char **argv);

/* gfsk_quiet() is about to hold the module in reset: its time is lost until a set (TZ_DATE_PENDING, kept across
 * boots; a new token each time). */
void dclock_pending(void);

/* The detached `set-date` for gfsk_back(), when the module was held in reset since the last set. */
void dclock_after_gfsk(void);
#endif
