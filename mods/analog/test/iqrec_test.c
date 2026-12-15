// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (c) 2026 Tangzlol_FPV (Tangzlol-FPV Mod analog, a fork of tinkerglass)
/* view/iqrec.h: frames come back from the file byte for byte in every format; frames left out while the ring is full
 * are counted in the next one's `lost`, so the samples a file stands for are those that were fed; the file ends at the
 * seconds and at the bytes asked for; an unknown format is left out. Usage: iqrec_test <dir> */
#include <stdio.h>
#include "../view/iqrec.h"

static int g_bad;
#define CHECK(c, ...) do { if (!(c)) { g_bad++; fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__); fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } } while (0)

#define RATE 15360000u
static uint8_t g_frame[IQREC_FRAME];
static uint32_t g_rand = 12345;
static uint32_t rnd(void) { return g_rand = g_rand * 1664525u + 1013904223u; }

/* a frame of `n` samples in `fmt` with random bytes; returns its length */
static uint32_t make(uint32_t fmt, uint16_t seq, uint16_t n, uint32_t lost)
{
    struct iqp_frame_hdr h = { .magic = IQP_MAGIC, .seq = seq, .fmt = (uint8_t)fmt, .shift = 3, .n = n, .peak = 900, .lost = lost };
    const uint32_t body = iqrec_payload(&h) ? iqrec_payload(&h) : n;
    memcpy(g_frame, &h, sizeof h);
    for (uint32_t i = 0; i < body; i++) g_frame[sizeof h + i] = (uint8_t)(rnd() >> 24);
    return (uint32_t)sizeof h + body;
}

