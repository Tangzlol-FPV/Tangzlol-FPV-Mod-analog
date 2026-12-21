// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (c) 2026 Tangzlol_FPV (Tangzlol-FPV Mod analog, a fork of tinkerglass)
/*
 * Recording the radio's frames as they arrive, for replaying them on a PC through this mod's own code
 * (analog_view -r): a file of IQP frames one after another, each its 16-byte header and its payload.
 *
 * The thread that takes the frames from the radio must never wait: it copies a frame into a ring in memory and goes
 * on, and a thread of normal priority writes the ring to the file. No lock and no signal between them (later.h says
 * why): the writer looks every few ms. When the ring is full, because the card is slower than the radio, the frame is
 * left out and its samples are added to the next recorded frame's `lost`, which is what the header has that field
 * for: the timing of a replay stays right, and the file says how much is missing.
 *
 * Begin it before the caller raises its own priority: the writer inherits it, and must stay a normal thread.
 *
 * What a file does not hold: the gain of frames the radio did not choose the gain of itself (with the radio
 * following the level, the default, it is in the header's shift), and the settings. radio.log has both.
 */
#ifndef ANALOG_IQREC_H
#define ANALOG_IQREC_H
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "iq_pack.h"

#ifndef O_CLOEXEC
#define O_CLOEXEC 0
#endif
#ifndef O_BINARY
#define O_BINARY 0
#endif

#define IQREC_RING   (32u << 20)        /* bytes: a second of four antennas combined on the radio (31 MB/s) */
#define IQREC_FRAME  65536u             /* no frame is longer (IQP_FRAME_MAX + its header) */
#define IQREC_CHUNK  (1u << 20)         /* most bytes in one write */
#define IQREC_LOOK   4000               /* us between the writer's looks */

/* The bytes that follow a frame's header. The header's n counts samples; a format has 1, 2 or 8 bytes a sample and
 * some a prelude. 0 for a format this file does not know: its frames are not recorded. */
static inline uint32_t iqrec_payload(const struct iqp_frame_hdr *h)
{
    switch (h->fmt & IQP_FMT_MASK) {
    case IQP_FMT_PHASE8:
    case IQP_FMT_IQ44:     return h->n;
    case IQP_FMT_PH8X2:    return h->n ? IQP_PH8X2_PRELUDE + 2u * h->n : 0;
    case IQP_FMT_IQ8X4:    return 8u * h->n;
    case IQP_FMT_IQ8_MRC4: return h->n ? IQP_IQ8_MRC4_PRELUDE + 2u * h->n : 0;
    default:               return 0;
    }
}
static inline int iqrec_known(const struct iqp_frame_hdr *h)
{
    const uint32_t f = h->fmt & IQP_FMT_MASK;
    return f >= IQP_FMT_PHASE8 && f <= IQP_FMT_IQ8_MRC4;
}

/* A request's line: the seconds, then blanks and the folder, or nothing (then *dir is ""). -1: not a request.
 * Changes the line: *dir points into it. */
static inline long iqrec_request(char *line, char **dir)
{
    char *p = line, *end;
    line[strcspn(line, "\r\n")] = 0;
    while (*p == ' ' || *p == '\t') p++;
    const long secs = strtol(p, &end, 10);
    if (end == p || (*end && *end != ' ' && *end != '\t')) return -1;
    while (*end == ' ' || *end == '\t') end++;
    for (char *z = end + strlen(end); z > end && (z[-1] == ' ' || z[-1] == '\t'); ) *--z = 0;
    *dir = end;
    return secs;
}

typedef struct {
    uint64_t bytes;             /* written to the file */
    uint64_t samples;           /* that the recorded frames stand for, with what they say is lost */
    uint32_t frames, left_out;  /* recorded; left out because the ring was full or the frame not known */
    uint64_t tail;              /* samples of frames left out after the last recorded one: no frame's `lost` has them */
    int err;                    /* errno of the write that ended it, or 0 */
    int done;                   /* it has ended: the samples asked for are there, the limit was reached, or err */
} iqrec_report_t;

static struct {
    uint8_t *ring; uint32_t size;
    uint64_t wr, rd;            /* bytes; wr: the radio's thread, rd: the writer's; both atomic */
    int fd;
    pthread_t th; int running;
    int on;                     /* frames are taken; atomic */
    int hold;                   /* tests: the writer waits; atomic */
    uint64_t want, limit;       /* samples to record; bytes the file may get */
    uint64_t taken, queued;     /* samples so far (atomic); bytes put into the ring: the radio's thread only */
    uint64_t skipped;           /* samples of the frames left out since the last one recorded; atomic */
    uint32_t frames, left_out;  /* atomic */
    uint64_t bytes; int err, done;      /* the writer's; atomic */
} g_iqrec;

