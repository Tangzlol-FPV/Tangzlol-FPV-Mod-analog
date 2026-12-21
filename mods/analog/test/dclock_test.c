// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (c) 2026 Tangzlol_FPV (Tangzlol-FPV Mod analog, a fork of tinkerglass)
// dclock.c against a pretended duss_shell (a shell script) and init: the payload, the shared config and
// duss_shell's flock files as they were, retries while the route is not up, refusals, the read-back, the pending
// mark's token, the CLI's files.
#define DCLOCK_HOST_TEST 1
#define DCLOCK_NO_SPAWN 1
#define TZ_DATE_AGENT_MS 300
#define TZ_DATE_SETTLE_MS 10
#define TZ_DATE_RETRY_MS 10
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "../view/dclock.c"

static int fails;
static char g_agent[32] = "running", g_dir[64], g_log[128], g_conf[128], g_tmp[128];
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __func__, __LINE__, #c); fails++; } } while (0)

int __system_property_get(const char *name, char *value) {
    if (strcmp(name, TZ_DATE_AGENT_PROP)) return 0;
    strcpy(value, g_agent);
    return (int)strlen(value);
}

static void put(const char *p, const char *t, int mode) {
    FILE *f = fopen(p, "w");
    if (f) { fputs(t, f); fclose(f); }
    chmod(p, mode);
}
static void slurp(const char *p, char *out, size_t n) {
    FILE *f = fopen(p, "r");
    size_t k = f ? fread(out, 1, n - 1, f) : 0;
    out[k] = 0;
    if (f) fclose(f);
}
static void mode(const char *m) { setenv("FAKE_MODE", m, 1); unlink(g_log); setenv("FAKE_COUNT", "", 1); }

static void payload_bytes(void) {
    unsigned char b[9];
    /* 2026-12-20 06:30:15 UTC at UTC+7: 13:30:15 local */
    CHECK(dclock_payload(1797748215, 420, b) == 0);
    const unsigned char want[9] = { 0xea, 0x07, 12, 20, 13, 30, 15, 0xa4, 0x01 };
    CHECK(!memcmp(b, want, 9));
    CHECK(dclock_payload(1797748215, -300, b) == 0 && b[4] == 1 && b[7] == 0xd4 && b[8] == 0xfe);   /* UTC-5 */
    CHECK(dclock_payload(1600000000, 0, b) < 0);            /* 2020: the boot's old time, not one to keep */
    CHECK(dclock_payload(1797748215, 900, b) < 0);
}

static void sets_and_leaves_things_as_they_were(void) {
    char err[256], text[2048], conf[256];
    put(g_conf, "DJI's own config\n", 0600);
    char old_flock[160], left[160];
    snprintf(old_flock, sizeof old_flock, "%s/dji_mb_ctrl_old.flock", g_tmp);
    put(old_flock, "", 0644);
    mode("ok");
    CHECK(dclock_set(1797748215000LL, 420, 1, NULL, err, sizeof err) == 0);
    slurp(g_conf, conf, sizeof conf);
    CHECK(!strcmp(conf, "DJI's own config\n"));
    struct stat st;
    CHECK(stat(g_conf, &st) == 0 && (st.st_mode & 0777) == 0600);
    CHECK(access(old_flock, F_OK) == 0);                     /* one that was there stays */
    snprintf(left, sizeof left, "%s/dji_mb_ctrl_new.flock", g_tmp);
    CHECK(access(left, F_OK) < 0);                           /* the call's own goes */
    slurp(g_log, text, sizeof text);
    CHECK(strstr(text, "config 0 0 0x0e03 test diag") != NULL);
    CHECK(strstr(text, "0x0 msg_send host_id=0x1c01 cmd_set=0x0 cmd_id=0x4a data=0xea070c140d1e") != NULL);
    CHECK(strstr(text, "a401\n") != NULL);                  /* UTC+7, little endian, last */
    unlink(old_flock);
}

static void no_config_before_none_after(void) {
    char err[256];
    unlink(g_conf);
    mode("ok");
    CHECK(dclock_set(1797748215000LL, 420, 0, NULL, err, sizeof err) == 0);
    CHECK(access(g_conf, F_OK) < 0);
}

static void tries_again_while_the_route_comes_up(void) {
    char err[256], text[2048];
    mode("refused2");
    CHECK(dclock_set(1797748215000LL, 420, 0, NULL, err, sizeof err) == 0);
    slurp(g_log, text, sizeof text);
    int sends = 0;
    for (const char *p = text; (p = strstr(p, "msg_send")); p++) sends++;
    CHECK(sends == 3);
    mode("refused9");
    CHECK(dclock_set(1797748215000LL, 420, 0, NULL, err, sizeof err) < 0 && strstr(err, "did not answer"));
}

static void refusals(void) {
    char err[256], text[2048];
    mode("result1");
    CHECK(dclock_set(1797748215000LL, 420, 0, NULL, err, sizeof err) < 0 && strstr(err, "answered 1"));
    mode("ok");
    CHECK(dclock_set(1600000000000LL, 420, 0, NULL, err, sizeof err) < 0);     /* nothing sent for a bad time */
    slurp(g_log, text, sizeof text);
    CHECK(text[0] == 0);
    strcpy(g_agent, "stopped");
    CHECK(dclock_set(1797748215000LL, 420, 1, NULL, err, sizeof err) < 0 && strstr(err, "not running"));
    slurp(g_log, text, sizeof text);
    CHECK(text[0] == 0);
    CHECK(dclock_set(1797748215000LL, 420, 0, NULL, err, sizeof err) < 0 && strstr(err, "leave analog first"));
    slurp(g_log, text, sizeof text);
    CHECK(text[0] == 0);                                     /* the web's set: refused at once, nothing sent */
    strcpy(g_agent, "running");
}

