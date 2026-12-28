// SPDX-License-Identifier: AGPL-3.0-or-later
/* beep — a short pattern for the goggles' buzzer, from the analog programs to the UI (Tangzlol-FPV Mod).
 *
 * Only the UI process can use DJI's buzzer player (docs/architecture.md, Sounds). The picture's program (the signal
 * alarm, view/alarm.h) and the mod tangzlol_finder are programs of their own, so they send one datagram per pattern to
 * beeper.c, which plays it at once. The sender keeps the time: nothing here repeats, so a sender that dies is silent.
 * The first half has no system calls, for the host tests. */
#ifndef ANALOG_BEEP_H
#define ANALOG_BEEP_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define BEEP_MAX 6
#define BEEP_MAGIC 0x50454231u          /* "1BEP" */
typedef struct { uint16_t hz; uint8_t duty, ms; } beep_note;        /* duty in %, how loud; 0: a rest */
typedef struct { uint32_t magic, n; beep_note note[BEEP_MAX]; } beep_msg;

/* What the piezo can do (mods/sounds/patterns.h: below 1.5 kHz it is faint, 50 % is the loudest) and no more than a
 * second in all: whatever comes through the socket, the UI's buzzer is not held longer */
static inline int beep_ok(const beep_msg *m, size_t len)
{
    if (len != sizeof *m || m->magic != BEEP_MAGIC || m->n < 1 || m->n > BEEP_MAX) return 0;
    unsigned ms = 0;
    for (uint32_t i = 0; i < m->n; i++) {
        const beep_note *b = &m->note[i];
        if (b->duty > 50 || !b->ms || (b->duty && (b->hz < 1500 || b->hz > 5000))) return 0;
        ms += b->ms;
    }
    return ms <= 1000;
}

/* `count` notes with rests of `rest` ms between them */
static inline beep_msg beep_row(int count, int hz, int duty, int ms, int rest)
{
    beep_msg m = { .magic = BEEP_MAGIC };
    for (int i = 0; i < count && m.n < BEEP_MAX; i++) {
        if (i) m.note[m.n++] = (beep_note){ 0, 0, (uint8_t)rest };
        if (m.n < BEEP_MAX) m.note[m.n++] = (beep_note){ (uint16_t)hz, (uint8_t)duty, (uint8_t)ms };
    }
    return m;
}

#ifndef BEEP_NO_SOCKET
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>
#include "tg_contract.h"

#define BEEP_SOCKET "analog/beep.sock"  /* in the run directory */

static inline int dgram_name(struct sockaddr_un *a, const char *name)
{
    const char *root = getenv("TG_RUN_ROOT");
    *a = (struct sockaddr_un){ .sun_family = AF_UNIX };
    const int n = snprintf(a->sun_path, sizeof a->sun_path, "%s/%s", root && *root ? root : TG_PATH_RUN, name);
    return n > 0 && (size_t)n < sizeof a->sun_path ? 0 : -1;
}

/* A socket to send with; it never waits */
static inline int dgram_open(void) { return socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0); }

/* 1: it reached a program that listens. By name each time: the UI may have been started again since */
static inline int dgram_send(int fd, const char *name, const void *p, size_t len)
{
    struct sockaddr_un a;
    if (fd < 0 || dgram_name(&a, name) < 0) return 0;
    return sendto(fd, p, len, MSG_DONTWAIT | MSG_NOSIGNAL, (struct sockaddr *)&a, sizeof a) == (ssize_t)len;
}

/* The listening end, in place of one that a program left behind. -1 and errno */
static inline int dgram_listen(const char *name)
{
    struct sockaddr_un a;
    struct stat st;
    if (dgram_name(&a, name) < 0) { errno = ENAMETOOLONG; return -1; }
    if (lstat(a.sun_path, &st) == 0) {
        if (!S_ISSOCK(st.st_mode)) { errno = EEXIST; return -1; }
        if (unlink(a.sun_path) < 0) return -1;
    } else if (errno != ENOENT) return -1;
    const int fd = dgram_open();
    if (fd < 0) return -1;
    if (bind(fd, (struct sockaddr *)&a, sizeof a) < 0) {
        const int e = errno;
        close(fd);
        errno = e;
        return -1;
    }
    return fd;
}

static inline void dgram_unlink(const char *name)
{
    struct sockaddr_un a;
    if (dgram_name(&a, name) == 0) unlink(a.sun_path);
}

/* The newest datagram of `len` bytes that waits, into p; what is older or of another size is dropped. 1: there was one */
static inline int dgram_newest(int fd, void *p, size_t len)
{
    int got = 0;
    char b[256];
    if (len >= sizeof b) return 0;
    for (int i = 0; i < 64; i++) {
        const ssize_t n = recv(fd, b, sizeof b, MSG_DONTWAIT);
        if (n < 0) { if (errno == EINTR) continue; break; }
        if ((size_t)n == len) { memcpy(p, b, len); got = 1; }
    }
    return got;
}
#endif
#endif
