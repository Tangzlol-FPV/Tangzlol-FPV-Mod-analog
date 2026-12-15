# Code Review — Tangzlol-FPV Mod Analog, Phase 5, Round 1 (I/Q Recorder)

- **Reviewer model:** Gemini 4 Neon (High)
- **Repository:** `C:\Users\thani\tzmod-review\p5r1\repo` (unmodified)
- **Commit reviewed:** `d9e19d81a89d44100cf9edccf5e50beacdb34f9e` (`d9e19d8`), reviewing `git diff 8f8035b d9e19d8 -- mods/analog`
- **Scope verified:** 5 files touched (`mods/analog/view/iqrec.h`, `mods/analog/view/view.c`, `mods/analog/test/iqrec_test.c`, `mods/analog/test/iqrec.test.ts`, `mods/analog/README.md`). Confirmed `git diff --stat 8f8035b d9e19d8` touches nothing outside `mods/analog` and does not touch `mods/analog/hook/` or `mods/analog/view/load.c`.

---

## Findings

### [BLOCKER] 1. Startup race in `iqrec_start_ring()` can kill the writer thread immediately

- **Where:** `mods/analog/view/iqrec.h:120-134` vs `mods/analog/view/iqrec.h:83-92`
- **Detail:** `iqrec_start_ring()` zeroes `g_iqrec` (`on = 0`, `wr = 0`, `rd = 0`), spawns `iqrec_writer` via `pthread_create()` at line 127, and only sets `g_iqrec.running = 1` and `__atomic_store_n(&g_iqrec.on, 1, __ATOMIC_RELEASE)` at lines 132–133 **after** `pthread_create()` returns.
- Inside `iqrec_writer()`:
  ```c
  const int on = __atomic_load_n(&g_iqrec.on, __ATOMIC_ACQUIRE);
  const uint64_t wr = __atomic_load_n(&g_iqrec.wr, __ATOMIC_ACQUIRE), rd = g_iqrec.rd;
  ...
  if (wr == rd) {
      if (!on) break;
  ```
- If `iqrec_writer` runs line 85 before the caller executes line 133, it observes `on == 0` and `wr == rd == 0`, immediately breaks out of the loop, closes `g_iqrec.fd`, sets `g_iqrec.done = 1`, and exits. The caller then sets `g_iqrec.running = 1` and `g_iqrec.on = 1`.
- **Why this matters on Goggles 3:** At `view.c:963-964`, `main` is still `SCHED_OTHER`, whereas `reader` (`SCHED_FIFO` 10), `pacer` (`SCHED_FIFO` 7), and `scaler` (`SCHED_FIFO` 4) are already running alongside DJI's services on the 4 cores. If `main` is preempted right after `clone()` wakes the child thread on another core, this race fires. The result is a silent 0-byte file (`err = 0`), `rec_end(0)` immediately logs `0.0 s, 0 frames, 0 MB`, and `cleaner` still sees `on == 1`, filling the 32 MiB ring and dropping every subsequent frame until `want` is reached.
- **Fix:** Because `iqrec_start_ring()` already `memset`s `g_iqrec` (requiring no concurrent producer; in `view.c`, `cleaner` is created afterward at line 970), set `g_iqrec.on = 1` **before** `pthread_create()` (and reset `g_iqrec.on = 0` in the `pthread_create()` failure path before `free(g_iqrec.ring)`).

---

### [MAJOR] 2. `rec_end(1)` blocks before `screen_close()` at `out:`, risking `SIGKILL` by `service.c` before panel timing is restored

