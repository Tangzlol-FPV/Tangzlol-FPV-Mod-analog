# Antigravity review — Phase 18 round 3 (short): Tangzlol-FPV Mod 0.3.9-b2 (`207280c5`)

Read-only review of `0eeaec2c..207280c5` (`C:\Users\thani\tzmod-review\p18r3-ag\repo`, `changes_0eeaec2c_to_207280c5.diff`). Verified `changes_0eeaec2c_to_207280c5.diff` matches `git diff 0eeaec2c..207280c5 -- ':!docs/tangzlol/evidence/'` verbatim; the other 2 files in `207280c5` are round 2's prompt and report under `docs/tangzlol/evidence/antigravity_phase18/round2/`. Repository working tree is clean (`git status --short` empty). Scratch builds ran outside the repo with `w64devkit` GCC 16.2.0 (`x86_64`).

**Summary:** All three round 2 MINORs and the lone-CR NOTE are correctly fixed with **0 BLOCKER, 0 MAJOR, 0 MINOR**, and no new defects introduced. A **TEST page** (explicitly labeled as not tried on goggles, and noting `hud_test.c` has not yet run on Linux) **may be built from `207280c5`** while the live site stays at `0.3.8`. Because `hud_test.c` (the Linux test for the `poll()` / `MSG_TRUNC` drain loop in `view/hud.c` and the updated `longer[3]` payload) remains **NOT RUN** on Linux, the verdict is `CONDITIONAL PASS`.

---

## Verification of `0eeaec2c..207280c5`

| Round 2 item | File:line | Status | Assessment |
|---|---|---|---|
| MINOR 1: `README.md` omits close-before-1.5 s save | `mods/analog/README.md:462` | **Fixed** | Now reads `written 1.5 s after the last change, and on closing if it is not saved yet`. Matches `adjust.c:83-93` (covers both closing before `SAVE_MS` and retrying after a failed save). |
| MINOR 2: `tell()` skipped on save failure and on closing save | `mods/analog/adjust.c:86-87,93` | **Fixed** | Line 86 calls `note = tell(out, &t);` unconditionally and line 87 restores `note = "Could not be saved";` when `unsaved` is set, so a restarted viewer receives the settings while the save-failure warning still takes priority. Line 93 calls `save(&t); tell(out, &t);` in the right order (`save()` first so a viewer starting after it reads the new file); `dgram_send()` handles `out < 0` safely (`mods/analog/beep.h:72`). Verified in scratch `adjust_r3_sim.c`. |
| MINOR 3: oversized datagram payload did not test `MSG_TRUNC` | `mods/analog/test/hud_test.c:312-314` | **Fixed (payload; NOT RUN on Linux)** | `const uint32_t longer[3] = { tone_pack((tone_set_t){ 9, 9, 9 }), 0, 0 };` is 12 bytes whose first 4 bytes are a valid `TONE_MAGIC` word regardless of endianness. Without `MSG_TRUNC` returning the true length (`12`), `recv()` would return `4`, pass `w >> 24 == TONE_MAGIC`, and overwrite `w2`. Test-only change; no runtime code changed in `view/hud.c`. |
| NOTE: bare `\r` followed by junk accepted | `mods/analog/tone.h:35-36` | **Fixed** | `if (*p == '\r') p++; return !*p || *p == '\n';` is bounds-safe (advances only past non-NUL `'\r'`), accepts `\0`, `\n`, `\r\0`, and `\r\n`, and rejects `\rx`, `\r\r\n`, `\r `, `\r1`, etc. Verified in scratch `tone_edge_test.c`. |
| NOTE: `camera=` rejection coverage | `mods/analog/test/tone_test.c:31-34` | **Fixed** | Added `camera=3\n` ahead of `camera=4294967297\n` and `camera=2 1\n`, proving rejected `camera=` lines do not overwrite a prior valid camera index. Line 34 also tests `1=4 5 6\rx\n2=1 2 3\r`. |

### Does anything new go wrong?
- **No.** Every modified line is minimal and sound:
  - `adjust.c:86-87`: `save()` logs `strerror(errno)` internally before returning `-1`; nothing inspects `errno` afterward. Both warning strings remain in `device/lib/ui/lang/th.txt:687,690`.
  - `adjust.c:93`: `tell()` return value is safely ignored; no crash or UB if `out < 0` or no viewer is listening.
  - `tone.h:35-36`: zero warnings under `-O2 -Wall -Wextra -Werror -Wpedantic -Wconversion -Wsign-conversion -std=c11`; no out-of-bounds read.
  - `hud_test.c:312-314`: valid C11, all elements initialized (`longer[3]`), matching `dgram_send()` signature.
  - `mods/analog/mod.json:6` and `device/lib/ui/draw.c:700` were untouched and both remain `0.3.9-b2`.

---

## Findings

No BLOCKER, MAJOR, or MINOR findings.

### NOTE

