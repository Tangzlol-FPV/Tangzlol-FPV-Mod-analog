// SPDX-License-Identifier: AGPL-3.0-or-later
/* later — text that a thread of its own adds to a file. Flash can keep a writer waiting for seconds, and the direction page has keys
 * to answer. From Analog FPV's view/later.h, for one file. */
#ifndef FINDER_LATER_H
#define FINDER_LATER_H

#include <fcntl.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <unistd.h>

#define LATER_TEXT 32768                /* at a time */
#define LATER_MOST (2 << 20)            /* a file that is larger is renamed to .1 first */

static struct {
    sem_t sem;
    int running, full;                  /* full: atomic, says whose turn it is */
    char path[300], text[LATER_TEXT];
} g_later;

static void later_write(const char *path, const char *text)
{
    char old[sizeof g_later.path + 4];
    struct stat st;
    int fd = open(path, O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC, 0644);
    if (fd < 0) return;
    if (fstat(fd, &st) == 0 && st.st_size > LATER_MOST) {
        snprintf(old, sizeof old, "%s.1", path);
        close(fd);
        if (rename(path, old) < 0 || (fd = open(path, O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC, 0644)) < 0) return;
    }
    for (size_t left = strlen(text); left;) {
        const ssize_t n = write(fd, text, left);
        if (n <= 0) break;
        text += n; left -= (size_t)n;
    }
    close(fd);
}
static void *later_run(void *arg)
{
    (void)arg;
    setpriority(PRIO_PROCESS, 0, 10);   /* this thread's own */
    for (;;) {
        while (sem_wait(&g_later.sem) != 0) { }
        if (!__atomic_load_n(&g_later.full, __ATOMIC_ACQUIRE)) continue;
        later_write(g_later.path, g_later.text);
        __atomic_store_n(&g_later.full, 0, __ATOMIC_RELEASE);
    }
    return NULL;
}
static int later_start(void)
{
    pthread_t th;
    if (g_later.running) return 0;
    if (sem_init(&g_later.sem, 0, 0) != 0 || pthread_create(&th, NULL, later_run, NULL) != 0) return -1;
    pthread_detach(th);
    g_later.running = 1;
    return 0;
}
static int later_busy(void) { return __atomic_load_n(&g_later.full, __ATOMIC_ACQUIRE); }
/* Never waits. 0: the piece before is still being written */
static int later_add(const char *path, const char *text)
{
    if (later_busy()) return 0;
    snprintf(g_later.path, sizeof g_later.path, "%s", path);
    snprintf(g_later.text, sizeof g_later.text, "%s", text);
    __atomic_store_n(&g_later.full, 1, __ATOMIC_RELEASE);
    sem_post(&g_later.sem);
    return 1;
}
#endif
