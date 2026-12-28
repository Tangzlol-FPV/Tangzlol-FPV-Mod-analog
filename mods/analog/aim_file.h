// SPDX-License-Identifier: AGPL-3.0-or-later
/* aim.h's last direction, from the picture's program (view/hud.c) to the mod tangzlol_finder. */
#ifndef ANALOG_AIM_FILE_H
#define ANALOG_AIM_FILE_H

#include <stdlib.h>
#include "aim.h"
#include "files_lock.h"
#include "tg_contract.h"

static inline int aim_file_path(char *p, size_t n)
{
    const char *root = getenv("TG_RUN_ROOT");
    const int k = snprintf(p, n, "%s/" AIM_FILE, root && *root ? root : TG_PATH_RUN);
    return k > 0 && (size_t)k < n ? 0 : -1;
}
static inline int aim_file_write(const aim_kept_t *k)
{
    char p[300];
    return aim_file_path(p, sizeof p) < 0 ? -1 : files_replace(p, (const char *)k, sizeof *k);
}
/* 1: there is one, not too old at `now` */
static inline int aim_file_read(aim_kept_t *k, int64_t now)
{
    char p[300];
    if (aim_file_path(p, sizeof p) < 0) return 0;
    const int fd = open(p, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return 0;
    const ssize_t n = read(fd, k, sizeof *k);
    close(fd);
    return n == (ssize_t)sizeof *k && aim_kept_ok(k, now);
}
static inline void aim_file_forget(void)
{
    char p[300];
    if (aim_file_path(p, sizeof p) == 0) unlink(p);
}
#endif