static void *iqrec_writer(void *arg)
{
    (void)arg;
    for (;;) {
        /* `on` first: once it is 0 the radio's thread puts nothing more into the ring, so the wr read after it is the last */
        const int on = __atomic_load_n(&g_iqrec.on, __ATOMIC_ACQUIRE);
        const uint64_t wr = __atomic_load_n(&g_iqrec.wr, __ATOMIC_ACQUIRE), rd = g_iqrec.rd;
        if (__atomic_load_n(&g_iqrec.hold, __ATOMIC_RELAXED) && on) { usleep(IQREC_LOOK); continue; }
        if (wr == rd) {
            if (!on) break;
            usleep(IQREC_LOOK);
            continue;
        }
        const uint32_t at = (uint32_t)(rd % g_iqrec.size);
        uint64_t n = wr - rd;
        if (n > g_iqrec.size - at) n = g_iqrec.size - at;       /* up to the ring's end; the rest next time */
        if (n > IQREC_CHUNK) n = IQREC_CHUNK;
        const ssize_t w = write(g_iqrec.fd, g_iqrec.ring + at, (size_t)n);
        if (w < 0 && errno == EINTR) continue;
        if (w <= 0) {
            /* the card is full or gone: nothing more is taken, and what is in the ring is given up */
            __atomic_store_n(&g_iqrec.err, w < 0 ? errno : ENOSPC, __ATOMIC_RELAXED);
            __atomic_store_n(&g_iqrec.on, 0, __ATOMIC_RELEASE);
            break;
        }
        __atomic_store_n(&g_iqrec.rd, rd + (uint64_t)w, __ATOMIC_RELEASE);
        __atomic_store_n(&g_iqrec.bytes, g_iqrec.bytes + (uint64_t)w, __ATOMIC_RELAXED);
    }
    /* the file is whole before anyone is told: closing can take as long as the card needs */
    if (close(g_iqrec.fd) != 0 && !g_iqrec.err) __atomic_store_n(&g_iqrec.err, errno, __ATOMIC_RELAXED);
    __atomic_store_n(&g_iqrec.done, 1, __ATOMIC_RELEASE);
    return NULL;
}

/* Begins a file of at most `secs` seconds of samples (at `rate` a second) and `limit` bytes; ring: IQREC_RING, or a
 * test's own size. 0, or -1 with errno: one is running, or no file, memory or thread. */
static inline int iqrec_start_ring(const char *path, unsigned secs, unsigned rate, uint64_t limit, uint32_t ring)
{
    if (g_iqrec.running) { errno = EBUSY; return -1; }
    if (!secs || !rate || ring < 2 * IQREC_FRAME) { errno = EINVAL; return -1; }
    memset(&g_iqrec, 0, sizeof g_iqrec);
    if (!(g_iqrec.ring = malloc(ring))) return -1;
    /* every page is there before the radio's thread writes into it: a page that is missing then would be fetched in
     * that thread, and with little memory left that can take long. Not a memset of zeros: with the malloc before it a
     * compiler makes that a calloc, which touches nothing. */
    for (uint32_t i = 0; i < ring; i += 4096) ((volatile uint8_t *)g_iqrec.ring)[i] = 0;
    ((volatile uint8_t *)g_iqrec.ring)[ring - 1] = 0;
    g_iqrec.size = ring;
    g_iqrec.fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC | O_BINARY, 0644);
    if (g_iqrec.fd < 0) { const int e = errno; free(g_iqrec.ring); g_iqrec.ring = NULL; errno = e; return -1; }
    g_iqrec.want = (uint64_t)secs * rate;
    g_iqrec.limit = limit;
    /* before the writer exists: it ends when it finds `on` 0 and the ring empty */
    __atomic_store_n(&g_iqrec.on, 1, __ATOMIC_RELEASE);
    const int rc = pthread_create(&g_iqrec.th, NULL, iqrec_writer, NULL);
    if (rc != 0) {
        __atomic_store_n(&g_iqrec.on, 0, __ATOMIC_RELEASE);
        close(g_iqrec.fd); unlink(path); free(g_iqrec.ring); g_iqrec.ring = NULL;
        errno = rc;
        return -1;
    }
    g_iqrec.running = 1;
    return 0;
}
static inline int iqrec_start(const char *path, unsigned secs, unsigned rate, uint64_t limit)
{
    return iqrec_start_ring(path, secs, rate, limit, IQREC_RING);
}

/* A frame from the radio: its header, and `have` bytes after it at `body`, which need not follow the header (the
 * viewer's radio_direct leaves them where the radio's transfer put them). Never waits. */
