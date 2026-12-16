/*
 * The goggles' wall clock across power-offs (Tangzlol-FPV Mod).
 *
 * The goggles have no battery-backed clock (no /dev/rtc, checked on 01.00.1600): every boot
 * starts at the same old time and only DJI's own links (an O4 aircraft, DJI Fly) or a host set
 * it. Recordings made in between got dates before the files already on the card. The session
 * saves the time about once a minute; at the next start a clock that is behind the saved time
 * is moved up to it. That keeps it from going back, it does not make it right: the time the
 * goggles were off is still missing. A host (the web installer) sets the real time.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#include <errno.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

#include "tgd.h"

#define CLOCK_SAVE_MS 60000
/* a saved time further ahead than this is not one this clock ever had: left alone */
#define CLOCK_AHEAD_MAX (10LL * 365 * 86400)

long long tgd_clock_floor(long long now, long long saved) {
    if (saved <= now || saved - now > CLOCK_AHEAD_MAX) return now;
    return saved;
}

static void clock_path(char *out, size_t n) { tgc_join(out, n, TG_PATH_STATE, TG_FILE_CLOCK); }

void tgd_clock_restore(void) {
    char p[TGC_PATH_MAX];
    clock_path(p, sizeof p);
    long saved = tgc_read_long(p, 0);
    long long now = (long long)time(NULL), to = tgd_clock_floor(now, saved);
    if (to == now) return;
#ifdef TG_HOST
    tgc_log('I', "tgd", "clock: would move from %lld to the saved %lld (host build: left)", now, to);
#else
    struct timeval tv = { .tv_sec = (time_t)to, .tv_usec = 0 };
    if (settimeofday(&tv, NULL) < 0)
        tgc_log('W', "tgd", "clock: cannot move up to the saved time: %s", strerror(errno));
    else
        tgc_log('I', "tgd", "clock: was %lld s behind the last saved time; moved up to it", to - now);
#endif
}

void tgd_clock_save(int now_too) {
    static int64_t last;
    int64_t mono = tgc_mono_ms();
    if (!now_too && last && mono - last < CLOCK_SAVE_MS) return;
    last = mono;
    char p[TGC_PATH_MAX];
    clock_path(p, sizeof p);
    if (tgc_write_long(p, (long)time(NULL)) < 0) tgc_log('W', "tgd", "clock: cannot save the time");
}