- **`mods/analog/adjust.c:6-7` — header comment slightly narrows close-time save.** Says `"a moment after the last one or when the bar closes before that"`. Line 93 also retries on close when the 1.5 s save failed (`unsaved == 1, tried == 1`); `"or on closing if not saved yet"` would match `README.md:462` and `adjust.c:59`.
- **`mods/analog/test/hud_test.c:312-315` — back-to-back sends do not guarantee one `wait_quit()` drain pass.** Payload now properly exercises `MSG_TRUNC`, and `longer` arriving after `w2` will fail the check if `MSG_TRUNC` is broken even in a separate `poll()` wakeup, but without pausing the HUD thread the test does not deterministically force `w2`, `other`, `"x"`, and `longer` into the same `for` loop iteration (carried over from round 2).
- **`mods/analog/test/tone_test.c` — no `.test.ts` wrapper.** Pre-existing: `mods/analog/test/` has `hud.test.ts` and `picture.test.ts` (run by `./tg dev test --native` in `.github/workflows/ci.yml:59`), but no `tone.test.ts`, so CI does not automatically run `tone_test.c`.
- **Carried-over round 2 NOTEs (unchanged, non-blocking):** `adjust.c:77-81` (stepping after a failed save briefly clears `"Could not be saved"` until the next 1.5 s retry), `adjust.c:83-89` (narrow viewer-start race between `tone_read()` and `dgram_listen()`), `view/hud.c:211` (persistent `poll()` error would hold `hud_stop()`'s `pthread_join()`), `view/hud.c:216` (flood cap `i < 64`, `EINTR` breaks inner loop, intermediate word exposure, Linux-only `MSG_TRUNC` semantics), and `view/hud.c:218,267` (early close skips `dgram_unlink()`).

---

## May a TEST page be built from `207280c5` with `hud_test.c` NOT RUN on Linux?

**Yes.** The only Linux-specific runtime code (`view/hud.c`) is unchanged since `0eeaec2c`, the `hud_test.c` edit is test-only, and all code changes in `0eeaec2c..207280c5` are clean and verified to the extent possible on Windows. Building a **TEST page** is acceptable as long as:
1. Its notes explicitly state both that it **has not been tried on goggles** and that **`hud_test.c` has not yet run on Linux**.
2. The live site stays at **`0.3.8`**.

## Required before anything beyond a test page

1. **Run `mods/analog/test/hud_test.c` on Linux** (via `mods/analog/test/hud.test.ts` / `./tg dev test --native` or CI) on `207280c5` (or its exact successor) and confirm `hud: ok`, exercising the new `longer[3]` `MSG_TRUNC` case.
2. **Run full CI / build checks** for the candidate commit: Android NDK / `aarch64` build (developer-reported ok, NOT RUN here), `picture_test.c` with NEON (`aarch64-linux-gnu-gcc` + `qemu-aarch64` or device), `tone_test.c` (optionally add a `tone.test.ts` wrapper so CI runs it), `pnpm typecheck`, `pnpm test`, and web/offline-site checks (`svelte-check`, `tsc`, `site.test.ts`).
3. **Bench-test on DJI Goggles 3** (firmware `01.00.1600`, kernel `5.4.123`): verify `field_tone` timing/CPU headroom, live adjustments over `picture.sock` (including viewer restart during the 1.5 s window, save failure path, and close before 1.5 s), `picture.conf` persistence across restarts, OSD stability at extreme values (`-10`/`+10`), and recording output. Update `mods/analog/README.md:449` once verified on hardware.
4. *(Recommended)* Run UBSan/ASan on Linux for `tone_test.c` and `hud_test.c` (`w64devkit` lacks `libubsan`).

---

## Executed vs NOT RUN

**Executed (scratch folder outside repo, `w64devkit` GCC 16.2.0 `x86_64`):**
- `mods/analog/test/tone_test.c` (`-O2 -Wall -Wextra -Werror -Wno-unused-function -std=gnu11 -I device/lib/ui -I device/sdk`): **PASS** (`tone: ok`).
- `mods/analog/test/tone_test.c` (`-O3 -Wall -Wextra -Wno-unused-function -std=gnu11 -I device/lib/ui -I device/sdk`): **PASS** (`tone: ok`).
- Scratch `tone_edge_test.c` (`-O2 -Wall -Wextra -Werror -Wpedantic -Wconversion -Wsign-conversion -std=c11 -I mods/analog`): **PASS** (`tone_edge: ok`; tests `\r`, `\r\n`, `\rx`, `\r\r\n`, `\r `, `\r1` on both `camera=` and channel lines, and `1=4 5 6\r2=1 2 3\n`).
- Scratch `adjust_r3_sim.c` (`-O2 -Wall -Wextra -Werror -Wpedantic -Wconversion -Wsign-conversion -std=c11 -I mods/analog`): **PASS** (`adjust_r3_sim: ok`; verifies save failure with viewer up/down, close after failed save, save success with viewer down + no duplicate close save/tell, and close before `SAVE_MS`).
- Git checks: `changes_0eeaec2c_to_207280c5.diff` matches `git diff 0eeaec2c..207280c5 -- ':!docs/tangzlol/evidence/'` (`diff_match=True`); `git status --short` clean; `mod.json:6` and `draw.c:700` both `0.3.9-b2`; `th.txt:687,690` present.

**NOT RUN:**
- `mods/analog/test/hud_test.c` (Linux-only `AF_UNIX` `SOCK_DGRAM` / `eventfd` / `MSG_TRUNC`; developer also reported NOT RUN — type-checked only).
- Android NDK / `aarch64` build and NEON `picture_test.c` (developer reported NDK build ok).
- `picture_test.c` on Windows (unchanged since round 2).
- `pnpm typecheck`, `pnpm test`, web / test-page build, and `site.test.ts`.
- UBSan / ASan (`w64devkit` lacks `libubsan`).
- Hardware testing on DJI Goggles 3.

---

CONDITIONAL PASS