- **Where:** `mods/analog/view/view.c:1008-1026`, interacting with `mods/analog/view/service.c:36, 139-146, 214-215`
- **Detail:** At `out:`, `rec_end(1)` (`iqrec_stop()`) runs at line 1013 **before** `scaling`/`pacing` teardown, `hud_stop()`, `screen_close()`, and `radio_close()`.
- When the user leaves analog, changes channel, or opens the channel list / Album playback (`list.lock`), `service.c:finish()` sends `SIGTERM` to `analog_view` and waits at most `QUIT_MS = 900 ms` before sending `SIGKILL`.
- If a recording is still active at that moment, `iqrec_stop()` calls `pthread_join(g_iqrec.th, NULL)` to flush up to 32 MiB of buffered frames to storage and `close(fd)`. On eMMC or SD card (especially with 32 MiB queued plus kernel dirty-page writeback), flushing can easily exceed 900 ms. `service.c` will then `SIGKILL` `analog_view` before `screen_close()` runs.
- Per `mods/analog/README.md:243-245`, failing to restore the panel's timing before DJI's video player runs (e.g., when entering Album playback) *"would bring the panel to a standstill after a video"* until analog restarts or the goggles power-cycle.
- **Fix:** Restore display and radio teardown (`scaling`, `pacing`, `hud_stop()`, `screen_close()`, `radio_close()`) **before** `rec_end(1)` (keeping `later_stop()` after `rec_end(1)` so `flight_log()` still flushes). Even better, if `rec_end(1)` is called due to `g_exit` (signal), consider whether draining a full 32 MiB buffer should still happen after `screen_close()` so a `SIGKILL` at 900 ms can at worst truncate the `.iqp` file, never strand the panel timing.

---

### [MAJOR] 3. `rec_end(0)` calls blocking `fprintf(stderr, ...)` directly on `main`'s real-time `SCHED_FIFO` decode loop

- **Where:** `mods/analog/view/view.c:858-868`, called per decoded block at `view.c:1006`
- **Detail:** In service mode, `stderr` is redirected to `run/analog/service.log` on `/data` flash (`service.c:115-120`). `later.h:3-5` specifically forbids the picture's `SCHED_FIFO` threads from writing to flash/stderr directly, and existing code in `view.c:168, 175` routes stderr output through `later(LATER_LOG, "", t)`.
- When a recording finishes while live video is still running, `rec_end(0)` executes on `main` (`SCHED_FIFO` prio 5) and calls `fprintf(stderr, ...)` directly at line 866 — right after flash has been heavily loaded with hundreds of MB of I/Q writes and `close(fd)`. A synchronous `write(2, ...)` to flash can stall `main`'s decode loop and hitch the pilot's picture.
- **Fix:** When `!wait && g_status` (or whenever `g_status` is set), format into a stack buffer and emit via `later(LATER_LOG, "", buf)` instead of calling `fprintf(stderr, ...)` directly from the live loop.

---

### [MINOR] 4. Lazy demand-paging of the 32 MiB ring causes 8,192 minor page faults inside `SCHED_FIFO` `cleaner` on the first lap

- **Where:** `mods/analog/view/iqrec.h:121`, `iqrec.h:164-170`
- **Detail:** `malloc(IQREC_RING)` (32 MiB) on Linux/bionic uses anonymous `mmap()` with lazy zero-fill. None of the 8,192 4-KiB pages are backed until `cleaner` (`SCHED_FIFO` prio 6) writes to them in `iqrec_frame()` during the first ~1 s (at 31 MB/s) or ~0.26 s (at 123 MB/s).
- Besides 4–8 minor page faults per frame on the first lap, if memory is tight on Goggles 3 (`host/web/src/lib/demo.ts:14` shows ~450 MB total RAM, ~196 MB available), a page fault inside `cleaner` can trigger synchronous kernel direct reclaim or OOM mid-stream instead of failing upfront.
- **Fix:** Pre-touch the ring in `iqrec_start_ring()` (e.g., `memset(g_iqrec.ring, 0, ring)` or touch one byte per 4096 bytes), which runs before `first_in_line(5)` and before `cleaner` starts.

---

### [MINOR] 5. `replay()` prevents `r->u.bytes` overflow, but allows `r->u.h.n > OFFSET_BLOCK` (8192), overflowing `block_t.ph` in `clean()`

