# Code Review — Tangzlol-FPV Mod Analog, Phase 5, Round 2 (I/Q Recorder, Re-Review)

- **Reviewer model:** Gemini 4 Neon (High)
- **Repository:** `C:\Users\thani\tzmod-review\p5r2\repo` (unmodified, verified clean via `git status --porcelain`)
- **Commit reviewed:** `af2370ea6424e44c64455b0d695f98e1cdc2ee07` (`af2370e`), reviewing `git diff d9e19d8 af2370e -- mods/analog` and full feature `git diff 8f8035b af2370e -- mods/analog`
- **Scope verified:** `git diff --name-only 8f8035b af2370e` touches 5 files (`mods/analog/README.md`, `mods/analog/test/iqrec.test.ts`, `mods/analog/test/iqrec_test.c`, `mods/analog/view/iqrec.h`, `mods/analog/view/view.c`); round 2 (`d9e19d8..af2370e`) touches 4 of them (`199 insertions(+), 42 deletions(-)`). Neither `mods/analog/hook/` nor `mods/analog/view/load.c` was touched.

---

## Findings (Round 2)

No **BLOCKER** or **MAJOR** defects remain.

### [MINOR] 1. `malloc` + `memset(g_iqrec.ring, 0, ring)` is folded into `calloc` at `-O2`, defeating the page pre-touch (Round 1 Finding 4 partly resolved)

- **Where:** `mods/analog/view/iqrec.h:139-142`
- **Detail:** `iqrec_start_ring()` allocates the 32 MiB ring and attempts to pre-fault every page with:
  ```c
  if (!(g_iqrec.ring = malloc(ring))) return -1;
  memset(g_iqrec.ring, 0, ring);
  ```
- Inspecting the compiled assembly (`gcc -O2 -std=gnu11 -S` on `iqrec_test.c`) shows GCC folds `malloc(ring)` + `memset(g_iqrec.ring, 0, ring)` into a single `call calloc` with **no `memset` emitted** (confirmed at lines 378–388 of the generated assembly). LLVM/Clang's `-O2`/`-O3` optimizer (used by Android NDK in `host/cli/src/build.ts:238`) performs the same `malloc` + zero-`memset` -> `calloc` transformation.
- On Linux/bionic (jemalloc/scudo), `calloc(1, 32 MiB)` obtains fresh zero-filled anonymous `mmap` pages and skips zeroing them in user space, leaving all 8,192 4-KiB pages unmapped until `SCHED_FIFO` `cleaner` faults them in on the first lap of the ring.
- **Fix:** Replace `memset(g_iqrec.ring, 0, ring);` with a `volatile` per-page touch loop that the compiler cannot fold into `calloc` (and that also avoids writing 32 MiB of redundant zeros):
  ```c
  for (uint32_t i = 0; i < ring; i += 4096) ((volatile uint8_t *)g_iqrec.ring)[i] = 0;
  ```
  (Alternatively, `memset(g_iqrec.ring, 1, ring)` cannot be folded to `calloc`, though the stride-4096 `volatile` loop touches the same 8,192 pages with 4096x less memory traffic.)

---

### [MINOR] 2. Moving `rec_begin()`/`rec_asked()` before `radio_start()` introduces startup `LATER_FLIGHT` contention that can drop `"recording: ..."` start/error lines from `radio.log`

- **Where:** `mods/analog/view/view.c:963-969`, calling `view.c:821, 826, 828, 829, 831, 845`
- **Detail:** In round 1, `rec_begin()`/`rec_asked()` ran after `radio_start()` and the 0.08–2.0 s startup drain loop (`view.c:975-976`), giving `later_run` ample time to finish writing the `"picture starts: ..."` and `"antennas: ..."` lines (`view.c:963-966`) to `radio.log`.
- In `af2370e`, lines 968–969 now run immediately (microseconds) after lines 963–966. `LATER_FLIGHT` is a single non-queuing slot (`later.h:80-89`) that silently drops any call while `full == 1`.
- While `later_run` is still appending `"picture starts: ..."` to `/data/.../radio.log`:
  - A bad `record_iq` request (`view.c:845`) calls `flight_log(...)` with no `fprintf(stderr, ...)` fallback, so a rejected request can leave **no log line anywhere** (neither `radio.log` nor `service.log`).
  - `rec_begin()` error lines (`view.c:821, 826, 828, 829`) still reach `stderr`/`service.log`, but may be dropped from `radio.log`.
  - `rec_begin()`'s start line (`view.c:831`, `"recording: %u s into ..."`, also with no `stderr` fallback) can be dropped from `radio.log` — especially while `malloc` + `memset(0)` compiles to `calloc` (~100 us) instead of touching 32 MiB.
