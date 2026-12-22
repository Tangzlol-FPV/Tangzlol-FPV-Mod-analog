# Antigravity review — Phase 18 round 2: Tangzlol-FPV Mod 0.3.9-b2 (`0eeaec2c`)

Independent read-only review of `a6592703..0eeaec2c` (`C:\Users\thani\tzmod-review\p18r2-ag\repo`, `changes_a6592703_to_0eeaec2c.diff`, checked against `git diff a6592703..0eeaec2c` — exact match for all 8 non-evidence files; the other 2 files in `0eeaec2c` are the round 1 prompt and report under `docs/tangzlol/evidence/antigravity_phase18/round1/`). No repository files were modified (`git status --short` clean). Scratch builds ran outside the repo with `w64devkit` GCC 16.2.0 (`x86_64`).

**Summary:** Every round 1 finding (#1–#9 and the `_Static_assert` note) is addressed with no BLOCKER or MAJOR defects and no regressions that would block a test-page build. There are 3 MINOR items (`README.md:462` wording, two narrow viewer-restart windows left in `adjust.c:86,92`, and `hud_test.c:313` not actually exercising `MSG_TRUNC`) plus several small NOTEs. Because `hud_test.c` (the Linux test for the rewritten `wait_quit()` `poll()`/`MSG_TRUNC` drain loop) has not been run by either side, the verdict is `CONDITIONAL PASS` — nothing speaks against building a TEST page from `0eeaec2c`, pending `hud_test.c` passing on Linux CI (and bench hardware validation before flying or promoting beyond TEST status).

---

## Round 1 item verification (`a6592703..0eeaec2c`)

| R1 item | File:line | Status | Assessment |
|---|---|---|---|
| #1 `poll()` error busy-spin | `mods/analog/view/hud.c:210-211` | **Fixed** | `if (r < 0 && errno != EINTR) { usleep((useconds_t)left * 1000); return 0; }` stops spinning; `left` is `1..200` ms (`<= 200000` us). See NOTE on persistent failure vs `R.quit`. |
| #2 `POLLIN` masks errors; flood | `mods/analog/view/hud.c:216-218` | **Fixed (error mask)** | `if (p[1].revents & (POLLERR \| POLLHUP \| POLLNVAL)) { close(*tone); *tone = -1; }` now runs even when `POLLIN` is also set (after draining up to 64 messages). Datagram-flood cap (`i < 64`) is unchanged by design (one `SCHED_OTHER` nice-10 thread, keeps `R.quit` responsive). |
| #3 Bad-magic word drops valid one | `mods/analog/view/hud.c:216-217` | **Fixed (unrun on Linux)** | `n == sizeof w && w >> 24 == TONE_MAGIC` is now checked inside the drain loop; short, empty, oversized (with `MSG_TRUNC`), and wrong-magic datagrams cannot overwrite an earlier valid word. `hud_test.c` NOT RUN here; see MINOR 3 on test payload. |
| #4 `unsaved` cleared before `save()` succeeds | `mods/analog/adjust.c:59,79,84,92` | **Fixed** | Separate `tried` flag keeps `unsaved = 1` on failure without retrying every 250 ms; resets `tried = 0` on the next `changed`; retries once on close (`line 92`). Verified in scratch state-machine simulation (`adjust_sim.c`). |
| #5 Navigation resets 1.5 s save debounce | `mods/analog/adjust.c:61,76,80,83` | **Fixed** | `changed_at` updates only inside `if (changed)`; `last` updates on any key for `IDLE_MS`. `LEFT`/`RIGHT` and clamped `UP`/`DOWN` no longer delay `SAVE_MS`. Verified in `adjust_sim.c`. |
| #6 Viewer restart leaves picture out of sync | `mods/analog/adjust.c:83-88,92` | **Mostly fixed** | Re-sends `tell(out, &t)` after a successful 1.5 s save. See MINOR 2 for save-failure and close-before-1.5 s gaps. |
| #7 `sscanf("%d")` overflow UB / trailing junk | `mods/analog/tone.h:25-50` | **Fixed** | Replaced with `tone_numbers()` using `strtol(..., 10)` with strict single-space separation, leading-char guard, and end-of-line check. No UB on 32-bit or 64-bit `long`; no out-of-bounds reads; verified with 30+ cases in `extra_r2_test.c`. See NOTE on bare `\r`. |
| #8 `docs/safety.md` overstates `tone_test.c` | `docs/safety.md:201`, `mods/analog/test/tone_test.c:47` | **Fixed** | `tone_test.c:47` now loops all `21^3 = 9,261` `(bright, contrast, colour)` settings across all 256 byte values (`tone: ok` at `-O2` and `-O3`). `filters()` still tests one triple (`{ 3, -4, 7 }`), matching the updated `safety.md` wording. |
| #9 Colour comment `"twice as much"` | `mods/analog/tone.h:75` | **Fixed** | Updated to `1.94 times (+10)`. `tone_make()` gives `t.s = 64 + 10 * 6 = 124`, `124 / 64 = 1.9375` (~`1.94`). Matches `mods/analog/README.md:455` (`about 1.9 times at +10`). |
| NOTE `_Static_assert` for `tone_line`/`tone_colour` | `mods/analog/view/picture.c:712` | **Fixed** | `_Static_assert(FIELD_W / 2 % 8 == 0, "tone");` added (`320 % 8 == 0`, implies `FIELD_W % 8 == 0`). Zero warnings under `-Wpedantic -Wconversion -Wsign-conversion -Wshift-count-overflow`. |

---

## Targeted checks requested

### 1. Save / tell order and notes (`mods/analog/adjust.c:36-42,76-92`)
- **Order (`save()` then `tell()`):** Correct. If `tell()` ran first, a viewer starting between `tell()` and `save()` could miss the datagram and read the old file. Saving first ensures any viewer starting after `save()` reads the new file, and any viewer already listening when `save()` finishes receives `tell()`.
- **Notes and redraws:**
  - `changed` sets `unsaved = 1`, `tried = 0`, `changed_at = now`, `note = tell(out, &t)` (`"No analog picture to show it on"` if no listener, else `NULL`).
  - At `SAVE_MS`, `save()` runs once: on failure, `unsaved = tried = 1`, `note = "Could not be saved"`, `changed = 1` (forces redraw even with `k == TG_UI_NONE`). On success, `unsaved = tried = 0`, `note = tell(out, &t)`, `changed = 1` (redraws, clearing a stale `"No analog picture to show it on"` if the viewer started in the meantime, or keeping it if still absent — one extra harmless redraw when `note` was already `NULL`).
  - Both warning strings match `device/lib/ui/lang/th.txt:687,690`.
  - No crash or stuck state when `save()` and `IDLE_MS` occur on the same iteration: `save()` runs first (`line 84`), then `break` (`line 89`), and `line 92` retries only if `unsaved` is still `1`.
  - Note: a narrow race remains if `analog_view` calls `tone_read()` (`view.c:1241`) before `save()` finishes and has not yet called `hud_start()`/`dgram_listen()` (`view.c:1267`, `hud.c:250`) when `tell()` runs; `tell()` then reports `"No analog picture to show it on"` and the new viewer shows the old values. Acceptable without a persistent handshake.

### 2. Drain loop with `MSG_TRUNC` on Unix datagram socket (`mods/analog/view/hud.c:216-218`)
- On **Linux 3.4+**, `recv(fd, buf, len, MSG_DONTWAIT | MSG_TRUNC)` on an `AF_UNIX` `SOCK_DGRAM` socket discards the excess bytes and returns the **real (untruncated) datagram length**. Goggles 3 runs kernel `5.4.123` (`docs/safety.md:251`), so oversized datagrams return `n > sizeof w` and are rejected cleanly even when their first 4 bytes hold `TONE_MAGIC` in byte 3.
- `n == 0` (empty datagram) continues the loop and is ignored (`n == sizeof w` is false).
- `w` is only read when `n == sizeof w` (4 bytes), so there is no uninitialized read.
- If `*tone < 0`, `poll()` sets `p[1].revents = 0`, so neither `recv()` nor `close()` runs on `-1`.
- If `p[0].revents` (`R.quit`) and `p[1].revents` are both set, `line 213` returns `1` immediately so stop latency stays low.
- `hud_test.c` was **NOT RUN** here (Linux-only).

### 3. `tone_numbers()` and `tone_parse()` (`mods/analog/tone.h:25-50`)
- Memory-safe on all tested and edge inputs (`NULL`, `""`, `"c"`, `"1"`, `"1="`, `"camera="`, `"camera=-"`, `"1=1 "`, `"1=1 2 "`, `"1=1\n2 3"`).
- Rejects leading whitespace, tabs, double spaces, trailing spaces, trailing junk (`"2=2 3 4x"`, `"camera=2 1"`), leading `+`, standalone `-`, and extra numbers (`"1=4 5 6 7"`).
- Uses base `10` (`"01 08 -09"` parses as decimal `1, 8, -9`, not octal); `"-0"` parses as `0`.
- `strtol()` saturates on overflow (`LONG_MAX`/`LONG_MIN`) instead of signed-`int` UB; `tone_step()` clamps to `[-10, 10]` and `camera=` rejects values outside `1..4`. No caller inspects `errno` after `tone_parse()`.
- Compiles cleanly with `gcc -O2 -Wall -Wextra -Werror -Wpedantic -Wconversion -Wsign-conversion -std=c11`.

### 4. Does anything speak against a test page built from this commit?
- **No.** `mods/analog/mod.json:6` (`"0.3.9-b2"`) matches `device/lib/ui/draw.c:700` (`TZ_FORK_VERSION "0.3.9-b2"`). No BLOCKER or MAJOR issues exist, all non-Linux tests passed in scratch, and the repository is clean. Build a TEST page once `hud_test.c` runs green on Linux CI; keep hardware bench validation as the gate before flying or promoting past TEST status.

---

## Findings

### MINOR

1. **`mods/analog/README.md:462` — wording omits close-before-1.5 s save.**
   Says `written 1.5 s after the last change (once more on closing if that failed)`. When the bar closes before 1.5 s have passed, `unsaved` is still `1` and `adjust.c:92` writes `picture.conf` even though no save failed.
   - *Fix:* Change to `written 1.5 s after the last change, and on closing if not yet saved`.

2. **`mods/analog/adjust.c:86,92` — `tell()` is skipped on save failure and on closing save.**
   Completes round 1 #6 only on the successful 1.5 s save path:
   - Line 86: `note = unsaved ? "Could not be saved" : tell(out, &t);` skips `tell()` when `save()` fails, so a viewer that restarted during those 1.5 s keeps the old values even if it is listening.
   - Line 92: `if (unsaved) save(&t);` does not re-send `tell()`, so closing before 1.5 s after a viewer restart saves the file without updating the running viewer.
   - *Fix:* Optionally call `(void)tell(out, &t);` before/when `unsaved` is set at line 86 (keeping `"Could not be saved"` as `note`) and call `(void)tell(out, &t);` after `save(&t)` at line 92 (or unconditionally if `changed` occurred while open).

3. **`mods/analog/test/hud_test.c:313` — oversized datagram does not actually test `MSG_TRUNC`.**
   `"123456789"` has `'4'` (`0x34`) in byte 3, not `TONE_MAGIC` (`0x54`). Even if `MSG_TRUNC` did not return the real length (returning `4` instead of `9`), `w >> 24 == TONE_MAGIC` would still reject it. Also, sending `w2` and the junk datagrams back-to-back without stalling the HUD thread does not strictly guarantee they are drained in the same `wait_quit()` call.
   - *Fix:* Replace `"123456789"` with a 9-byte packet whose first 4 bytes pass `w >> 24 == TONE_MAGIC` (e.g. `"123\x54" "56789"` on little-endian, or copy `tone_pack((tone_set_t){ 9, 9, 9 })` into the first 4 bytes of a 9-byte buffer).

### NOTE

- **`mods/analog/tone.h:35` — bare `\r` followed by trailing junk is accepted.** `return !*p || *p == '\n' || *p == '\r';` accepts `"camera=2\rjunk\n"` and `"1=4 5 6\rjunk\n"` without requiring `p[1] == '\n' || !p[1]` (confirmed in `extra_r2_test.c`: `camera=1 set[0]=(4,5,6)`). Hand-corrupted input only. *Fix (optional):* `*p == '\r' && (!p[1] || p[1] == '\n')`.
- **`mods/analog/adjust.c:77-81` — stepping after a failed save briefly clears `"Could not be saved"`.** When `save()` fails (`unsaved = 1, tried = 1`) and the user steps a value with a live viewer, `note = tell(out, &t)` sets `note = NULL` even though the file is still unsaved; the warning reappears 1.5 s later if the retry fails again. *Fix (optional):* keep `"Could not be saved"` until `save()` succeeds.
- **`mods/analog/adjust.c:6` — file header comment says `"and when the bar closes"`.** Strictly it saves on close only if still `unsaved` (closed before 1.5 s or after a failed save). *Fix (optional):* add `"if still unsaved"`.
- **`mods/analog/view/hud.c:211` — persistent `poll()` error prevents `wait_quit()` from seeing `R.quit`.** On `r < 0 && errno != EINTR`, sleeping `left` ms and returning `0` eliminates the busy spin and recovers from transient failures (`ENOMEM`), but if `poll()` failed permanently, `hud_stop()`'s `pthread_join()` would wait indefinitely.
- **`mods/analog/view/hud.c:216` — minor drain-loop details.** (a) Flood cap `i < 64` keeps `R.quit` responsive while bounding load to one `SCHED_OTHER` nice-10 thread (unchanged from round 1). (b) `EINTR` from `recv()` breaks the inner `for` loop instead of `continue` (`beep.h:111`); harmless because the outer loop retries `poll()` (unless `p[1].revents` also has an error flag, in which case `*tone` is being closed). (c) Calling `hud_tone_set(w)` inside the loop can briefly expose an intermediate valid word for one field (benign). (d) `MSG_TRUNC` returning real length on `AF_UNIX` `SOCK_DGRAM` is a Linux extension (3.4+, supported on Goggles 3 kernel `5.4.123`; non-Linux hosts differ).
- **`mods/analog/view/hud.c:218,267` — early close skips `dgram_unlink()`.** If `POLLERR | POLLHUP | POLLNVAL` closes `*tone` and sets it to `-1`, shutdown (`line 267`) skips `dgram_unlink(TONE_SOCKET)`, leaving a stale socket file until the next viewer replaces it in `dgram_listen()`. (Same as round 1.)
- **`mods/analog/test/tone_test.c:31-33` — `camera=` rejection coverage.** `t.camera` starts at `0`, so putting `camera=3\n` before `camera=4294967297\n` and `camera=2 1\n` would also verify they do not overwrite a valid value. (Verified in `extra_r2_test.c` along with tabs, double spaces, trailing spaces, `+`, standalone `-`, extra fields, and `1=1\n2=2 3 4`.)
- **`mods/analog/view/hud.c:199-203` — `mono_ms()` uses `long`.** Unchanged from round 1; 64-bit on aarch64 Goggles 3.

---

## Executed vs NOT RUN

**Executed (scratch folder outside repo, `w64devkit` GCC 16.2.0 `x86_64`):**
- `mods/analog/test/tone_test.c` (`-O2 -Wall -Wextra -Werror -Wno-unused-function -std=gnu11`): **PASS** (`tone: ok`, all 9,261 triples × 256 levels).
- `mods/analog/test/tone_test.c` (`-O3 -Wall -Wextra -Wno-unused-function -std=gnu11`): **PASS** (`tone: ok`).
- `mods/analog/test/picture_test.c` (`-O2 -Wall -Wextra -Werror -Wno-unused-function -std=gnu11`): **PASS** (`1440x1080: 13.64 ms`, `1920x1080: 13.32 ms`, `1280x960: 3.68 ms`, `ok`).
- Scratch `extra_r2_test.c` (`-O2 -Wall -Wextra -Werror -Wpedantic -Wconversion -Wsign-conversion -std=c11`): **PASS** (`extra_r2: ok`; 30+ `tone_parse`/`tone_numbers` edge cases including `NULL`, short lines, overwrite protection, overflow clamping, leading zeros, `-0`, `errno = ERANGE`, bare `\r`, `tone_make` colour factor `124/64 = 1.9375`, `tone_print` worst-case length `65` and boundary checks).
- Scratch `adjust_sim.c` (`-O2 -Wall -Wextra -Werror -std=c11`): **PASS** (`adjust_sim: ok`; verifies #4 retry behavior, #5 navigation debounce, viewer-start warning clear, close-before-1.5 s no re-tell, save-fail skip-tell, and post-fail step clearing `note`).
- `gcc -fsyntax-only` on `mods/analog/view/picture.c` (`-O2 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshift-count-overflow -std=gnu11`): **PASS** (exit 0, zero warnings in lines 700–750; `-Wshift-sign-overflow` is unsupported on GCC 16.2.0).
- Git/diff/version/translation checks: `changes_a6592703_to_0eeaec2c.diff` matches `git diff a6592703..0eeaec2c -- ':!docs/tangzlol/evidence/'` exactly; `mod.json` version equals `TZ_FORK_VERSION` (`0.3.9-b2`); both warning notes exist in `device/lib/ui/lang/th.txt`; `git status --short` clean.

**NOT RUN:**
- `mods/analog/test/hud_test.c` (requires Linux `AF_UNIX` `SOCK_DGRAM` / `eventfd` / `MSG_TRUNC`; no Linux environment here — developer also reported NOT RUN, type-checked only).
- Android NDK / aarch64 clang build and NEON codegen check.
- `tsc`, `pnpm test`, and web test-page build.
- UBSan (`w64devkit` lacks `libubsan`, as noted in round 1).
- Hardware testing on DJI Goggles 3.

---

CONDITIONAL PASS