- **Where:** `mods/analog/view/view.c:622-624` vs `mods/analog/view/view.c:409, 481-520` and `mods/analog/view/offset.h:9`
- **Detail:** `replay()` checks `r->u.h.magic != IQP_MAGIC || !iqrec_known(&r->u.h) || body + sizeof r->u.h > sizeof r->u.bytes`. Since `iqrec_payload()` returns at most `8 * 65535 = 524280`, `body + 16` cannot overflow `uint32_t`, so `r->u.bytes` (32,768 bytes) **cannot** be overflowed.
- However, `clean()` writes `b->n = r->u.h.n` samples into `block_t.ph[OFFSET_BLOCK]` (`8192` bytes). A crafted (or >8192-sample) file with:
  - `IQP_FMT_PHASE8` or `IQP_FMT_IQ44` (`n` up to `32752` — pre-existing), or
  - `IQP_FMT_PH8X2` (`n` up to `16374` — newly accepted by this commit)
  passes `replay()` and overflows `b->ph[8192]` inside `clean()` / `pair_phase()`, corrupting `C.b[]`. (`IQP_FMT_IQ8_MRC4` clamps `b->n` to `IQLP_MAX = 8192` at line 513, silently discarding samples beyond 8192; `IQP_FMT_IQ8X4` is naturally bounded to `n <= 4094`.)
- All real frames produced by `radio.c:510-511` have `n <= 8182 <= OFFSET_BLOCK`.
- **Fix:** Add `|| r->u.h.n > OFFSET_BLOCK` to the validation guard at `view.c:623`.

---

### [MINOR] 6. `rec_end(0)` can silently drop its `radio.log` completion line when colliding with `flight_report()`

- **Where:** `mods/analog/view/view.c:858-868`, `view.c:1005-1006`, `mods/analog/view/later.h:80-89`
- **Detail:** `flight_report()` runs every 10 s (line 1005) and puts a line into the single `LATER_FLIGHT` slot; `later_to()` returns `0` and drops any new line while `full == 1`. Immediately on the next line (1006), `rec_end(0)` sets `said = 1` unconditionally and calls `flight_log(...)` on the same `LATER_FLIGHT` slot.
- Because the documented example is `echo 20 > .../record_iq` (a multiple of 10 s), recording completion will frequently coincide with `flight_report()` at `t = 10/20/30 s`, dropping the completion summary from `radio.log` with no retry.
- **Fix:** Have `flight_log()` return `later_to(...)`, and in `rec_end(0)` only set `said = 1` once `flight_log()` (and `later(LATER_LOG, ...)`) has been accepted (or when `!g_status` / `wait`).

---

### [MINOR] 7. Request parsing, path truncation, and `statvfs` minor issues in `rec_asked()` / `rec_begin()`

- **Where:** `mods/analog/view/view.c:818-854`
- **Detail:**
  1. **Whitespace in `record_iq` (`view.c:842-845`):**
     - Trailing spaces after the folder path (e.g., `"20 /mnt/media_rw/sdcard0 "`) remain in `dir` and cause `statvfs()` to fail with `ENOENT`.
     - A tab separator (`"20\t/mnt/..."`) is missed by `strchr(line, ' ')`, silently recording to `/data/tinkerglass/data/analog` instead of the requested folder.
     - Leading whitespace (`" 20"`) splits at index 0 and fails with `0 s asked for`.
     - `strtol(line, NULL, 10)` ignores trailing non-digits (e.g. `"20x"`).
  2. **Status path without `/` (`view.c:847, 852`):** If `analog_view` is invoked manually with `-s analog.status` (no `/`), `beside_status(dir, ..., "")` produces `""`, and `snprintf(path, ..., "%s/iq-...", dir, ...)` produces `"/iq-..."` in `/` instead of `"./iq-..."`. (Does not occur under `service.c`, where `g_status` is an absolute path.)
  3. **CLI `-o` path truncation (`view.c:819-822`):** If `-o <path>` exceeds 399 bytes, `dir[400]` truncates it, so `statvfs(dir, &v)` checks a truncated path instead of the parent of `path`. Check `snprintf` return length.
  4. **`f_frsize == 0` fallback (`view.c:825`):** `(uint64_t)v.f_bavail * v.f_frsize` omits the `v.f_frsize ? v.f_frsize : v.f_bsize` fallback used in `device/core/link/link.c:686`. On a filesystem reporting `f_frsize == 0`, this fails safe (`room == 0`, refuses recording), but matching `link.c` is cleaner.

