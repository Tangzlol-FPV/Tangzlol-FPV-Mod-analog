// SPDX-License-Identifier: AGPL-3.0-or-later
/* Analog FPV and core.hub, made up, around the real program: analog_fake <program> [silent|leaves|echoes]. It sends the level, the antennas' phases and
 * the head's headings as those two do, hears the beeps in the UI's place, and presses the keys: the level page, Up, the direction page while
 * the head goes 45 degrees to each side and back, Back. The drone lies DRONE degrees right of the headings' zero; silent: its battery is
 * empty, nothing is heard on the channel; leaves: Analog FPV is turned off while the direction page is open; echoes: a reflection nearly as
 * strong as the drone's own wave, so that the direction does not become clear, and in the end the pilot stands beside the drone.
 * finder.test.ts looks at what is printed here and at what the program leaves behind. */
#include <math.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include "../analog.h"
#include "../dgram.h"
#include "tg_hub.h"

#define RAD (3.14159265f / 180)
#define DRONE 20
#define LEVEL (-60)
#define EMPTY (-90)
#define BESIDE (-30)
#define UP_MS 1500
#define BACK_MS 12500
#define BACK_SILENT_MS 4500
#define LEAVE_MS 10500
#define BESIDE_MS 11500
#define BACK_LEFT_MS 14500      /* long after the page has seen that no more numbers come (STALE_MS) */
#define LAST_MS 20000
#define LATE_MS 30             /* a heading comes, and is stamped, so long after the head was there (heading.h) */

static int64_t now_us(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000000 + t.tv_nsec / 1000;
}
static float yaw_at(int64_t ms) { return ms < UP_MS ? 0 : 45 * sinf(2 * 3.14159265f * (float)(ms - UP_MS) / 5000); }

/* What the clients ask is answered; client[] hears the samples from then on */
static void hub(int listener, int client[8])
{
    const int c = accept4(listener, NULL, NULL, SOCK_NONBLOCK | SOCK_CLOEXEC);
    for (int i = 0; c >= 0 && i < 8; i++) if (client[i] < 0) { client[i] = c; break; }
    for (int i = 0; i < 8; i++) {
        tg_hub_msg m;
        while (client[i] >= 0) {
            const ssize_t n = recv(client[i], &m, sizeof m, 0);
            if (n == 0) { close(client[i]); client[i] = -1; }
            if (n <= 0) break;
            const int hello = m.hdr.type == TG_HUB_HELLO;
            m.hdr.type = hello ? TG_HUB_WELCOME : TG_HUB_REPLY;
            memset(&m.u, 0, sizeof m.u);
            send(client[i], &m, sizeof m.hdr + (hello ? sizeof m.u.welcome : 0), MSG_NOSIGNAL);
        }
    }
}

