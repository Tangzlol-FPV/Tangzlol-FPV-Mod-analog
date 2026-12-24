// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (c) 2026 Tangzlol_FPV (Tangzlol-FPV Mod analog, a fork of tinkerglass)
/* guard.c: null4_iq with its samples, its results and its state next to pages that nobody may touch (Windows): a read or a write beyond either end stops the program.
 *   gcc -O2 -std=gnu11 -Dnull4_iq=guarded_iq -Imods/analog/view -c docs/tangzlol/evidence/null4/fuzz.c -o f.o          (or mods/analog/test/null4_test.c)
 *   gcc -O2 -std=gnu11 -Imods/analog/view f.o docs/tangzlol/evidence/null4/guard.c mods/analog/view/null4.c mods/analog/view/mrc4.c -lm -o fuzz
 * With -fsanitize=undefined -fsanitize-trap=undefined for null4.c and mrc4.c as well. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mrc4.h"
#include "null4.h"
enum { PAGE = 4096, ROOM = 32 * PAGE };
static unsigned char *room(void)
{
    unsigned char *p = VirtualAlloc(NULL, ROOM + 2 * PAGE, MEM_COMMIT | MEM_RESERVE, PAGE_NOACCESS); DWORD was;
    if (!p || !VirtualProtect(p + PAGE, ROOM, PAGE_READWRITE, &was)) { printf("no memory\n"); exit(3); }
    return p + PAGE;
}
unsigned long long g_calls;
void guarded_iq(null4_t *m, const int8_t *s, int n, uint32_t pos, int dc, int16_t *yi, int16_t *yq, null4_log_t *log)
{
    static unsigned char *a, *b, *c; static null4_t *st;
    if (!a) { a = room(); b = room(); c = room(); st = (null4_t *)room(); setvbuf(stdout, NULL, _IONBF, 0); }
    const int end = g_calls++ & 1; const size_t k = (size_t)n * 8, y = (size_t)n * 2;
    unsigned char *const pa = end ? a + ROOM - k : a, *const pb = end ? b + ROOM - y : b, *const pc = end ? c + ROOM - y : c;
    /* the state too: at the end of its room, or at the beginning */
    null4_t *const pm = end ? (null4_t *)((unsigned char *)st + ((ROOM - sizeof *m) & ~(size_t)15)) : st;
    memcpy(pa, s, k); memcpy(pm, m, sizeof *m);
    null4_iq(pm, (const int8_t *)pa, n, pos, dc, (int16_t *)pb, (int16_t *)pc, log);
    if (memcmp(pa, s, k)) { printf("the samples were written to\n"); exit(4); }
    memcpy(m, pm, sizeof *m); memcpy(yi, pb, y); memcpy(yq, pc, y);
}
__attribute__((destructor)) static void said(void) { fprintf(stderr, "%llu guarded calls\n", g_calls); }
