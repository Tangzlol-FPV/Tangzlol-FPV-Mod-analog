// SPDX-License-Identifier: AGPL-3.0-or-later
/* heading — which way the head points, and pointed a moment ago, from the hub's IMU topic (tg_hub.h). Never waits;
 * the hub's stream runs as long as somebody subscribes. */
#ifndef FINDER_HEADING_H
#define FINDER_HEADING_H

#include "tg_hub.h"

#define HEADING_OLD_US 500000           /* no sample for this long: not known */
/* A sample comes, and is stamped, when the head has gone on: that much later than a cell of the antennas' phases (aim.c). Not measured by itself:
 * with 20 to 50 ms the looks of two searches in the open fit best together, those of one indoors as well as with none (2026-12-28) */
#define HEADING_LATE_US 30000
#define HEADING_REPLY_MS 2000           /* a hub that does not answer: closed, and asked again later */
#define HEADING_AGAIN_MS 5000

enum { HEADING_OFF = 0, HEADING_HELLO, HEADING_SUB, HEADING_ON };       /* what was sent last; ON: it was answered */
/* b: which way the line from the left to the right ear points: north, east, up; north is the stream's own zero */
typedef struct { uint64_t t_us; float b[3], yaw, pitch, roll; } heading_look_t;
#define HEADING_PAST 512                /* samples, 100 a second: what belongs to them may come late */
typedef struct { int fd, step; int64_t since, again; uint64_t at; float yaw, pitch; unsigned n; heading_look_t past[HEADING_PAST]; } heading_t;
#define HEADING_NONE ((heading_t){ .fd = -1 })

static inline uint64_t heading_us(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u;
}

static inline void heading_close(heading_t *h)
{
    tg_hub_close(h->fd);
    h->fd = -1;
    h->step = HEADING_OFF;
    h->at = 0;
}

/* tg_hub_open() and tg_hub_subscribe() wait up to 2 s each for a hub that hangs; the page has keys to answer */
static inline int heading_send(heading_t *h, int step, const char *who)
{
    tg_hub_msg m;
    memset(&m, 0, sizeof m);
    m.hdr = (tg_hub_hdr){ .magic = TG_HUB_MAGIC, .version = TG_HUB_VERSION, .seq = tg_hub__seq() };
    m.hdr.type = step == HEADING_HELLO ? TG_HUB_HELLO : TG_HUB_SUB;
    m.hdr.topic = step == HEADING_HELLO ? 0 : TG_HUB_TOPIC_IMU;
    if (step == HEADING_HELLO) snprintf(m.u.hello.name, sizeof m.u.hello.name, "%s", who);
    const size_t n = sizeof m.hdr + (step == HEADING_HELLO ? sizeof m.u.hello : 0);
    h->step = step;
    h->since = (int64_t)(heading_us() / 1000);
    return send(h->fd, &m, n, MSG_NOSIGNAL | MSG_DONTWAIT) == (ssize_t)n ? 0 : -1;
}
static inline void heading_open(heading_t *h, const char *who)
{
    const int64_t now = (int64_t)(heading_us() / 1000);
    if (h->fd >= 0 || now < h->again) return;
    h->again = now + HEADING_AGAIN_MS;
    struct sockaddr_un a = { .sun_family = AF_UNIX };
    if (tg_hub_socket_path(a.sun_path, sizeof a.sun_path) < 0) return;
    if ((h->fd = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC | SOCK_NONBLOCK, 0)) < 0) return;
    if (connect(h->fd, (struct sockaddr *)&a, sizeof a) < 0 || heading_send(h, HEADING_HELLO, who) < 0) heading_close(h);
}

/* Never waits. What has come since: the newest counts. 1: yaw and pitch are known now */
static inline int heading_now(heading_t *h, const char *who)
{
    tg_hub_msg m;
    heading_open(h, who);
    for (int i = 0, r; h->fd >= 0 && i < HEADING_PAST; i++) {
        if ((r = tg_hub_recv(h->fd, &m, 0)) == 0) break;
        const int answer = r > 0 && (m.hdr.type == TG_HUB_WELCOME || m.hdr.type == TG_HUB_REPLY);
        if (r < 0 || (answer && m.hdr.status != TG_HUB_OK)) { heading_close(h); break; }
        if (answer && h->step == HEADING_HELLO) { if (heading_send(h, HEADING_SUB, who) < 0) heading_close(h); }
        else if (answer) h->step = HEADING_ON;
        if (m.hdr.type != TG_HUB_SAMPLE || m.hdr.topic != TG_HUB_TOPIC_IMU) continue;
        const tg_hub_imu *q = &m.u.imu;
        heading_look_t *l = &h->past[h->n++ % HEADING_PAST];
        *l = (heading_look_t){ .t_us = q->t_us - HEADING_LATE_US, .b = { 2 * (q->x * q->y - q->w * q->z), 1 - 2 * (q->x * q->x + q->z * q->z), -2 * (q->y * q->z + q->w * q->x) } };
        tg_hub_imu_ypr(q, &l->yaw, &l->pitch, &l->roll);
        h->yaw = l->yaw; h->pitch = l->pitch;
        h->at = q->t_us;
    }
    if (h->fd >= 0 && h->step != HEADING_ON && (int64_t)(heading_us() / 1000) - h->since > HEADING_REPLY_MS) heading_close(h);
    return h->at && heading_us() - h->at < HEADING_OLD_US;
}

/* Where the head pointed at t_us, from the samples before and after it. 0: not known (a gap, too long ago, not there yet) */
static inline int heading_at(const heading_t *h, uint64_t t_us, heading_look_t *o)
{
    const unsigned n = h->n < HEADING_PAST ? h->n : HEADING_PAST;
    for (unsigned i = 0; i < n; i++) {
        const heading_look_t *a = &h->past[(h->n - 1 - i) % HEADING_PAST];
        if (a->t_us > t_us) continue;
        if (!i) { *o = *a; return t_us - a->t_us < 30000 + HEADING_LATE_US; }        /* the one for it is still to come */
        const heading_look_t *b = &h->past[(h->n - i) % HEADING_PAST];
        if (b->t_us - a->t_us > 50000) return 0;
        const float f = (float)(t_us - a->t_us) / (float)(b->t_us - a->t_us);
        *o = *a;
        o->t_us = t_us;
        for (int k = 0; k < 3; k++) o->b[k] += f * (b->b[k] - a->b[k]);
        o->yaw = remainderf(a->yaw + f * remainderf(b->yaw - a->yaw, 360), 360);
        o->pitch += f * (b->pitch - a->pitch);
        o->roll = remainderf(a->roll + f * remainderf(b->roll - a->roll, 360), 360);
        return 1;
    }
    return 0;
}
#endif