int main(int argc, char **argv)
{
    struct sockaddr_un a = { .sun_family = AF_UNIX };
    char dir[200];
    int keys[2], client[8] = { -1, -1, -1, -1, -1, -1, -1, -1 }, status = 0;
    const int silent = argc == 3 && !strcmp(argv[2], "silent"), leaves = argc == 3 && !strcmp(argv[2], "leaves"), echoes = argc == 3 && !strcmp(argv[2], "echoes");
    if (argc != 2 + (silent || leaves || echoes) || tg_hub_socket_path(a.sun_path, sizeof a.sun_path) < 0) return 2;
    snprintf(dir, sizeof dir, "%s", a.sun_path);
    *strrchr(dir, '/') = 0;
    mkdir(dir, 0755);
    const int listener = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_NONBLOCK | SOCK_CLOEXEC, 0), ui = dgram_listen(BEEP_SOCKET), out = dgram_open();
    if (bind(listener, (struct sockaddr *)&a, sizeof a) < 0 || listen(listener, 8) < 0 || ui < 0 || out < 0 || pipe(keys) < 0) { perror("analog_fake"); return 2; }
    signal(SIGPIPE, SIG_IGN);
    const pid_t child = fork();
    if (child == 0) {
        dup2(keys[0], 0);
        close(keys[0]); close(keys[1]);
        execl(argv[1], argv[1], (char *)NULL);
        _exit(127);
    }
    close(keys[0]);

    int beeps = 0, levels = 0, phases = 0, up = 0, back = 0, gone = 0;
    waves_msg_t w = { .magic = WAVES_MAGIC };
    int64_t start = now_us(), imu = start, cell = start, told = start;
    while (!gone) {
        const int64_t now = now_us(), ms = (now - start) / 1000;
        const int db = silent ? EMPTY : echoes && ms > BESIDE_MS ? BESIDE : LEVEL;
        if (ms > LAST_MS) { kill(child, SIGKILL); waitpid(child, &status, 0); printf("it had to be killed\n"); return 1; }
        gone = waitpid(child, &status, WNOHANG) == child;
        hub(listener, client);
        for (; imu <= now; imu += 10000) {
            const float yaw = yaw_at((imu - start) / 1000 - LATE_MS) * RAD;
            tg_hub_msg m = { .hdr = { TG_HUB_MAGIC, TG_HUB_VERSION, TG_HUB_SAMPLE, TG_HUB_TOPIC_IMU, 0, 1 } };
            m.u.imu.w = cosf(yaw / 2); m.u.imu.z = sinf(yaw / 2); m.u.imu.t_us = (uint64_t)imu; m.u.imu.rate_hz = 100;
            for (int i = 0; i < 8; i++) if (client[i] >= 0) send(client[i], &m, sizeof m.hdr + sizeof m.u.imu, MSG_NOSIGNAL);
        }
        for (; cell <= now; cell += 20000) {
            const float yaw = yaw_at((cell - start) / 1000), turn = 21.5f * sinf((DRONE - yaw) * RAD) + 1, other = 21.5f * sinf((110 - yaw) * RAD) + 2, by = echoes ? 0.8f : 0;
            waves_cell_t *c = &w.cell[w.n < WAVES_MOST ? w.n++ : 0];
            *c = (waves_cell_t){ .t_us = (uint64_t)cell, .db = { (int16_t)(10 * db), (int16_t)(10 * db), (int16_t)(10 * db), (int16_t)(10 * db) }, .gain = 40, .frames = 100 };
            if (!silent) { c->re[0] = (int16_t)(30000 * (cosf(turn) + by * cosf(other)) / (1 + by)); c->im[0] = (int16_t)(30000 * (sinf(turn) + by * sinf(other)) / (1 + by)); }
        }
        if (now - told >= 200000 && !(leaves && ms > LEAVE_MS)) {
            const finder_sample_t s = { .magic = FINDER_MAGIC, .db = (int16_t)db, .lines = silent ? 0 : 95, .four = 1,
                                        .ant = { (int8_t)db, (int8_t)db, (int8_t)db, (int8_t)db }, .channel = "R6" };
            told = now;
            levels += dgram_send(out, FINDER_SOCKET, &s, sizeof s);
            phases += dgram_send(out, WAVES_SOCKET, &w, sizeof w);
            w.n = 0;
        }
        beep_msg b;
        while (dgram_next(ui, &b, sizeof b)) beeps += b.magic == BEEP_MAGIC && b.n > 0 && b.n <= BEEP_MAX;
        if (!up && ms > UP_MS) up = write(keys[1], "UP\n", 3) == 3;
        if (!back && ms > (silent ? BACK_SILENT_MS : leaves ? BACK_LEFT_MS : BACK_MS)) back = write(keys[1], "BACK\n", 5) == 5;
        usleep(4000);
    }
    dgram_unlink(BEEP_SOCKET);
    unlink(a.sun_path);
    printf("exit %d, levels %d, phases %d, beeps %d\n", WIFEXITED(status) ? WEXITSTATUS(status) : -1, levels, phases, beeps);
    return 0;
}
