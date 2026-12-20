// SPDX-License-Identifier: AGPL-3.0-or-later
/* dclock.c: see dclock.h. The duss_shell part is ported from tinkerglass-mod-clock src/clock.c by Dmitrii
 * Galantsev (AGPL-3.0-or-later); changed for this fork (Tangzlol-FPV Mod analog, Tangzlol_FPV) in December 2026 (a detached set after analog, a pending
 * mark, the web's set through the same program). */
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
#include <sys/file.h>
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

/* SIGTERM (tgd's stop_apps: SIGKILL 3 s later), SIGINT, SIGHUP and our own alarm: every wait ends, duss_shell is
 * killed, and the shared config is put back before we leave. The CLI blocks them and lets them in only inside
 * ppoll(), so one that comes between a look at g_stop and the wait is not missed (as tinkerglass-mod-clock does). */
static volatile sig_atomic_t g_stop;
static void on_stop(int sig) { g_stop = sig; }
static sigset_t g_open, g_old;      /* g_open: the mask inside a wait; g_old: the mask before the CLI */
static int g_masked;
static const sigset_t *open_mask(void) { return g_masked ? &g_open : NULL; }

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

/* -1 when a stop signal came */
static int sleep_ms(long long ms) {
    for (const long long end = mono_ms() + ms; !g_stop;) {
        const long long left = end - mono_ms();
        if (left <= 0) break;
        struct timespec t = { left / 1000, left % 1000 * 1000000 };
        ppoll(NULL, 0, &t, open_mask());
    }
    return g_stop ? -1 : 0;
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

/* The agent carries the call (its channel): "running", else the call is refused (analog on, or it is starting). */
static int agent_running(char *v) {
    v[0] = 0;
    return __system_property_get(TZ_DATE_AGENT_PROP, v) > 0 && !strcmp(v, "running");
}

static int wait_agent(char *err, size_t n) {
    char v[PROP_VALUE_MAX];
    for (const long long end = mono_ms() + TZ_DATE_AGENT_MS; !agent_running(v);) {
        if (mono_ms() >= end) return fail(err, n, "DJI's 2.4 GHz agent is not running (%s)", *v ? v : "no state");
        if (sleep_ms(100) < 0) return fail(err, n, "stopped by signal %d", (int)g_stop);
    }
    if (sleep_ms(TZ_DATE_SETTLE_MS) < 0) return fail(err, n, "stopped by signal %d", (int)g_stop);
    return 0;
}

/* argv's exit status with its output in out, or -1 after a timeout, a stop signal, a signal or a failed start. The
 * child gets its own process group, so a kill takes what it started too. */
static int run(const char *const argv[], char *out, size_t n, char *err, size_t en) {
    int fd[2];
    out[0] = 0;
    if (g_stop) return fail(err, en, "stopped by signal %d", (int)g_stop);
    if (pipe2(fd, O_CLOEXEC) < 0) return fail(err, en, "pipe: %s", strerror(errno));
    const pid_t pid = fork();
    if (pid < 0) {
        close(fd[0]);
        close(fd[1]);
        return fail(err, en, "fork: %s", strerror(errno));
    }
    if (pid == 0) {
        setpgid(0, 0);
        signal(SIGTERM, SIG_DFL);
        signal(SIGINT, SIG_DFL);
        signal(SIGHUP, SIG_DFL);
        signal(SIGALRM, SIG_DFL);
        if (g_masked) sigprocmask(SIG_SETMASK, &g_old, NULL);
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
    for (const long long end = mono_ms() + TZ_DATE_RUN_MS; !eof && !g_stop;) {
        const long long left = end - mono_ms();
        if (left <= 0) break;
        struct pollfd p = { .fd = fd[0], .events = POLLIN };
        struct timespec t = { left / 1000, left % 1000 * 1000000 };
        const int r = ppoll(&p, 1, &t, open_mask());
        if (r < 0 && errno != EINTR) break;                 /* treated as a timeout */
        if (r <= 0) continue;                               /* EINTR: g_stop is looked at */
        /* the answer comes last: a full buffer drops its older half */
        if (used == n - 1) { memmove(out, out + used / 2, used - used / 2); used -= used / 2; }
        const ssize_t k = read(fd[0], out + used, n - 1 - used);
        if (k < 0 && errno == EINTR) continue;
        if (k <= 0) eof = 1;
        else used += (size_t)k;
    }
    out[used] = 0;
    close(fd[0]);
    if (!eof) kill(-pid, SIGKILL);
    int st;
    while (waitpid(pid, &st, 0) < 0 && errno == EINTR) {}
    if (!eof && g_stop) return fail(err, en, "stopped by signal %d before %s finished", (int)g_stop, argv[0]);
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

/* 0, -1, or 1: the route is not up yet, worth another try. *sent: the second that went out. */
static int send_date(long long epoch_ms, long long since_ms, int offset_min, long long *sent, char *err, size_t n) {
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
    if (sleep_ms(wait) < 0) return fail(err, n, "stopped by signal %d", (int)g_stop);
    *sent = (at + wait) / 1000;
    if (dclock_payload(*sent, offset_min, pl) < 0) return fail(err, n, "the time or zone is out of range");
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

static ssize_t read_all(int fd, char *b, size_t n) {
    size_t got = 0;
    while (got < n) {
        const ssize_t k = read(fd, b + got, n - got);
        if (k < 0 && errno == EINTR) continue;
        if (k < 0) return -1;
        if (k == 0) break;
        got += (size_t)k;
    }
    return (ssize_t)got;
}

static int write_all(int fd, const char *b, size_t n) {
    for (size_t put = 0; put < n;) {
        const ssize_t k = write(fd, b + put, n - put);
        if (k < 0 && errno == EINTR) continue;
        if (k <= 0) return -1;
        put += (size_t)k;
    }
    return 0;
}

/* DJI applies the date a moment after it answers: the system clock should then show it */
static int verify(long long epoch_ms, long long since_ms, char *err, size_t n) {
#ifdef DCLOCK_HOST_TEST
    if (getenv("TZ_DATE_NO_VERIFY")) return 0;
#endif
    long long off = 0;
    for (int i = 0; i < TZ_DATE_READBACK_TRIES; i++) {
        if (i && sleep_ms(TZ_DATE_READBACK_MS) < 0) return fail(err, n, "stopped by signal %d after the set", (int)g_stop);
        off = wall_ms() - (epoch_ms + mono_ms() - since_ms);
        if (off >= -TZ_DATE_TOLERANCE_S * 1000 && off <= TZ_DATE_TOLERANCE_S * 1000) return 0;
    }
    return fail(err, n, "the date service accepted the time, but the clock is %lld ms off", off);
}

int dclock_set(long long epoch_ms, int offset_min, int wait, long long *sent, char *err, size_t n) {
    const long long since_ms = mono_ms();
    const char *conf = PATH("TZ_DATE_CONFIG", TZ_DATE_CONFIG), *tmp = PATH("TZ_DATE_TMP", TZ_DATE_TMP);
    char saved[TZ_DATE_CONFIG_MAX + 1], before[1024], v[PROP_VALUE_MAX];
    struct stat st;
    unsigned char pl[9];
    long long unused;
    if (!sent) sent = &unused;
    *sent = epoch_ms / 1000;
    err[0] = 0;
    offset_min = offset_min / 60 * 60;          /* the goggles keep whole hours (measured) */
    if (dclock_payload(epoch_ms / 1000, offset_min, pl) < 0) return fail(err, n, "the time or zone is out of range");
    if (wait && wait_agent(err, n) < 0) return -1;
    if (!wait && !agent_running(v))
        return fail(err, n, "DJI's 2.4 GHz agent is %s (analog stops it: leave analog first)", *v ? v : "not running");
    const int had = stat(conf, &st) == 0;
    ssize_t len = 0;
    if (had) {
        const int fd = st.st_size <= TZ_DATE_CONFIG_MAX ? open(conf, O_RDONLY | O_CLOEXEC) : -1;
        len = fd >= 0 ? read_all(fd, saved, sizeof saved - 1) : -1;
        if (fd >= 0) close(fd);
        if (len < 0 || len != st.st_size) return fail(err, n, "cannot read %s", conf);
    }
    const int listed = list_flocks(tmp, before, sizeof before);
    int rc = 1, touched = 0;
    for (int i = 0; i < TZ_DATE_TRIES && rc == 1; i++) {
        if (i && sleep_ms(TZ_DATE_RETRY_MS) < 0) { rc = fail(err, n, "stopped by signal %d", (int)g_stop); break; }
        /* analog started again meanwhile: its agent is gone and the module about to be reset */
        if (!agent_running(v)) { rc = fail(err, n, "DJI's 2.4 GHz agent is %s: not sent", *v ? v : "not running"); break; }
        touched = 1;                    /* duss_shell config may run from here: the config is put back */
        rc = send_date(epoch_ms, since_ms, offset_min, sent, err, n);
    }
    if (rc == 1) rc = -1;
    int restored = 1, why = 0;
    if (!touched) {
    } else if (!had) {
        restored = unlink(conf) == 0 || errno == ENOENT;
        why = errno;
    } else {
        const int fd = open(conf, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, st.st_mode & 0777);
        restored = fd >= 0 && write_all(fd, saved, (size_t)len) == 0 && fchmod(fd, st.st_mode & 0777) == 0 &&
                   fsync(fd) == 0;
        why = errno;
        if (fd >= 0 && close(fd) < 0 && restored) restored = 0, why = errno;
    }
    if (!restored) {
        const size_t k = strlen(err);
        snprintf(err + k, n - k, "%s%s could not be put back: %s", k ? "; " : "", conf, strerror(why));
        rc = -1;
    }
    if (listed) drop_new_flocks(tmp, before);
    if (rc == 0) rc = verify(epoch_ms, since_ms, err, n);
    return rc;
}

static int number(const char *s, long long *out) {
    char *end;
    errno = 0;
    *out = strtoll(s, &end, 10);
    return *s && !*end && !errno;
}

/* by rename, with the pid in the temporary name: two writers never share it */
static void store(const char *name, const char *text) {
    char p[300], t[320];
    dir_file(p, sizeof p, name);
    snprintf(t, sizeof t, "%s.%d.tmp", p, (int)getpid());
    const int fd = open(t, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (fd < 0) return;
    const int ok = write_all(fd, text, strlen(text)) == 0;
    close(fd);
    if (!ok || rename(t, p) < 0) unlink(t);
}

/* the pending mark's token ("" for an empty mark), or -1 without one */
static int pending_token(char *out, size_t n) {
    char p[300];
    dir_file(p, sizeof p, TZ_DATE_PENDING);
    const int fd = open(p, O_RDONLY | O_CLOEXEC);
    const ssize_t k = fd >= 0 ? read_all(fd, out, n - 1) : 0;
    if (fd >= 0) close(fd);
    out[k > 0 ? k : 0] = 0;
    return fd >= 0 ? 0 : -1;
}

int dclock_cli(int argc, char **argv) {
    long long epoch_ms = -1, offset = 0, sent = 0;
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
    /* blocked but for ppoll(): see g_stop. The CLI leaves the process as it found it (the host test calls it). */
    const int sigs[] = { SIGTERM, SIGINT, SIGHUP, SIGALRM };
    struct sigaction sa = { .sa_handler = on_stop }, old_sa[4];     /* no SA_RESTART */
    sigset_t stops;
    sigemptyset(&sa.sa_mask);
    sigemptyset(&stops);
    for (int i = 0; i < 4; i++) sigaddset(&stops, sigs[i]);
    g_stop = 0;
    sigprocmask(SIG_BLOCK, &stops, &g_old);
    g_open = g_old;
    for (int i = 0; i < 4; i++) sigdelset(&g_open, sigs[i]);
    g_masked = 1;
    for (int i = 0; i < 4; i++) sigaction(sigs[i], &sa, &old_sa[i]);

    /* one set at a time: the shared config, the flock files and the mark are only ours while we hold it */
    char lock[300], err[256] = "", text[400], token[64] = "", now_token[64] = "", v[PROP_VALUE_MAX];
    int rc = 1;
    dir_file(lock, sizeof lock, TZ_DATE_LOCK);
    const int lock_fd = open(lock, O_RDWR | O_CREAT | O_CLOEXEC, 0644);
    if (lock_fd < 0) {
        fprintf(stderr, "set-date: %s: %s\n", lock, strerror(errno));
        goto out;
    }
    while (flock(lock_fd, LOCK_EX | LOCK_NB) < 0) {
        if ((errno != EWOULDBLOCK && errno != EINTR) || sleep_ms(100) < 0) {
            fprintf(stderr, "set-date: not set: %s\n", g_stop ? "stopped while waiting for another set" : strerror(errno));
            goto out;
        }
    }
    if (epoch_ms < 0) {                         /* the system's own time and zone */
        epoch_ms = wall_ms();
        const time_t now = (time_t)(epoch_ms / 1000);
        struct tm tm;
        tzset();
        if (!localtime_r(&now, &tm)) goto out;
        offset = tm.tm_gmtoff / 60;
    }
    sent = epoch_ms / 1000;
    const int had_mark = pending_token(token, sizeof token) == 0;
    const int ok = offset >= -TZ_DATE_OFFSET_MAX && offset <= TZ_DATE_OFFSET_MAX &&
                   dclock_set(epoch_ms, (int)offset, wait, &sent, err, sizeof err) == 0;
    if (!ok && !err[0]) snprintf(err, sizeof err, "the zone is out of range");
    for (char *c = err; *c; c++)
        if ((unsigned char)*c < 0x20) *c = ' ';
    snprintf(text, sizeof text, "ok=%d\nepoch=%lld\noffset_minutes=%lld\nerror=%s\n", ok, sent, offset / 60 * 60,
             ok ? "" : err);
    fputs(text, stdout);
    fflush(stdout);
    store(TZ_DATE_RESULT, text);
    /* a mark analog wrote again meanwhile (a new reset after our set) stays for the next set */
    if (ok && had_mark && pending_token(now_token, sizeof now_token) == 0 && !strcmp(token, now_token) &&
        agent_running(v)) {
        char p[300];
        dir_file(p, sizeof p, TZ_DATE_PENDING);
        unlink(p);
    }
    rc = !ok;
out:
    if (lock_fd >= 0) close(lock_fd);
    for (int i = 0; i < 4; i++) sigaction(sigs[i], &old_sa[i], NULL);
    g_masked = 0;
    sigprocmask(SIG_SETMASK, &g_old, NULL);
    return rc;
}

void dclock_pending(void) {
    char p[300], token[64];
    dir_file(p, sizeof p, TZ_DATE_PENDING);
    char t[320];
    unsigned rnd = 0;
    const int r = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
    if (r >= 0) { if (read_all(r, (char *)&rnd, sizeof rnd) < 0) rnd = 0; close(r); }
    snprintf(token, sizeof token, "%lld %d %08x\n", wall_ms(), (int)getpid(), rnd);
    snprintf(t, sizeof t, "%s.%d.tmp", p, (int)getpid());
    /* by rename after fsync: a power cut leaves the old mark or the new one, never an empty one */
    const int fd = open(t, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    int ok = fd >= 0 && write_all(fd, token, strlen(token)) == 0 && fsync(fd) == 0;
    int why = errno;
    if (fd >= 0) close(fd);
    if (ok && rename(t, p) < 0) ok = 0, why = errno;
    if (!ok) {
        fprintf(stderr, "gfsk: cannot mark the date as lost (%s): %s\n", p, strerror(why));
        unlink(t);
    }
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
        const int null = open("/dev/null", O_RDWR);
        if (null < 0) _exit(127);
        for (int fd = 0; fd < 3; fd++) if (fd != null) dup2(null, fd);
        for (int fd = 3; fd < 1024; fd++) close(fd);
        signal(SIGALRM, SIG_DFL);
        alarm(TZ_DATE_ALARM_S);
        execl(self, "analog_view", "set-date", "--wait", (char *)NULL);
        _exit(127);
    }
    while (waitpid(pid, NULL, 0) < 0 && errno == EINTR) {}
#endif
}