---

### [MINOR] 8. `iqrec.h` accounting edge cases (`uint32_t skipped` wrap, trailing skipped samples, limit-vs-ring-full order)

- **Where:** `mods/analog/view/iqrec.h:75, 150-176`
- **Detail:**
  1. **`uint32_t` overflow on long stalls (`iqrec.h:75, 150, 153, 159`):** At 15.36 MS/s, `UINT32_MAX` samples is **279.6 s**, while `REC_SECS_MAX` is **600 s**. If storage stalls for > 279.6 s while frames keep arriving, `g_iqrec.skipped` (`uint32_t`) wraps silently (and `h.lost` in `struct iqp_frame_hdr` is also `uint32_t`).
  2. **Trailing dropped samples at end of recording (`iqrec.h:152-176`):** If frames are dropped right before the recording stops (`want` reached on a dropped frame, byte `limit` hit, or `iqrec_stop()` called while `skipped > 0`), those samples are included in `r.samples` (`g_iqrec.taken`) and `r.left_out`, but never written into any recorded frame's `lost` field — so `r.samples` exceeds the sum of `h.n + h.lost` in the file.
  3. **Check order (`iqrec.h:152` vs `155`):** Because ring-full (`len > g_iqrec.size - (g_iqrec.wr - rd)`) is checked before `g_iqrec.queued + len > g_iqrec.limit`, if the byte limit has already been reached while the ring is full, subsequent frames are counted as `left_out` and added to `taken` until the ring drains enough to reach the `else if`. Checking `queued + len > limit` before ring-full stops immediately once the byte budget is spent.

---

### [MINOR] 9. Gaps in `mods/analog/test/iqrec_test.c`

- **Where:** `mods/analog/test/iqrec_test.c:28-45, 67-145`
- **Detail:**
  1. **Not byte-for-byte:** The test description claims frames come back *"byte for byte"*, but `read_back()` only checks an additive byte sum (`*sum += body[i]`). Byte permutations, off-by-one wrap corruption that rearranges bytes, or corrupted `seq`/`shift`/`peak` header fields would pass.
  2. **Ring wrap-around is unverified for data integrity and header splits:**
     - Test 1 (`every format`, lines 68–90) feeds ~6 MiB into the 32 MiB default ring — it **never wraps**.
     - Test 2 (`full ring`, lines 93–108) wraps a payload body once on frame 40, but **never checks `sum` or payload contents** (line 106 only checks `back`, `samples`, `lost`), and every frame length (`16032`) and the ring size (`131072`) are multiples of 16, so the 16-byte header **never splits across the ring boundary**.
  3. **Untested paths:** `write()` error path (`ENOSPC` / `EIO` / `EBADF` / partial write), invalid `iqrec_start_ring()` args (`secs == 0`, `rate == 0`, `ring < 2 * IQREC_FRAME`), trailing `skipped` on stop, multi-lap concurrent producer/consumer wrap-around stress, and all `view.c` code (`replay()`, `rec_asked()`, `rec_begin()`, `rec_end()`).

---

### [NOTE] 10. `/data` partition guard (200 MB free), persistent `.iqp` files, and SD card usage

