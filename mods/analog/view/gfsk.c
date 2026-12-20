// SPDX-License-Identifier: AGPL-3.0-or-later
#include "gfsk.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#ifdef __ANDROID__
#include <sys/system_properties.h>
#endif
#include <unistd.h>
#include "../gen/tg_analog_contract.h"
#include "dclock.h"

#define AGENT     "dji.gfsk_agent_service"      /* 1 / 0: init starts / stops it */
#define AGENT_SVC "init.svc.dji_gfsk_agent"
#define AGENT_MS  500                           /* init kills it outright */

static int pin(const char *path, const char *v) {
    const int fd = open(path, O_WRONLY | O_CLOEXEC);
    const int ok = fd >= 0 && write(fd, v, 1) == 1;
    if (!ok) fprintf(stderr, "gfsk: %s: %s\n", path, strerror(errno));
    if (fd >= 0) close(fd);
    return ok ? 0 : -1;
}

static int agent_gone(void) {
    char v[PROP_VALUE_MAX];
    for (int t = 0;; t += 20) {
        if (__system_property_get(AGENT_SVC, v) > 0 && !strcmp(v, "stopped")) return 1;
        if (t >= AGENT_MS) return 0;
        usleep(20000);
    }
}

/* The agent first: stopped, it leaves the module running, and alive it resets one that does not answer. Then the
 * chip is held in reset; amplifier and sync as the agent leaves them when the goggles sleep. */
int gfsk_quiet(void) {
    if (__system_property_set(AGENT, "0") == 0 && agent_gone()) {
        dclock_pending();       /* before the reset: the time the module keeps for dji_sys goes with it */
        if (pin(TG_GFSK_RESET, "0") == 0 && pin(TG_GFSK_AMPLIFIER, "1") == 0 && pin(TG_GFSK_SYNC, "0") == 0) return 0;
    }
    gfsk_back(1);
    return -1;
}

/* With the agent back, the date goes back into the module (dclock.h), by a detached set that waits for it. Not
 * while the session stops (tgd's stop_apps() has already looked for our processes; uninstall, power-off): the mark
 * stays for the next way out of analog or a host. */
void gfsk_back(int set_date) {
    if (__system_property_set(AGENT, "1") != 0) fprintf(stderr, "gfsk: its agent cannot be started\n");
    else if (set_date) dclock_after_gfsk();
}
