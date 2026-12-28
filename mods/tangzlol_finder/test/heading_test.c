// SPDX-License-Identifier: AGPL-3.0-or-later
/* heading.h against a made-up hub, and aim_file.h: the newest sample counts, a hub that is not there, falls silent or goes away
 * holds nobody up, and a direction is only read back whole and in time. Where the head pointed a moment ago, also after the caller was
 * held up; and datagrams of which every one counts (dgram.h). */
#include <math.h>
#include <pthread.h>
#include <sys/stat.h>
#include "../aim_file.h"
#include "../dgram.h"
#include "../heading.h"

static int fails;
#define CHECK(c) do { if (!(c)) { fails++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

static int g_listen, g_client = -1;
/* one client: HELLO and SUB answered */
static void *hub(void *a)
{
    (void)a;
    const int c = accept(g_listen, NULL, NULL);
    for (int i = 0; i < 2; i++) {
        tg_hub_msg m = { 0 };
        if (recv(c, &m, sizeof m, 0) <= 0) break;
        const int hello = m.hdr.type == TG_HUB_HELLO;
        CHECK(hello == !i && (hello || m.hdr.topic == TG_HUB_TOPIC_IMU));
        m.hdr.type = hello ? TG_HUB_WELCOME : TG_HUB_REPLY;
        memset(&m.u, 0, sizeof m.u);
        send(c, &m, sizeof m.hdr + (hello ? sizeof m.u.welcome : 0), 0);
    }
    __atomic_store_n(&g_client, c, __ATOMIC_RELEASE);
    return NULL;
}
static void sample(float yaw, uint64_t t)
{
    tg_hub_msg m = { .hdr = { TG_HUB_MAGIC, TG_HUB_VERSION, TG_HUB_SAMPLE, TG_HUB_TOPIC_IMU, 0, 1 } };
    m.u.imu.w = cosf(yaw / 2 * 3.14159265f / 180); m.u.imu.z = sinf(yaw / 2 * 3.14159265f / 180); m.u.imu.t_us = t;
    CHECK(send(g_client, &m, sizeof m.hdr + sizeof m.u.imu, 0) > 0);
}