static inline void iqrec_parts(const struct iqp_frame_hdr *hdr, const uint8_t *body, uint32_t have)
{
    if (!__atomic_load_n(&g_iqrec.on, __ATOMIC_ACQUIRE)) return;
    struct iqp_frame_hdr h;
    memcpy(&h, hdr, sizeof h);
    if (h.magic != IQP_MAGIC) return;
    const uint32_t len = (uint32_t)sizeof h + iqrec_payload(&h);
    const uint64_t stands = (uint64_t)h.n + h.lost;
    const uint64_t rd = __atomic_load_n(&g_iqrec.rd, __ATOMIC_ACQUIRE);
    const int whole = iqrec_known(&h) && len - (uint32_t)sizeof h <= have && len <= IQREC_FRAME;
    if (whole && g_iqrec.queued + len > g_iqrec.limit) {
        __atomic_store_n(&g_iqrec.on, 0, __ATOMIC_RELEASE);    /* the file may not grow further */
        return;
    }
    if (!whole || len > g_iqrec.size - (g_iqrec.wr - rd)) {
        __atomic_store_n(&g_iqrec.skipped, g_iqrec.skipped + stands, __ATOMIC_RELAXED);
        __atomic_store_n(&g_iqrec.left_out, g_iqrec.left_out + 1, __ATOMIC_RELAXED);
    } else {
        /* `lost` has 32 bits (280 s of samples): what does not fit waits for the frame after */
        const uint64_t room = UINT32_MAX - (uint64_t)h.lost, add = g_iqrec.skipped < room ? g_iqrec.skipped : room;
        h.lost += (uint32_t)add;
        __atomic_store_n(&g_iqrec.skipped, g_iqrec.skipped - add, __ATOMIC_RELAXED);
        uint32_t at = (uint32_t)(g_iqrec.wr % g_iqrec.size);
        uint8_t head[sizeof h];
        memcpy(head, &h, sizeof h);
        for (uint32_t i = 0; i < sizeof h; i++) g_iqrec.ring[(at + i) % g_iqrec.size] = head[i];
        at = (at + (uint32_t)sizeof h) % g_iqrec.size;
        const uint32_t n = len - (uint32_t)sizeof h;
        uint32_t first = g_iqrec.size - at;
        if (first > n) first = n;
        memcpy(g_iqrec.ring + at, body, first);
        memcpy(g_iqrec.ring, body + first, n - first);
        g_iqrec.queued += len;
        __atomic_store_n(&g_iqrec.wr, g_iqrec.wr + len, __ATOMIC_RELEASE);
        __atomic_store_n(&g_iqrec.frames, g_iqrec.frames + 1, __ATOMIC_RELAXED);
    }
    __atomic_store_n(&g_iqrec.taken, g_iqrec.taken + stands, __ATOMIC_RELAXED);
    if (g_iqrec.taken >= g_iqrec.want) __atomic_store_n(&g_iqrec.on, 0, __ATOMIC_RELEASE);
}

/* A frame from the radio: its header and the bytes after it, `have` of them in all. Never waits. */
static inline void iqrec_frame(const uint8_t *frame, uint32_t have)
{
    struct iqp_frame_hdr h;
    if (have < sizeof h) return;
    memcpy(&h, frame, sizeof h);
    iqrec_parts(&h, frame + sizeof h, have - (uint32_t)sizeof h);
}

/* 1 while frames are still taken */
static inline int iqrec_on(void) { return g_iqrec.running && __atomic_load_n(&g_iqrec.on, __ATOMIC_ACQUIRE); }
/* 1 once one that was begun has its file written and closed: iqrec_stop will not wait then */
static inline int iqrec_done(void) { return g_iqrec.running && __atomic_load_n(&g_iqrec.done, __ATOMIC_ACQUIRE); }

/* What there is, once the file is written and closed: 1, else 0 and nothing. For any thread but the radio's, while
 * frames still come. The ring stays until iqrec_stop: the radio's thread may still be in iqrec_frame. */
static inline int iqrec_report(iqrec_report_t *r)
{
    if (!iqrec_done()) return 0;
    r->bytes = __atomic_load_n(&g_iqrec.bytes, __ATOMIC_RELAXED);
    r->frames = __atomic_load_n(&g_iqrec.frames, __ATOMIC_RELAXED);
    r->left_out = __atomic_load_n(&g_iqrec.left_out, __ATOMIC_RELAXED);
    r->err = __atomic_load_n(&g_iqrec.err, __ATOMIC_RELAXED);
    r->samples = __atomic_load_n(&g_iqrec.taken, __ATOMIC_RELAXED);
    r->tail = __atomic_load_n(&g_iqrec.skipped, __ATOMIC_RELAXED);
    r->done = 1;
    return 1;
}

/* Ends it and says what there is: what is in the ring is written first, which takes as long as the card needs unless
 * iqrec_done() is 1. 0, or -1 when none was running. Only once the radio's thread calls iqrec_frame no more: the
 * ring is given back. */
static inline int iqrec_stop(iqrec_report_t *r)
{
    if (!g_iqrec.running) return -1;
    __atomic_store_n(&g_iqrec.hold, 0, __ATOMIC_RELAXED);
    __atomic_store_n(&g_iqrec.on, 0, __ATOMIC_RELEASE);
    pthread_join(g_iqrec.th, NULL);
    free(g_iqrec.ring);
    g_iqrec.ring = NULL;
    g_iqrec.running = 0;
    if (r) {
        r->bytes = g_iqrec.bytes; r->samples = g_iqrec.taken; r->frames = g_iqrec.frames; r->left_out = g_iqrec.left_out;
        r->tail = g_iqrec.skipped; r->err = g_iqrec.err; r->done = 1;
    }
    return 0;
}
#endif