- **Impact:** Diagnostic logging only; recording itself still starts and runs normally, and `rec_end()` still logs the finished file's path and summary.
- **Fix:** Since `main` is still `SCHED_OTHER` at lines 963–969 and live video has not started yet, either add `fprintf(stderr, ...)` at `view.c:845` (matching `rec_begin`) and wait briefly for `LATER_FLIGHT` during startup (e.g., `for (int i = 0; g_status && i < 200 && !flight_log(...); i++) usleep(1000);`), or write startup `radio.log` lines before `later_start()`.

---

### [NOTE] 3. Small non-blocking code and test polish items

1. **0-byte `.iqp` file if `radio_start()` fails after `rec_begin()` (`view.c:968-984`):** Because `rec_begin()`/`rec_asked()` now runs before `radio_start()`, if `radio_start()` fails at line 970 or 982 (or `pthread_create(&cl)` fails at line 990), `record_iq` has already been unlinked and `out:` cleans up `g_iqrec` via `rec_end(1)`, leaving a harmless 0-byte `iq-*.iqp` file on disk. Safe (no crash, leak, or hang).
2. **`uint32_t stands` in `iqrec.h:174`:** `const uint32_t stands = (uint32_t)h.n + h.lost;` can theoretically wrap `uint32_t` if a single incoming frame already carried `h.lost > UINT32_MAX - h.n` (> 279.6 s in one gap — impossible in live operation since `radio.c` restarts after a few seconds of silence). Making `stands` `uint64_t` (`(uint64_t)h.n + h.lost`) makes the 64-bit accounting completely airtight.
3. **Minor test details in `mods/analog/test/iqrec_test.c`:**
   - Line 234–237: `char l[100], *d;` leaves `d` uninitialized if `ASK("20\n")` at line 236 were ever to return `-1` (before line 237 prints `d` on failure). Initializing `char *d = l;` (matching `view.c:836`) eliminates any risk of `-Wmaybe-uninitialized` on other compiler versions under `-Werror`.
   - Line 219: Test 6 (`close(g_iqrec.fd)`) forces `EBADF` by closing the writer's fd from `main` while `iqrec_writer` is sleeping (`rd == wr`), after which `iqrec_writer` calls `close(g_iqrec.fd)` a second time at `iqrec.h:127`. Safe in this single-process host test (no other thread opens fds in between, and `!g_iqrec.err` prevents clobbering `err`), though it would trip fdsan if ever run on Android bionic.
   - The `skipped > UINT32_MAX` carry across two recorded frames is verified by inspection but not directly exercised by a unit test.
   - `g_want` (`iqrec_test.c:49, 52`) is never `free()`d before `main()` exits (static global, so LSan considers it reachable; benign).

---

## Check 1: Round 1 Findings Verification (1 to 11)