int main(void)
{
    char root[] = "/tmp/tg-heading-XXXXXX", p[200];
    if (!mkdtemp(root)) return 2;
    setenv("TG_RUN_ROOT", root, 1);
    heading_t h = HEADING_NONE;
    const uint64_t t0 = heading_us();
    for (int i = 0; i < 1000; i++) CHECK(!heading_now(&h, "test"));                     /* no hub: asked now and then only */
    CHECK(h.fd == -1 && h.again > 0 && heading_us() - t0 < 500000);

    struct sockaddr_un a = { .sun_family = AF_UNIX };
    CHECK(tg_hub_socket_path(a.sun_path, sizeof a.sun_path) == 0);
    snprintf(p, sizeof p, "%s", a.sun_path);
    *strrchr(p, '/') = 0;
    mkdir(p, 0755);
    g_listen = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0);
    if (bind(g_listen, (struct sockaddr *)&a, sizeof a) < 0 || listen(g_listen, 4) < 0) return 2;
    h = HEADING_NONE;
    /* a hub that hangs: connected, never answered. Nobody waits for it, and it is given up */
    uint64_t t = heading_us();
    for (int i = 0; i < 50; i++) CHECK(!heading_now(&h, "test"));
    CHECK(h.fd >= 0 && h.step == HEADING_HELLO && heading_us() - t < 200000);
    h.since -= HEADING_REPLY_MS + 1;
    CHECK(!heading_now(&h, "test") && h.fd == -1);
    CHECK(!heading_now(&h, "test") && h.fd == -1);                                      /* not at once again */
    close(accept(g_listen, NULL, NULL));

    pthread_t th;
    pthread_create(&th, NULL, hub, NULL);
    h = HEADING_NONE;
    for (int i = 0; i < 200 && h.step != HEADING_ON; i++) { CHECK(!heading_now(&h, "test")); usleep(5000); }
    CHECK(h.fd >= 0 && h.step == HEADING_ON);                                           /* connected, no sample yet */
    pthread_join(th, NULL);
    sample(10, heading_us()); sample(20, heading_us()); sample(-170, heading_us());
    CHECK(heading_now(&h, "test") && fabsf(h.yaw + 170) < 0.1f && fabsf(h.pitch) < 0.1f);
    CHECK(heading_now(&h, "test"));                                                     /* nothing new: still known */
    sample(5, heading_us() - HEADING_OLD_US - 1000);
    CHECK(!heading_now(&h, "test"));                                                    /* the stream stands */
    sample(6, heading_us());
    CHECK(heading_now(&h, "test"));

    /* a moment ago: between two samples, over the seam at 180, not over a gap. A sample is stamped when it comes, and by then the head has
     * gone on */
    heading_look_t l;
    const uint64_t s = heading_us(), late = HEADING_LATE_US;
    sample(170, s - 100000); sample(178, s - 90000); sample(-174, s - 80000); sample(-160, s - 10000); sample(90, s - 1000);
    CHECK(heading_now(&h, "test"));
    CHECK(heading_at(&h, s - 95000 - late, &l) && fabsf(l.yaw - 174) < 0.1f && l.t_us == s - 95000 - late);
    CHECK(fabsf(l.b[0] + sinf(174 * 3.14159265f / 180)) < 0.01f && fabsf(l.b[1] - cosf(174 * 3.14159265f / 180)) < 0.01f && fabsf(l.b[2]) < 0.01f);
    CHECK(heading_at(&h, s - 85000 - late, &l) && fabsf(remainderf(l.yaw - 182, 360)) < 0.1f);
    CHECK(!heading_at(&h, s - 40000 - late, &l));                                       /* 70 ms without a sample */
    CHECK(heading_at(&h, s, &l) && fabsf(l.yaw - 90) < 0.1f && fabsf(l.b[0] + 1) < 0.01f);      /* the newest, while the one for it is not there yet. Turned right to the east: the right ear is south */
    CHECK(heading_at(&h, s - 1000 + 29000, &l) && !heading_at(&h, s - 1000 + 31000, &l));        /* not there yet */
    for (int i = 0; i < 600; i++) { sample((float)(i % 90), s + (uint64_t)i * 10000); if (i % 3 == 0) heading_now(&h, "test"); }
    heading_now(&h, "test");
    /* five seconds are kept: 512 samples, the oldest of them the 88th */
    CHECK(!heading_at(&h, s + 879000 - late, &l) && heading_at(&h, s + 881000 - late, &l) && heading_at(&h, s + 1000000 - late, &l) && fabsf(l.yaw - 10) < 0.1f);
    for (int i = 600; i < 700; i++) sample((float)(i % 90), s + (uint64_t)i * 10000);      /* held up for a second: all of them at one time */
    heading_now(&h, "test");
    CHECK(heading_at(&h, s + 6100000 - late, &l) && fabsf(l.yaw - 70) < 0.1f && heading_at(&h, s + 6990000 - late, &l) && fabsf(l.yaw - 69) < 0.1f);
    close(g_client);
    CHECK(!heading_now(&h, "test") && h.fd == -1);                                      /* it has gone: nothing old is told as new */
    heading_close(&h);
    CHECK(h.fd == -1);
    close(g_listen);

    /* the last direction's file */
    snprintf(p, sizeof p, "%s/analog", root);
    mkdir(p, 0755);
    aim_kept_t k = { .magic = AIM_MAGIC, .from = AIM_FLIGHT, .ms = 1000000, .dir = -33, .err = 20, .db = -70 }, r;
    CHECK(!aim_file_read(&r, 1000000));
    CHECK(aim_file_write(&k) == 0 && aim_file_read(&r, 1000500) && r.dir == -33 && r.from == AIM_FLIGHT);
    CHECK(!aim_file_read(&r, 1000000 + 31 * 60000));                                    /* too old */
    CHECK(aim_file_path(p, sizeof p) == 0 && truncate(p, 7) == 0 && !aim_file_read(&r, 1000500));
    aim_file_forget();
    CHECK(access(p, F_OK) != 0);

    /* every datagram, in order; one of another size is dropped */
    waves_msg_t m = { .magic = WAVES_MAGIC }, got;
    const int in = dgram_listen(WAVES_SOCKET), out = dgram_open();
    CHECK(in >= 0 && !dgram_next(in, &got, sizeof got));
    for (m.n = 1; m.n < 4; m.n++) { CHECK(dgram_send(out, WAVES_SOCKET, &m, sizeof m)); CHECK(dgram_send(out, WAVES_SOCKET, &m, 9)); }
    for (unsigned i = 1; i < 4; i++) CHECK(dgram_next(in, &got, sizeof got) && got.n == i);
    CHECK(!dgram_next(in, &got, sizeof got));
    close(in); close(out);
    dgram_unlink(WAVES_SOCKET);

    snprintf(p, sizeof p, "rm -rf %s", root);
    if (system(p) != 0) fails++;
    printf(fails ? "%d failed\n" : "heading: ok\n", fails);
    return fails != 0;
}
