// SPDX-License-Identifier: AGPL-3.0-or-later
/* aim_file — the last direction's file (analog.h): read, replaced as a whole, or taken away. */
#ifndef FINDER_AIM_FILE_H
#define FINDER_AIM_FILE_H

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "analog.h"
#include "tg_contract.h"

static inline int aim_file_path(char *p, size_t n)
{
    const char *root = getenv("TG_RUN_ROOT");
    const int k = snprintf(p, n, "%s/" AIM_FILE, root && *root ? root : TG_PATH_RUN);
    return k > 0 && (size_t)k < n ? 0 : -1;
}
static inline int aim_file_write(const aim_kept_t *k)
{
    char p[300], tmp[310];
    if (aim_file_path(p, sizeof p) < 0) return -1;
    snprintf(tmp, sizeof tmp, "%s.tmp", p);
    const int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (fd < 0) return -1;
    const int whole = write(fd, k, sizeof *k) == (ssize_t)sizeof *k;
    if (close(fd) == 0 && whole && rename(tmp, p) == 0) return 0;
    unlink(tmp);
    return -1;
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
