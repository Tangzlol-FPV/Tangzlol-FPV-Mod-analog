// SPDX-License-Identifier: AGPL-3.0-or-later
/* dclock.c: see dclock.h. The duss_shell part is ported from tinkerglass-mod-clock src/clock.c by Dmitrii
 * Galantsev (AGPL-3.0-or-later). */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "dclock.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#ifdef __ANDROID__
#include <sys/system_properties.h>
#endif
#include "../gen/tg_analog_contract.h"
#include "tg_contract.h"

#ifndef PROP_VALUE_MAX
#define PROP_VALUE_MAX 92
#endif
#ifdef DCLOCK_HOST_TEST
/* the host test points every path at its own files and pretends init */
#define PATH(env, def) (getenv(env) ? getenv(env) : (def))
int __system_property_get(const char *name, char *value);
#else
#define PATH(env, def) (def)
#endif

static int fail(char *err, size_t n, const char *f, ...) __attribute__((format(printf, 3, 4)));
static int fail(char *err, size_t n, const char *f, ...) {
    va_list a;
    va_start(a, f);
    vsnprintf(err, n, f, a);
    va_end(a);
    return -1;
}

static long long mono_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000LL + t.tv_nsec / 1000000;
}

static long long wall_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    return t.tv_sec * 1000LL + t.tv_nsec / 1000000;
}

static void sleep_ms(long long ms) {
    if (ms <= 0) return;
    struct timespec t = { ms / 1000, ms % 1000 * 1000000 };
    while (nanosleep(&t, &t) < 0 && errno == EINTR) {}
}

static void dir_file(char *out, size_t n, const char *name) {
    snprintf(out, n, "%s/%s", PATH("TZ_DATE_DIR", TG_PATH_ANALOG_DIR), name);
}

int dclock_payload(long long epoch_s, int offset_min, unsigned char out[9]) {
    if (offset_min < -TZ_DATE_OFFSET_MAX || offset_min > TZ_DATE_OFFSET_MAX) return -1;
    const time_t t = (time_t)(epoch_s + offset_min * 60LL);
    struct tm tm;
    if (t < 0 || !gmtime_r(&t, &tm)) return -1;
    const int y = tm.tm_year + 1900;
    if (y < TZ_DATE_YEAR_MIN || y > TZ_DATE_YEAR_MAX) return -1;
    const unsigned z = (unsigned short)(short)offset_min;
    out[0] = (unsigned char)y;
    out[1] = (unsigned char)(y >> 8);
    out[2] = (unsigned char)(tm.tm_mon + 1);
    out[3] = (unsigned char)tm.tm_mday;
    out[4] = (unsigned char)tm.tm_hour;
    out[5] = (unsigned char)tm.tm_min;
    out[6] = (unsigned char)tm.tm_sec;
    out[7] = (unsigned char)z;
    out[8] = (unsigned char)(z >> 8);
    return 0;
}

static int agent_state(char *v) {
    v[0] = 0;
    return __system_property_get(TZ_DATE_AGENT_PROP, v) > 0;
}

static int wait_agent(char *err, size_t n) {
    char v[PROP_VALUE_MAX];
    for (const long long end = mono_ms() + TZ_DATE_AGENT_MS;; sleep_ms(100)) {
        if (agent_state(v) && !strcmp(v, "running")) break;
        if (mono_ms() >= end) return fail(err, n, "DJI's 2.4 GHz agent is not running (%s)", *v ? v : "no state");
    }
    sleep_ms(TZ_DATE_SETTLE_MS);
    return 0;
}