- **Where:** `mods/analog/view/view.c:815, 825-827`, `mods/analog/README.md:266-280`
- **Detail:**
  - The repository contains **no measured `df /data` from the Owner's Goggles 3** yet. `host/web/src/lib/demo.ts:18` shows `/data` as ~488 MB total (~455 MB free), whereas `host/core/test/sysinfo.test.ts:19` uses a ~3.9 GB fixture.
  - Keeping 200 MB free (`REC_KEEP_FREE = 200ull << 20`) is a reasonable guard against exhausting `/data` in a single recording: normal Android/DJI/TinkerGlass runtime files (`radio.log` <= 4 MB, `service.log` <= 256 KB, staged uploads ~3–10 MB, configs/state) and ext4/f2fs metadata overhead fit easily inside 200 MB, and if `/data` were ever filled by another writer concurrently (since `statvfs` is checked once at start), `iqrec_writer` stops cleanly on `ENOSPC`.
  - **Practical cautions:**
    - If real `/data` is ~488 MB (~455 MB free), 200 MB free leaves ~255 MB (~8 s at 31 MB/s with `cp_offload`, or ~2 s at 123 MB/s without it).
    - Recorded `iq-*.iqp` files are **never auto-deleted** and persist across reboots; forgetting to delete them leaves `/data` parked near the 200 MB floor and repeated 31–123 MB/s writes add internal eMMC wear.
    - Check `df -h /data` on the goggles first, and prefer writing to the removable SD card (`/mnt/media_rw/sdcard0`, already used by `mods/analog/gen/tg_analog_contract.h:5` and `host/core/src/sysinfo.ts:81`) once write access / SELinux is verified on hardware.

---

### [NOTE] 11. Other small observations

- **`iqrec_start_ring()` failure cleanup (`iqrec.h:127-131`):** If `pthread_create()` fails after `open()`, the freshly created/truncated empty file is closed without `unlink(path)`, and `errno` is forced to `EAGAIN` rather than propagating `pthread_create()`'s error code.
- **32 MiB ring lifetime (`iqrec.h:185`, `view.c:858-868`):** By design, `rec_end(0)` only calls `iqrec_report()` and never `iqrec_stop()`, so the 32 MiB ring remains allocated for the rest of the viewing session until channel change or exit. Worth keeping in mind on a ~450 MB RAM device.
- **Startup order (`view.c:947-965`):** `rec_begin()`/`rec_asked()` runs after `radio_start()`, while `radio.c`'s reader thread is already filling its 128-frame ring (~33–68 ms). A slow `open()` or `memset()` on flash/SD could cause initial startup ring overruns (accounted into `R.carry`, harmless, though running `rec_begin`/`rec_asked` before `radio_start()` avoids them).
- **Thread priority inheritance (`iqrec.h:127`, `view.c:963-969`):** `iqrec_writer` inherits `SCHED_OTHER` only because `rec_begin`/`rec_asked` is called before `first_in_line(5)`. This holds today; a brief comment in `iqrec.h` (matching `later.h:71`) would protect future callers.
- **`iqrec.test.ts` temp helper:** Uses `mkdtempSync` directly instead of `tmpDir` from `host/leftovers.ts` (minor style inconsistency with `later.test.ts`; `linuxC.after` still cleans up `BIN`).

---

## Point-by-Point Answers to Review Checklist