static void whole_hours_only(void) {
    char err[256], text[2048];
    mode("ok");
    CHECK(dclock_set(1797748215000LL, 330, 0, NULL, err, sizeof err) == 0);    /* UTC+5:30 goes as UTC+5 */
    slurp(g_log, text, sizeof text);
    CHECK(strstr(text, "2c01\n") != NULL);
}

static void reads_the_clock_back(void) {
    char err[256];
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    const long long now = t.tv_sec * 1000LL + t.tv_nsec / 1000000;
    unsetenv("TZ_DATE_NO_VERIFY");
    mode("ok");
    CHECK(dclock_set(now, 0, 0, NULL, err, sizeof err) == 0);               /* the time this host shows */
    CHECK(dclock_set(now + 3600000, 0, 0, NULL, err, sizeof err) < 0 && strstr(err, "ms off"));   /* not applied */
    setenv("TZ_DATE_NO_VERIFY", "1", 1);
}

static void a_new_mark_meanwhile_stays(void) {
    char p[160];
    snprintf(p, sizeof p, "%s/" TZ_DATE_PENDING, g_dir);
    dclock_pending();
    mode("ok_repend");          /* analog came back during the set: a new mark */
    char *argv[] = { "analog_view", "set-date", "--epoch=1797748215000", "--offset=420", NULL };
    CHECK(dclock_cli(4, argv) == 0);
    CHECK(access(p, F_OK) == 0);
    mode("ok");
    CHECK(dclock_cli(4, argv) == 0 && access(p, F_OK) < 0);
}

static void cli_files(void) {
    char p[160], text[512];
    snprintf(p, sizeof p, "%s/" TZ_DATE_PENDING, g_dir);
    dclock_pending();
    CHECK(access(p, F_OK) == 0);
    mode("refused9");
    char *bad[] = { "analog_view", "set-date", "--epoch=1797748215000", "--offset=420", NULL };
    CHECK(dclock_cli(4, bad) == 1);
    CHECK(access(p, F_OK) == 0);                             /* not set: still marked */
    mode("ok");
    char *good[] = { "analog_view", "set-date", "--epoch=1797748215000", "--offset=420", NULL };
    CHECK(dclock_cli(4, good) == 0);
    CHECK(access(p, F_OK) < 0);
    char r[160];
    snprintf(r, sizeof r, "%s/" TZ_DATE_RESULT, g_dir);
    slurp(r, text, sizeof text);
    CHECK(strstr(text, "ok=1\n") && strstr(text, "offset_minutes=420\n"));
    char *half[] = { "analog_view", "set-date", "--epoch=1797748215000", NULL };
    CHECK(dclock_cli(3, half) == 2);
}

int main(void) {
    strcpy(g_dir, "/tmp/tg-dclock-XXXXXX");
    if (!mkdtemp(g_dir) || !freopen("/dev/null", "w", stderr)) return 1;
    char shell[160], c[200];
    snprintf(g_log, sizeof g_log, "%s/calls", g_dir);
    snprintf(g_conf, sizeof g_conf, "%s/duss_shell.conf", g_dir);
    snprintf(g_tmp, sizeof g_tmp, "%s/tmp", g_dir);
    snprintf(shell, sizeof shell, "%s/duss_shell", g_dir);
    mkdir(g_tmp, 0755);
    /* config overwrites the shared config and leaves a flock file; msg_send answers as FAKE_MODE says */
    FILE *f = fopen(shell, "w");
    fprintf(f, "#!/bin/sh\n"
               "echo \"$*\" >> \"%s\"\n"
               "if [ \"$1\" = config ]; then echo ours > \"%s\"; : > \"%s/dji_mb_ctrl_new.flock\"; exit 0; fi\n"
               "n=$(grep -c msg_send \"%s\")\n"
               "case \"$FAKE_MODE\" in\n"
               "  ok) ;;\n"
               "  ok_repend) echo new > \"%s/" TZ_DATE_PENDING "\" ;;\n"
               "  result1) printf 'resp_len 1, resp_data:\\n01 \\nfailed count: 0/1\\n'; exit 0 ;;\n"
               "  refused2) [ \"$n\" -gt 2 ] || { echo 'Connection refused'; exit 1; } ;;\n"
               "  *) echo 'host no response'; exit 1 ;;\n"
               "esac\n"
               "printf 'resp_len 1, resp_data:\\n00 \\nfailed count: 0/1\\n'\n",
            g_log, g_conf, g_tmp, g_log, g_dir);
    fclose(f);
    chmod(shell, 0755);
    setenv("TZ_DATE_SHELL", shell, 1);
    setenv("TZ_DATE_CONFIG", g_conf, 1);
    setenv("TZ_DATE_TMP", g_tmp, 1);
    setenv("TZ_DATE_DIR", g_dir, 1);
    setenv("TZ_DATE_NO_VERIFY", "1", 1);    /* the pretended service does not move this host's clock */
    payload_bytes(); sets_and_leaves_things_as_they_were(); no_config_before_none_after();
    tries_again_while_the_route_comes_up(); refusals(); whole_hours_only(); reads_the_clock_back();
    a_new_mark_meanwhile_stays(); cli_files();
    snprintf(c, sizeof c, "rm -rf %s", g_dir);
    if (system(c) != 0) fails++;
    puts(fails ? "FAILED" : "ok");
    return fails != 0;
}