/* argv's exit status with its output in out, or -1 after a timeout, a signal or a failed start. */
static int run(const char *const argv[], char *out, size_t n, char *err, size_t en) {
    int fd[2];
    out[0] = 0;
    if (pipe2(fd, O_CLOEXEC) < 0) return fail(err, en, "pipe: %s", strerror(errno));
    const pid_t pid = fork();
    if (pid < 0) {
        close(fd[0]);
        close(fd[1]);
        return fail(err, en, "fork: %s", strerror(errno));
    }
    if (pid == 0) {
        setpgid(0, 0);
        dup2(fd[1], STDOUT_FILENO);
        dup2(fd[1], STDERR_FILENO);
        execv(argv[0], (char *const *)argv);
        dprintf(STDERR_FILENO, "%s: %s", argv[0], strerror(errno));
        _exit(127);
    }
    setpgid(pid, pid);
    close(fd[1]);
    size_t used = 0;
    int eof = 0;
    for (const long long end = mono_ms() + TZ_DATE_RUN_MS; !eof && used < n - 1;) {
        const long long left = end - mono_ms();
        if (left <= 0) break;
        struct pollfd p = { .fd = fd[0], .events = POLLIN };
        const int r = poll(&p, 1, (int)left);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) break;
        const ssize_t k = read(fd[0], out + used, n - 1 - used);
        if (k <= 0) eof = 1;
        else used += (size_t)k;
    }
    out[used] = 0;
    close(fd[0]);
    if (!eof) kill(-pid, SIGKILL);
    int st;
    while (waitpid(pid, &st, 0) < 0 && errno == EINTR) {}
    if (!eof) return fail(err, en, "%s timed out", argv[0]);
    if (!WIFEXITED(st)) return fail(err, en, "%s ended by signal %d", argv[0], WTERMSIG(st));
    return WEXITSTATUS(st);
}

/* "resp_len 1, resp_data:\n<result byte> \nfailed count: 0/1" for a call that was answered. */
static int answer(const char *text, char *err, size_t n) {
    const char *len = strstr(text, "resp_len"), *data = strstr(text, "resp_data:");
    int k = 0, result = 0;
    if (!strstr(text, "failed count: 0/")) return fail(err, n, "the date service call did not complete");
    if (!len || !data || sscanf(len, "resp_len %d", &k) != 1 || k != 1 || sscanf(data, "resp_data: %x", &result) != 1)
        return fail(err, n, "the date service gave no readable answer");
    if (result) return fail(err, n, "sys_event_set_date answered %d", result);
    return 0;
}

static int no_answer(const char *out) {
    return strstr(out, "host no response") || strstr(out, "Connection refused");
}

/* 1: the route is not up yet, worth another try. */
static int send_date(long long epoch_ms, long long since_ms, int offset_min, char *err, size_t n) {
    const char *shell = PATH("TZ_DATE_SHELL", TZ_DATE_SHELL);
    char out[4096], data[32] = "data=0x";
    unsigned char pl[9];
    const char *config[] = { shell, "config", "0", "0", TZ_DATE_TARGET_HOST, "test", "diag", NULL };
    int rc = run(config, out, sizeof out, err, n);
    if (rc < 0) return -1;
    if (rc) return fail(err, n, "cannot configure duss_shell (%d): %.*s", rc, (int)strcspn(out, "\r\n"), out);
    /* send on a whole second of the time, early by the time msg_send takes */
    const long long at = epoch_ms + mono_ms() - since_ms + TZ_DATE_LEAD_MS;
    const long long wait = (1000 - at % 1000) % 1000;
    sleep_ms(wait);
    if (dclock_payload((at + wait) / 1000, offset_min, pl) < 0) return fail(err, n, "the time or zone is out of range");
    for (int i = 0; i < 9; i++) snprintf(data + 7 + 2 * i, 3, "%02x", pl[i]);
    const char *send[] = { shell, "0x0", "msg_send", "host_id=" TZ_DATE_REMOTE_HOST, "cmd_set=" TZ_DATE_CMD_SET,
                           "cmd_id=" TZ_DATE_CMD_ID, data, NULL };
    rc = run(send, out, sizeof out, err, n);
    if (rc < 0) {
        char why[160];
        snprintf(why, sizeof why, "%s", err);
        return fail(err, n, "%s; the date may have been set", why);       /* measured: dji_sys applied such a set */
    }
    if (rc && no_answer(out)) {
        fail(err, n, "the date service did not answer");
        return 1;
    }
    if (rc) return fail(err, n, "duss_shell msg_send failed (%d): %.*s", rc, (int)strcspn(out, "\r\n"), out);
    return answer(out, err, n);
}