/* reads a file as analog_view -r does; returns frames, and the samples they stand for */
static int read_back(const char *path, uint64_t *samples, uint64_t *lost, uint64_t *sum)
{
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    struct iqp_frame_hdr h;
    static uint8_t body[IQREC_FRAME];
    int frames = 0;
    *samples = *lost = *sum = 0;
    while (fread(&h, sizeof h, 1, f) == 1) {
        const uint32_t n = iqrec_payload(&h);
        if (h.magic != IQP_MAGIC || !iqrec_known(&h) || fread(body, 1, n, f) != n) { fclose(f); return -2; }
        for (uint32_t i = 0; i < n; i++) *sum += body[i];
        *samples += h.n + h.lost; *lost += h.lost;
        frames++;
    }
    fclose(f);
    return frames;
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    char path[400];
    snprintf(path, sizeof path, "%s/a.iqp", argv[1]);
    iqrec_report_t r;
    uint64_t samples, lost, sum;

    /* ---- the payload of each format ---- */
    {
        struct iqp_frame_hdr h = { .magic = IQP_MAGIC, .n = 1000 };
        h.fmt = IQP_FMT_PHASE8;         CHECK(iqrec_payload(&h) == 1000, "phase8");
        h.fmt = IQP_FMT_IQ44 | 0x20;    CHECK(iqrec_payload(&h) == 1000, "iq44, with an antenna in fmt");
        h.fmt = IQP_FMT_PH8X2;          CHECK(iqrec_payload(&h) == 2004, "ph8x2");
        h.fmt = IQP_FMT_IQ8X4;          CHECK(iqrec_payload(&h) == 8000, "iq8x4");
        h.fmt = IQP_FMT_IQ8_MRC4 | IQP_FMT_PAUSE; CHECK(iqrec_payload(&h) == 2016, "mrc4, with the pause flag");
        h.fmt = 9;                      CHECK(iqrec_payload(&h) == 0 && !iqrec_known(&h), "unknown");
        h.fmt = IQP_FMT_IQ8_MRC4; h.n = 0; CHECK(iqrec_payload(&h) == 0 && iqrec_known(&h), "a frame of a pause alone has no prelude");
    }

    /* ---- every format, byte for byte ---- */
    {
        CHECK(iqrec_start(path, 100, RATE, 1u << 30) == 0, "start: %s", strerror(errno));
        CHECK(iqrec_start(path, 100, RATE, 1u << 30) < 0 && errno == EBUSY, "a second one is refused");
        static const uint32_t fmts[] = { IQP_FMT_PHASE8, IQP_FMT_IQ44, IQP_FMT_PH8X2, IQP_FMT_IQ8X4, IQP_FMT_IQ8_MRC4 };
        uint64_t fed = 0, want_sum = 0, want_lost = 0;
        int fedn = 0;
        for (int k = 0; k < 400; k++) {
            const uint32_t fmt = fmts[k % 5] | (uint32_t)(k & 3) << 4;
            const uint16_t n = (k % 37 == 5) ? 0 : (uint16_t)(1 + rnd() % ((fmt & IQP_FMT_MASK) == IQP_FMT_IQ8X4 ? 3966 : 15000));
            const uint32_t gone = k % 11 == 3 ? rnd() % 5000 : 0;
            const uint32_t len = make(fmt, (uint16_t)k, n, gone);
            for (uint32_t i = sizeof(struct iqp_frame_hdr); i < len; i++) want_sum += g_frame[i];
            iqrec_frame(g_frame, len + (k & 1 ? 512 : 0));      /* the radio's transfers are longer than their frame */
            fed += n + gone; want_lost += gone; fedn++;
        }
        CHECK(iqrec_on(), "still on");
        CHECK(iqrec_report(&r) == 0, "no report while it runs");
        CHECK(iqrec_stop(&r) == 0, "stop");
        CHECK(iqrec_stop(&r) < 0, "a second stop");
        CHECK(!r.err && r.left_out == 0 && (int)r.frames == fedn && r.samples == fed, "report: err %d, %u left out, %u frames", r.err, r.left_out, r.frames);
        const int back = read_back(path, &samples, &lost, &sum);
        CHECK(back == fedn && samples == fed && lost == want_lost && sum == want_sum, "read back: %d frames of %d, samples %llu of %llu", back, fedn, (unsigned long long)samples, (unsigned long long)fed);
    }

    /* ---- a full ring: frames are left out, and the next recorded one says how many samples ---- */
    {
        CHECK(iqrec_start_ring(path, 100, RATE, 1u << 30, 2 * IQREC_FRAME) == 0, "start, a small ring");
        __atomic_store_n(&g_iqrec.hold, 1, __ATOMIC_RELAXED);   /* a card that does not write */
        uint64_t fed = 0;
        for (int k = 0; k < 40; k++) { iqrec_frame(g_frame, make(IQP_FMT_IQ8_MRC4, (uint16_t)k, 8000, k == 7 ? 100 : 0)); fed += 8000 + (k == 7 ? 100 : 0); }
        const uint32_t out1 = __atomic_load_n(&g_iqrec.left_out, __ATOMIC_RELAXED);
        CHECK(out1 > 20 && out1 < 40, "left out while it does not write: %u", out1);
        __atomic_store_n(&g_iqrec.hold, 0, __ATOMIC_RELAXED);
        for (int i = 0; i < 2000 && __atomic_load_n(&g_iqrec.rd, __ATOMIC_ACQUIRE) != g_iqrec.wr; i++) usleep(1000);
        for (int k = 40; k < 44; k++) { iqrec_frame(g_frame, make(IQP_FMT_IQ8_MRC4, (uint16_t)k, 8000, 0)); fed += 8000; usleep(20000); }
        CHECK(iqrec_stop(&r) == 0 && !r.err, "stop");
        CHECK(r.left_out == out1 && r.frames == 44 - out1 && r.samples == fed, "report: %u left out, %u frames", r.left_out, r.frames);
        const int back = read_back(path, &samples, &lost, &sum);
        CHECK(back == (int)r.frames && samples == fed, "the file stands for all the samples fed: %llu of %llu in %d frames", (unsigned long long)samples, (unsigned long long)fed, back);
        CHECK(lost == 100 + (uint64_t)out1 * 8000, "lost: %llu", (unsigned long long)lost);
    }

    /* ---- it ends after the seconds asked for ---- */
    {
        CHECK(iqrec_start(path, 1, 100000, 1u << 30) == 0, "start, a second at 100 kS/s");
        int k = 0;
        for (; k < 100 && iqrec_on(); k++) iqrec_frame(g_frame, make(IQP_FMT_PHASE8, (uint16_t)k, 8000, 0));
        CHECK(k == 13, "13 frames of 8000 pass 100000 samples: %d", k);
        for (int i = 0; i < 2000 && !iqrec_done(); i++) usleep(1000);
        CHECK(iqrec_done(), "the writer ends by itself");
        iqrec_report_t now;
        CHECK(iqrec_report(&now) == 1 && now.frames == 13 && now.bytes == 13u * 8016 && !now.err, "what there is, before it is ended");
        iqrec_frame(g_frame, make(IQP_FMT_PHASE8, 99, 8000, 0));
        CHECK(iqrec_stop(&r) == 0 && r.frames == 13 && r.samples == 104000 && r.bytes == 13u * 8016, "report: %u frames, %llu bytes", r.frames, (unsigned long long)r.bytes);
        CHECK(read_back(path, &samples, &lost, &sum) == 13, "13 frames in the file");
    }

    /* ---- and at the bytes it may have; an unknown format and a cut frame are left out ---- */
    {
        CHECK(iqrec_start(path, 100, RATE, 3 * 8016 + 100) == 0, "start, room for three frames");
        struct iqp_frame_hdr h;
        make(IQP_FMT_PHASE8, 0, 8000, 0);
        memcpy(&h, g_frame, sizeof h); h.fmt = 9; memcpy(g_frame, &h, sizeof h);
        iqrec_frame(g_frame, 8016);                             /* unknown */
        iqrec_frame(g_frame, 8);                                /* not even a header */
        iqrec_frame(g_frame, make(IQP_FMT_IQ8X4, 1, 3000, 0) - 1);      /* a byte short */
        int k = 0;
        for (; k < 10 && iqrec_on(); k++) iqrec_frame(g_frame, make(IQP_FMT_PHASE8, (uint16_t)k, 8000, 0));
        CHECK(k == 4, "the fourth frame ends it: %d", k);
        CHECK(iqrec_stop(&r) == 0 && r.frames == 3 && r.left_out == 2 && r.bytes == 3u * 8016, "report: %u frames, %u left out, %llu bytes", r.frames, r.left_out, (unsigned long long)r.bytes);
        CHECK(read_back(path, &samples, &lost, &sum) == 3 && lost == 8000 + 3000, "the two left out are in the first one's lost: %llu", (unsigned long long)lost);
    }

    /* ---- no file ---- */
    snprintf(path, sizeof path, "%s/none/a.iqp", argv[1]);
    CHECK(iqrec_start(path, 1, RATE, 1) < 0 && !g_iqrec.running, "a path that is not there");
    CHECK(iqrec_stop(&r) < 0 && !iqrec_on() && !iqrec_done(), "nothing runs");

    if (!g_bad) printf("ok\n");
    return g_bad != 0;
}