1. **`iqrec.h` correctness:**
   - **Ring wrap-around & steady-state atomics:** Once started, the SPSC ring logic is sound. `wr` and `rd` are monotonic `uint64_t` byte counters (no wrap in practice), `size - (wr - rd)` cannot underflow, producer acquires `rd` before writing ring bytes and releases `wr` after, consumer acquires `wr` before `write()` and releases `rd` after. The `memcpy` split (`first = min(size - at, body)`) and byte-wise header copy wrap accurately with no out-of-bounds access.
   - **`on`-then-`wr` rule:** Sound for shutdown! On normal completion (`want` or `limit`), producer writes `wr`/`frames`/`taken` before releasing `on = 0`; writer acquires `on == 0` before loading `wr`, guaranteeing it sees the final `wr`. On `iqrec_stop()`, the caller joins `cleaner` first, so `main`'s release of `on = 0` happens-after `cleaner`'s final `wr`. On `write()` error (`w <= 0`), writer sets `err` (`EINTR` retried; `w == 0` mapped to `ENOSPC`), sets `on = 0`, breaks, closes `fd` (recording `close()` errno if `!err`), and releases `done = 1`; `iqrec_report()` acquires `done == 1`, synchronizing all counters (with at most 1 in-flight frame discrepancy on a `write()` error, no UB data race).
   - **Critical flaw:** The startup race in `iqrec_start_ring()` (**Finding 1, BLOCKER**) breaks `on`-then-`wr` at thread start because `iqrec_writer` starts while `on == 0`.
   - **No deadlock, UAF, or lost wake-up:** Writer polls every `IQREC_LOOK` (4 ms) instead of blocking on a condvar; `ring` is only freed in `iqrec_stop()` after `pthread_join(cl)` and `pthread_join(g_iqrec.th)`.
   - **`iqrec_payload()` & `iqrec_known()`:** Verified against `view/iq_pack.h`, `hook/hook.c:1230-1232`, `view/radio.c:333-334`, and `view/view.c:475-522` (`clean()`):
     - `IQP_FMT_PHASE8` (1): `h->n` (1 B/sample, no prelude) — **correct**
     - `IQP_FMT_IQ44` (2): `h->n` (1 B/sample, no prelude) — **correct**
     - `IQP_FMT_PH8X2` (3): `h->n ? 4 + 2*h->n : 0` — **correct**
     - `IQP_FMT_IQ8X4` (4): `8*h->n` — **correct**
     - `IQP_FMT_IQ8_MRC4` (5): `h->n ? 16 + 2*h->n : 0` — **correct**
     - `h->n == 0`: `clean()` (`view.c:479`) and `heard()` (`view.c:668`) both return/skip without reading prelude or payload when `h->n == 0`, so omitting the prelude when `h->n == 0` is consistent across `iqrec_frame()`, `replay()`, and `clean()`. Both functions mask with `IQP_FMT_MASK` (`0x0f`), properly ignoring antenna bits and `IQP_FMT_PAUSE`.

2. **Real-time cost & `rec_end()` safety:**
   - **Not recording:** `iqrec_frame()` does one `__atomic_load_n(&g_iqrec.on, __ATOMIC_ACQUIRE)` and returns (~ns/frame); `rec_end(0)` checks `g_iqrec.running == 0` and returns immediately.
   - **While recording:** `iqrec_frame()` is lock-free and wait-free (no syscalls/mutexes), copying 8–31 KiB per frame (~3–20 µs/frame once resident). However, lazy demand-paging causes 8,192 minor page faults in `cleaner` on the first lap (**Finding 4**).
   - **`rec_end(0)` stalling the picture:** **Yes — Finding 3 (MAJOR):** direct `fprintf(stderr, ...)` writes to `service.log` on flash from `main`'s `SCHED_FIFO` loop right as recording finishes.
   - **`rec_end(1)` at `out:`:** Safe on all early `goto out;` paths (before `rec_begin`/`rec_asked`, `g_iqrec.running == 0` so `iqrec_stop()` returns `-1` immediately; on `pthread_create(&cl)` failure at line 970, `cleaning == 0` and `iqrec_stop()` cleanly joins the writer and frees the ring while `later_stop()` is still alive). However, ordering `rec_end(1)` **before** `screen_close()` exposes panel timing restoration to `service.c`'s 900 ms `SIGKILL` (**Finding 2, MAJOR**).

3. **`view.c`'s `replay()`:**
   - New payload length via `iqrec_payload(&r->u.h)` + `iqrec_known(&r->u.h)` is right for all 5 formats.
   - Crafted or truncated files **cannot** overflow `r->u.bytes` (32,768 bytes); truncated payload returns `-1` cleanly.
   - However, `replay()` does not check `r->u.h.n <= OFFSET_BLOCK` (8192), so a crafted file can overflow `block_t.ph[8192]` downstream in `clean()` (**Finding 5, MINOR**).

4. **`rec_asked()` / `rec_begin()` / `/data` safety:**
   - `unlink(ask)` happens immediately after reading, ensuring one-shot behavior even on bad input or error.
   - Missing folder fails cleanly at `statvfs()` (`ENOENT`); read-only folder fails cleanly at `open()` (`EROFS`/`EACCES`) and frees the 32 MiB ring.
   - Minor parsing/truncation edge cases noted in **Finding 7**.
   - 200 MB free guard is adequate for single-shot `/data` protection, with the caveats on unknown real `/data` size and non-auto-deleted `.iqp` files in **Finding 10**.