static int is_flock(const char *name) {
    const size_t k = strlen(name), s = sizeof TZ_DATE_FLOCK_SUFFIX - 1;
    return !strncmp(name, TZ_DATE_FLOCK_PREFIX, sizeof TZ_DATE_FLOCK_PREFIX - 1) && k >= s &&
           !strcmp(name + k - s, TZ_DATE_FLOCK_SUFFIX);
}

/* "/a/b/": 0 when they do not fit */
static int list_flocks(const char *dir, char *names, size_t n) {
    DIR *d = opendir(dir);
    size_t used = (size_t)snprintf(names, n, "/");
    if (!d) return 1;
    for (struct dirent *e; used < n && (e = readdir(d));)
        if (is_flock(e->d_name)) used += (size_t)snprintf(names + used, n - used, "%s/", e->d_name);
    closedir(d);
    return used < n;
}

/* duss_shell leaves flock files behind: those that were not there before go */
static void drop_new_flocks(const char *dir, const char *before) {
    DIR *d = opendir(dir);
    if (!d) return;
    for (struct dirent *e; (e = readdir(d));) {
        char key[sizeof e->d_name + 2];
        snprintf(key, sizeof key, "/%s/", e->d_name);
        if (is_flock(e->d_name) && !strstr(before, key)) unlinkat(dirfd(d), e->d_name, 0);
    }
    closedir(d);
}

int dclock_set(long long epoch_ms, int offset_min, int wait, char *err, size_t n) {
    const long long since_ms = mono_ms();
    const char *conf = PATH("TZ_DATE_CONFIG", TZ_DATE_CONFIG), *tmp = PATH("TZ_DATE_TMP", TZ_DATE_TMP);
    char saved[TZ_DATE_CONFIG_MAX + 1], before[1024];
    struct stat st;
    unsigned char pl[9];
    err[0] = 0;
    offset_min = offset_min / 60 * 60;          /* the goggles keep whole hours (measured) */
    if (dclock_payload(epoch_ms / 1000, offset_min, pl) < 0) return fail(err, n, "the time or zone is out of range");
    if (wait && wait_agent(err, n) < 0) return -1;
    const int had = stat(conf, &st) == 0;
    ssize_t len = 0;
    if (had) {
        const int fd = st.st_size <= TZ_DATE_CONFIG_MAX ? open(conf, O_RDONLY | O_CLOEXEC) : -1;
        len = fd >= 0 ? read(fd, saved, sizeof saved - 1) : -1;
        if (fd >= 0) close(fd);
        if (len < 0 || len != st.st_size) return fail(err, n, "cannot read %s", conf);
    }
    const int listed = list_flocks(tmp, before, sizeof before);
    int rc = 1;
    for (int i = 0; i < TZ_DATE_TRIES && rc == 1; i++) {
        if (i) sleep_ms(TZ_DATE_RETRY_MS);
        rc = send_date(epoch_ms, since_ms, offset_min, err, n);
    }
    if (rc == 1) rc = -1;
    if (!had) {
        unlink(conf);
    } else {
        const int fd = open(conf, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, st.st_mode & 0777);
        const int ok = fd >= 0 && write(fd, saved, (size_t)len) == len && fchmod(fd, st.st_mode & 0777) == 0;
        if (fd >= 0) close(fd);
        if (!ok && rc == 0) rc = fail(err, n, "the date was set but %s could not be put back: %s", conf, strerror(errno));
    }
    if (listed) drop_new_flocks(tmp, before);
    return rc;
}

static int number(const char *s, long long *out) {
    char *end;
    errno = 0;
    *out = strtoll(s, &end, 10);
    return *s && !*end && !errno;
}