| # | Round 1 Severity | Summary | Status | Code Verification |
|---|---|---|---|---|
| 1 | BLOCKER | Startup race in `iqrec_start_ring()` (`on = 1` set after `pthread_create`) | **Resolved** | `iqrec.h:149-157`: `__atomic_store_n(&g_iqrec.on, 1, __ATOMIC_RELEASE)` now runs *before* `pthread_create()`. `iqrec_writer()` never reads `g_iqrec.running`. On `pthread_create()` failure, `on` is reset to `0`, `fd` is closed, `path` is unlinked, `ring` is freed, and `errno = rc` is preserved. |
| 2 | MAJOR | `rec_end(1)` before `screen_close()` at `out:` risked 900 ms `SIGKILL` stranding panel timing | **Resolved** | `view.c:1028-1047`: `cl`, `th`, `pa`, `hud_stop()`, `later_stop()`, `screen_close()`, and `radio_close()` all finish *before* `rec_end(1)` runs at line 1045. See detailed check below. |
| 3 | MAJOR | `rec_end(0)` called blocking `fprintf(stderr, ...)` on `main`'s `SCHED_FIFO` loop | **Resolved** | `view.c:875-876`: In service mode (`g_status != NULL`), `rec_end(0)` no longer writes to `stderr`; it only calls `flight_log("%s", t)` (`later_to(LATER_FLIGHT, ...)`), which is lock-free and never touches flash. See detailed check below. |
| 4 | MINOR | Lazy demand-paging of 32 MiB ring in `SCHED_FIFO` `cleaner` | **Partly resolved** | `iqrec.h:142` added `memset(g_iqrec.ring, 0, ring);`, but `-O2` folds `malloc` + zero-`memset` into `calloc` (verified in GCC assembly), defeating page pre-touch on Linux/bionic. See **Finding 1 (MINOR)**. |
| 5 | MINOR | `replay()` allowed `r->u.h.n > OFFSET_BLOCK`, overflowing `block_t.ph` in `clean()` | **Resolved** | `view.c:623`: `r->u.h.n > OFFSET_BLOCK` is now rejected alongside `IQP_MAGIC`, `iqrec_known`, and `body + sizeof r->u.h > sizeof r->u.bytes`. All real `radio.c:510-511` frames have `n <= 8182 <= 8192`. |
| 6 | MINOR | `rec_end(0)` dropped its `radio.log` line on collision with `flight_report()` | **Resolved** | `view.c:578, 748-764, 876`: `flight_log()` now returns `int` from `later_to(LATER_FLIGHT, ...)`; `rec_end(0)` assigns `said = flight_log("%s", t)` and retries on subsequent blocks (~0.53 ms later) until accepted, with `rec_end(1)` as fallback on exit. See detailed check below. |
| 7 | MINOR | Request parsing whitespace/junk, status path without `/`, `-o` truncation, `f_frsize == 0` | **Resolved** | All 4 sub-items fixed: `iqrec_request()` (`iqrec.h:62-73`) handles leading/trailing spaces & tabs and rejects trailing non-digits; `view.c:846-851` handles `n == 0` (`"."`) and `n == 1` (`"/"`); `view.c:821` rejects `strlen(path) >= sizeof dir`; `view.c:827` uses `v.f_frsize ? v.f_frsize : v.f_bsize`. |
| 8 | MINOR | `uint32_t skipped` overflow, trailing skipped samples, limit-vs-ring-full order | **Resolved** | `iqrec.h:93, 177-188, 222, 241`: `skipped` is now `uint64_t` with saturating carry into 32-bit `h.lost`; trailing uncarried samples are exposed as `iqrec_report_t.tail`; `whole && queued + len > limit` is now checked before the ring-full check. |
| 9 | MINOR | `iqrec_test.c` not byte-for-byte, untested wrap/split-header/write-error/args/request | **Resolved** | `iqrec_test.c` now performs exact `memcmp` byte-for-byte checks (`want()`/`same()`), verifies >= 3 split headers and >= 3 split bodies across the ring boundary, stress-tests concurrent full-speed producer/consumer wrap-around (20,000 frames), and tests `write()` failure (`EBADF`), invalid `iqrec_start_ring()` args, and `iqrec_request()`. |
| 10 | NOTE | `/data` 200 MB guard, unmeasured `/data` size, persistent `.iqp` files, SD card status | **Resolved (documented)** | `mods/analog/README.md:275-286` now instructs checking `df /data` first, warns that `.iqp` files are never auto-deleted (`adb pull` then `adb shell rm`), and notes `/mnt/media_rw/sdcard0` writeability is untested on hardware. |
| 11 | NOTE | `pthread_create` cleanup (`unlink`/`errno`), 32 MiB lifetime doc, startup order, priority comment, `tmpDir` | **Resolved** (4/5 fixed; `mkdtempSync` unchanged, benign) | `iqrec.h:152-154` unlinks `path` and sets `errno = rc`; `README.md:279-280` documents ring lifetime; `view.c:968-969` moved before `radio_start()`; `iqrec.h:13` documents priority inheritance; `iqrec.test.ts` still uses `mkdtempSync` with `rmSync` in `after()` (benign). |