5. **Tests (built and run):**
   - See **Finding 9** for coverage analysis and **Commands Run** below for build/execution output.

6. **Impact when no recording is requested & upstream tests:**
   - Picture path when no recording is asked for is functionally unchanged: one `fopen(..., "r")` (`ENOENT`) at startup, one atomic load (`0`) per frame in `cleaner`, one plain load (`0`) per block in `main`, and no-op at `out:`.
   - From inspecting `mods/analog/test/`, no upstream test compiles or invokes `view.c` (`service_test.c` spawns itself as a mock child; all other C tests compile individual modules directly). Upstream tests will not be broken; `iqrec.test.ts` adds one new `linuxC` test suite.

7. **Readiness for RAM install (`tg dev push`):**
   - **Not ready yet.** Findings 1 (BLOCKER), 2 (MAJOR), and 3 (MAJOR) are small, straightforward fixes (~15 lines total) that should be made before pushing to the goggles.

---

## Commands Run & Output

All builds and test runs were placed in `%TEMP%\p5r1_iqrec_test` (subsequently removed); nothing inside `C:\Users\thani\tzmod-review\p5r1\repo` was created, modified, or deleted.

1. **Git inspection (read-only):**
   - `git -C C:\Users\thani\tzmod-review\p5r1\repo log -n 5 --oneline`
   - `git -C C:\Users\thani\tzmod-review\p5r1\repo diff --stat 8f8035b d9e19d8 -- mods/analog`
   - `git -C C:\Users\thani\tzmod-review\p5r1\repo diff --stat 8f8035b d9e19d8`
   - Confirmed 5 files changed (`488 insertions(+), 5 deletions(-)`), HEAD at `d9e19d81a89d44100cf9edccf5e50beacdb34f9e`, working tree clean.

2. **Compile `iqrec_test.c`:**
   ```powershell
   C:\Users\thani\tools\w64devkit\bin\gcc.exe -O2 -Wall -Wextra -Werror -std=gnu11 -pthread -o "$tmp\iqrec_test.exe" "C:\Users\thani\tzmod-review\p5r1\repo\mods\analog\test\iqrec_test.c"
   ```
   - Compiler: `gcc.exe (GCC) 16.2.0`
   - Result: `BUILD_EXIT=0` (zero warnings, zero errors).

3. **Run `iqrec_test.exe` (sequential + parallel stress):**
   - 30 sequential runs (`iqrec_test.exe $tmp`): `TOTAL_RUNS=30 FAILS=0` (each printed `ok`, exit 0).
   - 320 parallel runs (16 concurrent PowerShell jobs × 20 iterations in separate subdirs `w1..w16`): `PARALLEL_RUNS=320 FAILS=0`.
   - *(Note: Finding 1 did not reproduce under winpthreads on Windows because `CreateThread` startup latency far exceeds the ~5 ns between `pthread_create()` returning and `g_iqrec.on = 1`, unlike Linux `clone()` under `SCHED_FIFO` preemption on Goggles 3.)*

## Not Checked

- **Android NDK / aarch64-linux-android clang build of `view.c` (`analog_view`):** Not compiled (only inspected statically against `host/cli/src/build.ts` flags `-O2 -O3 -Wall -Wextra -Wno-unused-parameter -std=gnu11 -D_FORTIFY_SOURCE=2`).
- **Linux execution / ASan / UBSan / TSan (`iqrec.test.ts` via `linuxC`):** Not run (Windows host only).
- **Hardware execution on DJI Goggles 3:** Not tested (no device/adb/USB); actual `/data` partition size, eMMC/SD write throughput, SELinux policy on `/mnt/media_rw/sdcard0`, and live CPU/picture impact during recording are unmeasured.
- **End-to-end `analog_view -r` PC replay** of a recorded `.iqp` file.

---

HOLD