static void store(const char *name, const char *text) {
    char p[300], t[310];
    dir_file(p, sizeof p, name);
    snprintf(t, sizeof t, "%s.tmp", p);
    const int fd = open(t, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (fd < 0) return;
    const int ok = write(fd, text, strlen(text)) == (ssize_t)strlen(text);
    close(fd);
    if (!ok || rename(t, p) < 0) unlink(t);
}

int dclock_cli(int argc, char **argv) {
    long long epoch_ms = -1, offset = 0;
    int have_offset = 0, wait = 0;
    for (int i = 2; i < argc; i++) {
        if (!strncmp(argv[i], "--epoch=", 8) && number(argv[i] + 8, &epoch_ms) && epoch_ms > 0) continue;
        if (!strncmp(argv[i], "--offset=", 9) && number(argv[i] + 9, &offset)) { have_offset = 1; continue; }
        if (!strcmp(argv[i], "--wait")) { wait = 1; continue; }
        fputs("usage: analog_view set-date [--epoch=MS --offset=MINUTES] [--wait]\n", stderr);
        return 2;
    }
    if ((epoch_ms > 0) != have_offset) {
        fputs("set-date: --epoch and --offset go together\n", stderr);
        return 2;
    }
    if (epoch_ms < 0) {                         /* the system's own time and zone */
        epoch_ms = wall_ms();
        const time_t now = (time_t)(epoch_ms / 1000);
        struct tm tm;
        tzset();
        if (!localtime_r(&now, &tm)) return 1;
        offset = tm.tm_gmtoff / 60;
    }
    char err[256], text[400];
    const int ok = offset >= -TZ_DATE_OFFSET_MAX && offset <= TZ_DATE_OFFSET_MAX &&
                   dclock_set(epoch_ms, (int)offset, wait, err, sizeof err) == 0;
    if (!ok && !err[0]) snprintf(err, sizeof err, "the zone is out of range");
    for (char *c = err; *c; c++)
        if ((unsigned char)*c < 0x20) *c = ' ';
    snprintf(text, sizeof text, "ok=%d\nepoch=%lld\noffset_minutes=%lld\nerror=%s\n", ok, epoch_ms / 1000,
             offset / 60 * 60, ok ? "" : err);
    fputs(text, stdout);
    store(TZ_DATE_RESULT, text);
    if (ok) {
        char p[300];
        dir_file(p, sizeof p, TZ_DATE_PENDING);
        unlink(p);
    }
    return !ok;
}

void dclock_pending(void) {
    char p[300];
    dir_file(p, sizeof p, TZ_DATE_PENDING);
    const int fd = open(p, O_WRONLY | O_CREAT | O_CLOEXEC, 0644);
    if (fd >= 0) close(fd);
}

void dclock_after_gfsk(void) {
#ifndef DCLOCK_NO_SPAWN
    char p[300], self[300];
    dir_file(p, sizeof p, TZ_DATE_PENDING);
    if (access(p, F_OK) < 0) return;
    const ssize_t k = readlink("/proc/self/exe", self, sizeof self - 1);
    if (k <= 0) return;
    self[k] = 0;
    /* detached twice: tgd may stop us right after, and the set waits for the agent */
    const pid_t pid = fork();
    if (pid < 0) return;
    if (pid == 0) {
        setsid();
        if (fork() != 0) _exit(0);
        const int null = open("/dev/null", O_RDWR | O_CLOEXEC);
        if (null >= 0) { dup2(null, 0); dup2(null, 1); dup2(null, 2); }
        alarm((TZ_DATE_AGENT_MS + TZ_DATE_SETTLE_MS + TZ_DATE_TRIES * (2 * TZ_DATE_RUN_MS + TZ_DATE_RETRY_MS)) / 1000 + 5);
        execl(self, "analog_view", "set-date", "--wait", (char *)NULL);
        _exit(127);
    }
    while (waitpid(pid, NULL, 0) < 0 && errno == EINTR) {}
#endif
}