### Detailed Verification of Prompt Focus Questions (Check 1)

- **Finding 2 — Is the order at `out:` in `view.c` now right, and is writing `radio.log` directly in `rec_end(1)` (after `later_stop()`) safe?**
  - **Order at `out:` (`view.c:1028-1047`):** Yes, it is right.
    1. `cleaner` (`cl`) is joined first (`1029-1032`), stopping all `iqrec_frame()` calls before `iqrec_stop()` later frees the ring.
    2. `scaler` (`th`), `pacer` (`pa`), `hud_stop()`, and `later_stop()` stop next (`1033-1042`).
    3. `screen_close()` (`1043`) restores panel mode (`mode_set(S.mode)`), releases `VIDEO0`, closes display/dev, and releases the `core.display` lease.
    4. `radio_close()` (`1044`) stops `reader`, restores stock gains, parks the radio, and releases USB.
    5. `rec_end(1)` (`1045`) runs last: if a recording was running, `iqrec_stop(&r)` signals `on = 0`, joins `iqrec_writer`, and frees the 32 MiB ring (while `iqrec_writer` has already been draining concurrently during steps 2–4). If `service.c`'s 900 ms `QUIT_MS` expires and sends `SIGKILL` during `rec_end(1)`, the panel timing and radio are already restored; at worst the `.iqp` file is truncated (now documented in `README.md:283-284`).
    6. If `rec_end(0)` already logged earlier (`said == 1`), `view.c:870-871` still executes `iqrec_stop(&r)` first to join the writer and free the ring, then returns at `if (said) return;` without double-logging. If `rec_begin()`/`rec_asked()` was never reached (early `goto out` before line 968) or failed, `g_iqrec.running == 0`, so `iqrec_stop(&r)` returns `-1` immediately.
  - **Writing `radio.log` directly in `rec_end(1)` (`view.c:878-887`):** Yes, safe.
    - `later_stop()` (`view.c:1042`) has already joined `g_later.th`, and `cl`/`th`/`pa`/`hud`/`reader` are all joined, so no other thread in `analog_view` writes to `radio.log` or `stderr`.
    - `service.c` never writes to `radio.log` and waits in `finish(child)` until this process exits before spawning the next `analog_view`.
    - No real-time picture threads exist anymore, so blocking flash I/O cannot affect video.
    - `fopen(path, "a")` skips `later_write()`'s 2 MiB rotation check (`LATER_APPEND_MAX`), which at most adds one ~120-byte line past 2 MiB on exit before the next `later_write()` rotates it — completely safe.

