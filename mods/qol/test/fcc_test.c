// The fcc hooks, loaded in front of pretended DJI functions (LD_PRELOAD), with a pretended host whose setting "fcc" is a string; the preload is the mod's own qol.c.
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "tg.h"

/* the marker paths the preload was built with (-DMARK_CARD / -DMARK_FACTORY, in a scratch directory) */
#define CARD MARK_CARD
#define FACTORY MARK_FACTORY

extern uint8_t dji_last_value, dji_calls, dji_last_cmd;
extern uint16_t dji_last_param;
int _Z17utilSendEventSynchhhhPvjS_Pjhj(uint8_t, uint8_t, uint8_t, uint8_t, void *, uint32_t, void *, uint32_t *, uint8_t, uint32_t);
int DeviceVTAbilityHAMEnabled_Push(int on);

static const char *g_fcc = "Auto";
static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __func__, __LINE__, #c); fails++; } } while (0)

static void host_log(char level, const char *comp, const char *fmt, ...) { (void)level; (void)comp; (void)fmt; }
static int host_cfg(const char *mod, const char *key, char *out, int outlen) {
    (void)mod;
    if (strcmp(key, "fcc")) return -1;
    return snprintf(out, (size_t)outlen, "%s", g_fcc);
}
static int host_many(const char *mod, int n, const char *const *keys, char *const *out, int outlen) {
    (void)mod; (void)n; (void)keys; (void)out; (void)outlen;
    return -1;                          /* qol.c keeps its defaults: only "fcc" matters here */
}
static int host_path(int kind, const char *mod, char *out, int outlen) {
    (void)kind; (void)mod;
    return snprintf(out, (size_t)outlen, "/tmp");
}
static int host_reg(const char *n, int v, const void *a) { (void)n; (void)v; (void)a; return 0; }
static const void *host_get(const char *n, int v) { (void)n; (void)v; return NULL; }

/* what DJI's function sends: set 9, command 0x76, parameter 0xf001 and its value */
static int sent(uint8_t value) {
    uint8_t msg[3] = { 0x01, 0xf0, value };
    dji_calls = 0; dji_last_value = 99;
    _Z17utilSendEventSynchhhhPvjS_Pjhj(1, 0, 9, 0x76, msg, 3, NULL, NULL, 1, 100);
    return dji_calls == 1 ? dji_last_value : -1;
}

static void lookups(void) {
    g_fcc = "Auto";
    CHECK(access(CARD, F_OK) == -1 && access(FACTORY, F_OK) == -1);    /* the real answer: not on this machine */
    g_fcc = "On";
    CHECK(access(CARD, F_OK) == 0 && access(FACTORY, F_OK) == 0);
    CHECK(faccessat(AT_FDCWD, CARD, F_OK, 0) == 0);
    CHECK(access("/nonexistent/file", F_OK) == -1 && access("/tmp", F_OK) == 0);      /* nothing else is touched */
    g_fcc = "Off";
    errno = 0;
    CHECK(access(CARD, F_OK) == -1 && errno == ENOENT);
    CHECK(faccessat(AT_FDCWD, FACTORY, F_OK, 0) == -1);
    CHECK(access("/tmp", F_OK) == 0);
    CHECK(access("/nonexistent/file", F_OK) == -1);
}

/* Auto follows the real files, at every lookup and every message */
static void auto_follows_files(void) {
    g_fcc = "Auto";
    CHECK(sent(1) == 0 && DeviceVTAbilityHAMEnabled_Push(1) == 0);
    int fd = open(CARD, O_CREAT | O_WRONLY, 0600);
    CHECK(fd >= 0);
    if (fd >= 0) close(fd);
    CHECK(access(CARD, F_OK) == 0 && sent(1) == 1 && DeviceVTAbilityHAMEnabled_Push(1) == 1);
    g_fcc = "Off";
    CHECK(access(CARD, F_OK) == -1 && sent(1) == 0);        /* the file is still there, the setting wins */
    CHECK(access(CARD, F_OK) == -1 && unlink(CARD) == 0);
    g_fcc = "Auto";
    CHECK(access(CARD, F_OK) == -1 && sent(1) == 0);
}

static void messages(void) {
    g_fcc = "Off";
    CHECK(sent(1) == 0);                        /* the 1 the stock UI still remembers */
    CHECK(sent(0) == 0);
    g_fcc = "On";
    CHECK(sent(1) == 1);
    CHECK(sent(0) == 0);                        /* never a 0 made a 1 */
    g_fcc = "Auto";
    CHECK(sent(1) == 0);                        /* no marker here: the real answer is no */
    /* another parameter, another command: as they are */
    g_fcc = "Off";
    uint8_t other[3] = { 0x02, 0xf0, 1 };
    dji_last_value = 99;
    _Z17utilSendEventSynchhhhPvjS_Pjhj(1, 0, 9, 0x76, other, 3, NULL, NULL, 1, 100);
    CHECK(dji_last_value == 1 && other[2] == 1);
    uint8_t ham[3] = { 0x01, 0xf0, 1 };
    _Z17utilSendEventSynchhhhPvjS_Pjhj(1, 0, 9, 0x77, ham, 3, NULL, NULL, 1, 100);
    CHECK(dji_last_value == 1 && ham[2] == 1);
    _Z17utilSendEventSynchhhhPvjS_Pjhj(1, 0, 8, 0x76, ham, 3, NULL, NULL, 1, 100);
    CHECK(dji_last_value == 1 && ham[2] == 1);
}

static void what_the_ui_shows(void) {
    g_fcc = "Off";
    CHECK(DeviceVTAbilityHAMEnabled_Push(1) == 0 && DeviceVTAbilityHAMEnabled_Push(0) == 0);
    g_fcc = "On";
    CHECK(DeviceVTAbilityHAMEnabled_Push(1) == 1 && DeviceVTAbilityHAMEnabled_Push(0) == 0);
    g_fcc = "Auto";
    CHECK(DeviceVTAbilityHAMEnabled_Push(1) == 0);
}

int main(void) {
    int (*init)(const tg_host *) = (int (*)(const tg_host *))dlsym(RTLD_DEFAULT, "tg_mod_init");
    if (!init) { puts("FAIL the preload is not loaded"); return 1; }
    const tg_host host = { .mod_id = "qol", .log = host_log, .cfg_get = host_cfg, .cfg_get_many = host_many, .path = host_path,
                           .service_register = host_reg, .service_get = host_get };
    g_fcc = "Auto";
    /* before the init the hooks only pass through */
    CHECK(access(CARD, F_OK) == -1 && sent(1) == 1 && DeviceVTAbilityHAMEnabled_Push(1) == 1);
    CHECK(init(&host) == 0);
    lookups(); messages(); auto_follows_files(); what_the_ui_shows();
    puts(fails ? "FAILED" : "ok");
    return fails != 0;
}