- **Findings 3 & 6 — Can `rec_end(0)` still write to flash from `main`'s loop, or lose its line for good?**
  - **Flash writes from `main`'s loop:**
    - In **service mode (`g_status != NULL`)**, where `stderr` is `service.log` on `/data`: **No.** `rec_end(0)` hits line 876 (`if (!wait) { said = flight_log("%s", t); return; }`) and returns. `flight_log()` uses only `beside_status`, `time(NULL)` (vDSO), `localtime_r`, `snprintf`/`vsnprintf`, and lock-free `later_to(LATER_FLIGHT, ...)` — zero flash I/O on `main`.
    - In **manual CLI mode (`!g_status`)**: line 875 calls `fprintf(stderr, "%s\n", t)` (just as `report()` at line 1009 prints to `stdout` every 2 s in CLI mode).
  - **Losing its line for good:**
    - **No** (barring an OS/disk failure writing `radio.log` or a `SIGKILL` during an unfinished recording's drain). When `flight_report()` at line 1025 fills `LATER_FLIGHT`, `flight_log()` at line 1026 returns `0`, leaving `said == 0`. `rec_end(0)` retries on every decoded block (~0.53 ms) until `later_run` clears `full = 0` and `flight_log()` returns `1`. If `main`'s loop exits before `LATER_FLIGHT` clears, `said` is still `0`, so `rec_end(1)` at `out:` (after `later_stop()`) writes the summary directly to `radio.log` and `stderr`.
    - Line buffer math check: `t[480]` + 20-byte timestamp + `"\n\0"` fits inside `flight_log()`'s `line[512]` (max `20 + 479 + 2 = 501 <= 512`), and `vsnprintf(line + n, sizeof line - n - 1, ...)` prevents overflow even if `t` were ever longer.

---

## Check 2: Audit of New Changes in `af2370e`

1. **`rec_begin()`/`rec_asked()` before `radio_start()` (`view.c:967-970`):**
   - Everything they use is ready at line 968: `file`, `rec_out`, `secs`, `mhz`, `g_status` (from `getopt`), `later_start()` (line 953), `g_flags` (line 961); `main` is still `SCHED_OTHER` (`first_in_line(5)` is at line 989, so `iqrec_writer` inherits `SCHED_OTHER`), and `cleaner` has not started yet (line 990).
   - Every failure path after line 968 (`radio_start()` fail at line 970, retry `radio_start()` fail at line 982, `pthread_create(&cl)` fail at line 990) jumps to `out:` and cleanly stops/joins `iqrec_writer` and frees the ring in `rec_end(1)` (leaving at most a 0-byte `.iqp` file; **Note 3.1**).
   - **New minor regression:** Startup `LATER_FLIGHT` contention with lines 963–966 (**Finding 2, MINOR**).

2. **`iqrec_request()` (`iqrec.h:62-73`):**
   - Verified across empty input, whitespace-only, leading/trailing spaces and tabs, CRLF/LF, folder names containing spaces, trailing non-digits (`"20x"`), negative numbers, and `strtol` overflow (`LONG_MAX`/`LONG_MIN`, rejected by `view.c:845`'s `secs < 1 || secs > REC_SECS_MAX`).
   - `z > end` prevents out-of-bounds read when `end` is `""`. Max folder length from `line[300]` is 299 bytes; `path[400]` (`view.c:855-856`) holds `299 + 29` = 328 bytes with no truncation. No defects found.

3. **64-bit `skipped` and carry into `lost` (`iqrec.h:93, 174, 182, 186-188, 222, 241`):**
   - `room = UINT32_MAX - (uint64_t)h.lost` cannot underflow; `add = min(skipped, room)` fits in `uint32_t` and `h.lost + (uint32_t)add <= UINT32_MAX` cannot wrap; `skipped - add` cannot underflow and preserves remainder for the next recorded frame or `r.tail`.
   - Atomic updates (`__ATOMIC_RELAXED` store in single producer, `__ATOMIC_RELAXED` load in `iqrec_report()` after acquiring `done == 1`) have no C11 data race even on concurrent `write()` error.
   - Tiny theoretical note: `stands` at line 174 is `uint32_t` (**Note 3.2**). No defects found.

4. **Limit check before ring-full check (`iqrec.h:176-181`):**
   - Checking `if (whole && g_iqrec.queued + len > g_iqrec.limit)` before the ring-full check immediately ends the recording (`on = 0`) once the byte budget is spent, without counting rejected post-budget frames as `left_out`/`skipped`/`taken`, and without stopping early on unknown/truncated frames (`!whole`).
   - Preserves the accounting invariant `taken == sum_in_ring(h.n + h.lost) + skipped` across all branches. No defects found.

5. **`flight_log()` returning `int` (`view.c:578, 748-764`):**
   - Checked every occurrence across `mods/analog/view/*` (18 matches, all in `view.c`). Forward declaration (`view.c:578`) and definition (`view.c:748`) both have `static int flight_log(const char *f, ...)`. `view.c:876` consumes the return value; all other call sites discard it cleanly. No disagreements.

6. **`r->u.h.n > OFFSET_BLOCK` guard in `replay()` (`view.c:623`):**
   - Together with `iqrec_known(&r->u.h)` and `body + sizeof r->u.h > sizeof r->u.bytes`, guarantees `b->n <= OFFSET_BLOCK` (8192) and `body <= sizeof r->u.bytes - 16` across all 5 formats (`PHASE8`, `IQ44`, `PH8X2`, `IQ8X4`, `IQ8_MRC4`) and `n == 0` pause frames, preventing buffer overflow of `block_t.ph[OFFSET_BLOCK]` in `clean()`. No defects found.

---

## Check 3: Test Suite Assessment (`iqrec_test.c` & `iqrec.test.ts`)

1. **Byte-for-byte integrity across the ring's end including split headers:**
   - **Yes, proven.** Test 2 (`iqrec_test.c:117-138`) runs 300 variable-length frames (~2.25 MiB, ~17 laps) through a 128 KiB (`2 * IQREC_FRAME`) ring. On even laps it sizes the approaching frame to end `1..15` bytes before the ring boundary (`to = ring - 1 - (k % 15)`), forcing the next frame's 16-byte header to split across the wrap at varying offsets; on odd laps it wraps frame payloads. It asserts `split_head >= 3 && split_body >= 3`, `r.frames == 300`, `r.left_out == 0`, `r.bytes == g_wantn`, and `same(path)` (`memcmp` of the entire output file against every fed byte, headers + payloads).
   - Test 3 (`iqrec_test.c:140-163`) additionally stress-tests 20,000 frames (~40 MiB, > 300 laps) concurrently at full speed with per-frame verifiable payload patterns and checks `stands + r.tail == fed && r.samples == fed`.

2. **Timing sensitivity on slow/loaded Linux CI and `-Werror`:**
   - **`-Werror`:** Compiles cleanly under GCC 16.2.0 `-O2 -Wall -Wextra -Werror -std=gnu11 -pthread` (zero warnings). Only minor `-Werror` hygiene item is initializing `char *d = l;` at `iqrec_test.c:234` (**Note 3.3**).
   - **Timing sensitivity:**
     - Test 3 has **no timing assumptions** (passes regardless of drop ratio).
     - Test 2 (`iqrec_test.c:133`) waits up to 5 s per frame for `rd == wr` over 300 frames. Because `iqrec_writer` polls every `IQREC_LOOK` (4 ms), Test 2 takes ~1.2 s on Linux (~7.6–8.7 s on Windows due to the 15.6 ms timer tick) — well within `iqrec.test.ts`'s 120 s timeout unless CI `/tmp` averages > 400 ms per <= 15 KiB write.
     - Tests 4, 5, and 6 (`iqrec_test.c:174, 189, 218, 221`) each poll up to 2 s (`2000 * usleep(1000)`) for the writer to flush 8–128 KiB. In Test 4, once line 174 drains the 128 KiB ring, the 4 follow-up frames at line 175 total 64,128 B (< half the ring), so line 175's `usleep(20000)` is not fragile even if the writer is delayed; only a > 2 s single-write stall on `/tmp` at line 174/189/218/221 could trip a timeout.

---

## Check 4: Readiness for RAM Install (`tg dev push`) on Goggles 3

**Nothing remains that blocks trying a short recording on the goggles from a RAM install (`tg dev push`; reboot undoes it) into `/data` after checking `df /data`.**

- All safety-critical issues from Round 1 (startup race, panel timing restoration before `rec_end(1)` against the 900 ms `SIGKILL`, and removing flash writes from `main`'s `SCHED_FIFO` loop in `rec_end(0)`) are fixed and verified in code.
- Operational checklist for the first hardware test:
  1. Check `df -h /data` first (verify free space comfortably exceeds the 200 MB floor before starting).
  2. Start with a short clip (e.g., `echo 5 > /data/tinkerglass/data/analog/record_iq`), watch live picture smoothness (especially during the first 1 s, since Finding 1's `calloc` fold means pages will demand-fault on lap 1), verify `radio.log` shows the completion summary, and test leaving analog mid-recording to confirm panel timing restores cleanly.
  3. `adb pull` and `adb shell rm` the `.iqp` file afterward so `/data` is not left near the 200 MB floor.
- Before finalizing/merging Phase 5, fix **Finding 1** (`volatile` stride-4096 page touch so `-O2` cannot fold it to `calloc`) and **Finding 2** (prevent startup `LATER_FLIGHT` drop of `"recording: ..."` lines in `radio.log`).

---

## Commands Run & Output

All temporary build artifacts and test runs were created under `%TEMP%` (`p5r2_iqrec_test`, `p5r2_asm_check`) and deleted afterward; nothing inside `C:\Users\thani\tzmod-review\p5r2\repo` was created, modified, or deleted.

1. **Git inspection (read-only):**
   - `git rev-parse HEAD` -> `af2370ea6424e44c64455b0d695f98e1cdc2ee07`
   - `git status --porcelain` -> empty (clean before and after review)
   - `git diff --name-only 8f8035b af2370e` -> 5 files (`mods/analog/README.md`, `mods/analog/test/iqrec.test.ts`, `mods/analog/test/iqrec_test.c`, `mods/analog/view/iqrec.h`, `mods/analog/view/view.c`)
   - `git diff --stat d9e19d8 af2370e` -> `4 files changed, 199 insertions(+), 42 deletions(-)`
   - `Select-String` for `flight_log` across `mods/analog/view/*` -> 18 references, all in `view.c`, all consistent with `static int flight_log(const char *f, ...)`.

2. **Compile and run `iqrec_test.c` (10 runs):**
   ```powershell
   C:\Users\thani\tools\w64devkit\bin\gcc.exe -O2 -Wall -Wextra -Werror -std=gnu11 -pthread -o "$tmp\iqrec_test.exe" "C:\Users\thani\tzmod-review\p5r2\repo\mods\analog\test\iqrec_test.c"
   ```
   - Compiler: `gcc.exe (GCC) 16.2.0`
   - Result: `BUILD_EXIT=0` (zero warnings, zero errors)
   - Execution (10 runs in fresh temp subdirs `run_1..run_10`):
     ```
     RUN 1 exit=0 ms=7621 out=ok
     RUN 2 exit=0 ms=8593 out=ok
     RUN 3 exit=0 ms=7750 out=ok
     RUN 4 exit=0 ms=8542 out=ok
     RUN 5 exit=0 ms=7740 out=ok
     RUN 6 exit=0 ms=8584 out=ok
     RUN 7 exit=0 ms=8493 out=ok
     RUN 8 exit=0 ms=8686 out=ok
     RUN 9 exit=0 ms=8745 out=ok
     RUN 10 exit=0 ms=8465 out=ok
     SUMMARY runs=10 fails=0
     ```

3. **Assembly check of `iqrec_start_ring()` (`malloc` + `memset` -> `calloc` folding):**
   ```powershell
   C:\Users\thani\tools\w64devkit\bin\gcc.exe -O2 -std=gnu11 -S -o "$tmp\iqrec_test.s" "C:\Users\thani\tzmod-review\p5r2\repo\mods\analog\test\iqrec_test.c"
   ```
   - Verified `iqrec_start_ring` emits `call calloc` (line 388) and zero calls to `memset`.

## Not Checked

- **Android NDK / `aarch64-linux-android28` Clang compilation of `view.c` (`analog_view`):** Not compiled (inspected statically against `host/cli/src/build.ts` flags `-O2 -g0 -Wall -Wextra -Wno-unused-parameter -std=gnu11 -D_FORTIFY_SOURCE=2`).
- **Linux execution (`iqrec.test.ts` via `linuxC` / `npx tsx --test`):** Not run (Windows host only).
- **Hardware execution on DJI Goggles 3:** Not tested (no device/adb/USB); real `/data` size, storage throughput, SD card permissions/SELinux, and live video impact remain to be measured on hardware.
- **End-to-end `analog_view -r` replay** of a live recorded `.iqp` file.

---

CONDITIONAL PASS
