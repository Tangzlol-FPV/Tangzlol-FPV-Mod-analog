# Independent Code Review — Phase 5 Round 7 (`191dd24..bc3c039`)

- **Reviewer:** Antigravity (Gemini 4 Neon, High)
- **Reviewed commit:** `bc3c039` (`191dd24..bc3c039`) in `C:\Users\thani\tzmod-review\p5r7\repo` (read-only, untouched)
- **Changed files:**
  - `mods/analog/view/view.c` (+21 / -2)
  - `mods/analog/README.md` (+6)
  - `docs/tangzlol/evidence/phase5/LATENCY.md` (+51, new)

---

## Summary of Findings

- **BLOCKER:** 0
- **MAJOR:** 0
- **MINOR:** 4
- **NOTE:** 2

Nothing in this diff blocks putting the build on the goggles via RAM install (`./tg dev push --mods=analog`) to read the `radio.log` latency figures. However, there is a buffer-size mismatch with `later.h`, a state-reporting gap after `G.p.off` gives up, and two methodological omissions in `LATENCY.md` (phone rolling shutter and waiting for beam-chasing lock) that should be fixed before the Owner shoots the 240 fps baseline video.

---

## Detailed Findings

### 1. [MINOR] `flight_log()` grew `line` to 768 bytes, but `later.h` still truncates at 512 bytes (and strips `\n` if exceeded)
- **Location:** `mods/analog/view/view.c:751` (`char line[768];`) and `mods/analog/view/later.h:24` (`char text[512];`), `mods/analog/view/later.h:85`
- **What is wrong:** `flight_log()` increased its local buffer from `512` to `768` bytes and hands `line` to `later_to(LATER_FLIGHT, path, line, 1)`. Inside `later_to()`, `g_later.f[i].text` is still `char text[512]`, copied with `snprintf(g_later.f[i].text, sizeof g_later.f[i].text, "%s", text)`.
  1. Any bytes past 511 in `flight_log()` are silently discarded by `later.h`.
  2. Previously, `flight_log()` capped `vsnprintf` at `512 - n - 1` so the trailing `\n` appended at `line[n]` was guaranteed to fit inside `later.h`'s 512-byte slot. Now, if a line ever reached 512–767 bytes, `later_to()` would truncate away the trailing `\n`, gluing the next `radio.log` entry onto the same line.
  3. In practice today, `flight_report()` lines measure ~305 bytes typical and ~352 bytes worst-realistic (checked via standalone `gcc` harness), and `rec_say`/`rec_end` cap `t` at 480 bytes (max 511 bytes with timestamp + `"recording: "` + `\n`), so current callers stay within 511 bytes on the goggles.
- **Suggested fix:** Define `#define LATER_TEXT_MAX 768` in `mods/analog/view/later.h` (costs `5 × 256 = 1280` bytes of static BSS), size `g_later.f[i].text[LATER_TEXT_MAX]` with it, and size `flight_log()`'s `char line[LATER_TEXT_MAX]` from the same macro so `flight_log()` and `later_to()` cannot drift out of sync.

### 2. [MINOR] `, whole fields` appears only on the single transition line when `G.p.off` flips, then disappears on all subsequent lines
- **Location:** `mods/analog/view/view.c:806-816` (and `mods/analog/README.md:79-81`, `docs/tangzlol/evidence/phase5/LATENCY.md:23-24`)
- **What is wrong:** When `pace_end()` gives up and sets `G.p.off = 1` (`pace.h:147`), `scaler()` stops entering `if (follow)` (`view.c:215`: `G.on && !G.p.off && ...`), so `G.n` stops incrementing.
  - In the single 10 s window containing the transition, `G.n > 0` (from the rows *before* giving up), so `view.c:807-808` emits `| panel ..., whole fields`.
  - In every subsequent 10 s window while `G.p.off == 1`, `G.n == 0`, so `if (G.n)` is false and `view.c:814-815` emits only `| field X ms` **without** `, whole fields`. Reading a later `radio.log` line cannot distinguish "panel gave up (`G.p.off`)" from "not yet locked / weak signal / `-w`".
  - Additionally, `field X ms` (`view.c:270-272`) measures only from field-end USB arrival (`f->t_us`) to `screen_push(b)` finishing (~1–2 ms) — omitting both the ~16.7/20 ms field accumulation and the wait for the next vsync + scanout. Thus a smaller `field` number actually means ~10–20+ ms *higher* camera-to-eye latency than `panel`.
- **Suggested fix:** Capture `const int off = G.p.off;` under `G.mu`, and emit `off ? ", whole fields" : ""` on the `field` line too:
  ```c
  if (!lat[0] && shown != shown0 && lat_sum != lat0)
      snprintf(lat, sizeof lat, " | field %.1f ms%s", (double)(lat_sum - lat0) / 1e3 / (shown - shown0),
               off ? ", whole fields" : "");
  ```
  Also add one sentence in `LATENCY.md` (and optionally `README.md`) warning not to compare `field` numerically against `panel` because `field` excludes field accumulation and vsync/scanout wait.

### 3. [MINOR] `LATENCY.md` 240 fps procedure has a formula parentheses typo and omits phone rolling-shutter alignment and waiting for beam-chasing lock
- **Location:** `docs/tangzlol/evidence/phase5/LATENCY.md:28-40`
- **What is wrong:**
  1. **Formula parentheses (`LATENCY.md:39`):** `(เฟรมที่ไฟในแว่นติด) − (เฟรมที่ไฟจริงติด) × 4.17 ms` is missing outer parentheses; written literally, only the second term is multiplied by `4.17 ms`.
  2. **Phone rolling shutter (`LATENCY.md:35`):** Smartphone CMOS sensors use rolling shutters with ~3–4 ms top-to-bottom readout at 240 fps. If the real LED and the goggle lens sit at different vertical/scanline rows in the phone frame, this introduces a **systematic ±3–4 ms bias** that does *not* average out across 20 flashes.
  3. **Waiting for beam-chasing lock (`LATENCY.md:32-36`):** After a picture starts, `pace.h` runs in whole-fields mode for ~3–5 s until the camera rate is measured and the panel blinks to lock (`mods/analog/README.md:124`). Starting the 20 flashes before the blink completes — or failing to verify in `radio.log` that the window stayed in `panel` mode (not `field` / `whole fields`) with low `missed %` — would contaminate the baseline by ~10–20 ms.
  4. **Light source, VFR, and statistics details (`LATENCY.md:29-32, 39-40`):**
     - Many LED flashlights use PWM dimming on non-max modes or soft ramp-up drivers, which smear or flicker at 240 fps; also a bright LED aimed straight into an FPV camera can bloom/trigger auto-exposure swings.
     - Checking container metadata for `240 fps` does not guarantee constant frame rate (phones sometimes record VFR or duplicate frames in low light); verify frame timestamps / unique frames and use adequate lighting/fast shutter.
     - Because hand-triggered flashes arrive at uniform random phase across one camera field period (`16.67 ms` NTSC, SD ≈ `4.8 ms`), 20 events yield ~`1.1 ms` standard error on the mean (~`1.4 ms` on the median, ~±2–3 ms 95% CI): sound for a baseline and ≥4–5 ms changes, but not for resolving 1–2 ms shifts alone. Reporting **mean ± SD** alongside median and min–max is helpful (for a uniform field-phase distribution, the mean has lower variance than the median and min reflects best-case phase).
     - Step 1 should also note recording `picture_shape` (4:3 / 16:9 / Native 2x), active filters (`temporal_filter`, etc.), and keeping onboard DVR **off** (or consistent), plus noting that `radio.log` uses goggles wall-clock time (so match by `t=...` or start a fresh picture right before filming).
- **Suggested fix:**
  - Fix line 39 to `((เฟรมที่ไฟในแว่นติด) − (เฟรมที่ไฟจริงติด)) × 4.17 ms`.
  - In step 4, specify placing the real LED and goggle eyepiece **side-by-side on the same horizontal row (same scanline) and close together** in the phone frame to keep rolling-shutter skew < 0.5 ms.
  - Add a step between 3 and 5: wait ~10 s after the picture appears (past the panel's startup blink) before flashing, and check in `radio.log` afterwards that the test window ran in `panel` mode (not `field` / `whole fields`) with low `missed %`.
  - In equipment/step 1, specify a non-PWM, non-ramping LED (full brightness or direct DC LED + switch, diffused/modest brightness so it stays a tight spot at center), DVR off, record `picture_shape` and filter settings, verify non-duplicated 240 fps frames, and report mean ± SD alongside median and min–max.

### 4. [MINOR] `snprintf` executes while holding `G.mu` in `flight_report()`
- **Location:** `mods/analog/view/view.c:806-810`
- **What is wrong:** `main` (`SCHED_FIFO` prio 5) runs floating-point `snprintf` inside `pthread_mutex_lock(&G.mu)` ... `pthread_mutex_unlock(&G.mu)`. `G.mu` is shared with higher-priority `pacer` (`SCHED_FIFO` prio 7, on every vsync) and `cleaner` (`SCHED_FIFO` prio 6, every 1 s), plus `scaler` (prio 4). Although ~2–10 µs once every 10 s is tiny (and `report()` already ran `printf` under `G.mu`), `clock_keep()` (`view.c:164-168`) already follows the cleaner pattern of copying under `G.mu` and formatting outside.
- **Suggested fix:** Copy `G.n`, `G.sum`, `G.max`, `G.tears`, `G.p.ahead`, `G.p.off` to locals and zero `G.n/G.tears/G.sum/G.max` under `G.mu`, unlock `G.mu`, then run `snprintf`.

### 5. [NOTE] Unsynchronized reads of `g_out.shown` and `g_out.lat_sum` (pre-existing pattern from `report()`)
- **Location:** `mods/analog/view/view.c:811-816` (with writers at `view.c:268, 272`)
- **What is wrong:** `scaler()` updates `g_out.shown` and `g_out.lat_sum` with plain (non-atomic) writes while `flight_report()` reads them with `__atomic_load_n(..., __ATOMIC_RELAXED)`. Strictly speaking, plain write + atomic load is a C11 data race (though single-copy atomic on aligned 32/64-bit AArch64 loads/stores). Also, because the two counters are read separately, an intervening update can skew `shown - shown0` vs `lat_sum - lat0` by 1 field (~0.17% over ~600 fields; harmless, no div-by-zero). Finally, `view.c:268` increments `g_out.shown` in the `chase` branch without incrementing `g_out.lat_sum`; in the rare corner case where `chase == 1 && G.p.vsync == 0` (~1 field right after `pace_set()`) and the rest of the 10 s window falls back to `chase == 0`, `shown - shown0` overcounts by that 1 field.
- **Suggested fix:** Acceptable as-is (matches `report()` and keeps `scaler()` untouched in this commit). If `scaler()` is edited later, using `__atomic_store_n(..., __ATOMIC_RELAXED)` on `g_out.shown` and `g_out.lat_sum` (zero extra instruction cost on AArch64) removes the formal C11 data race.

### 6. [NOTE] Interpreting `panel` alongside `ahead` and scope of `LATENCY.md:13`
- **Location:** `docs/tangzlol/evidence/phase5/LATENCY.md:11, 13`, `mods/analog/README.md:77-82`, `mods/analog/view/view.c:246`
- **What is wrong:** Nothing is factually wrong in `README.md` or `LATENCY.md`'s definition of `panel`, which clearly excludes camera, VTX, radio constant delay, and panel light. Two mathematical subtleties are worth keeping in mind during Phase 5 experiments:
  1. In `view.c:246`, `w = pace_wait(&G.p, rows, t)` means `t + w` equals the panel's scanout timestamp for row `rows` (`t` cancels out unless a batch misses its refresh). Because `pace_now()` accepts startup offsets up to `+0.9 ms` (try 1) or `+2.5 ms` (try 2) (`pace.h:42-43, 160-162`) and `PACE_SLOWER = 2e-6` drifts `ahead` upward by ~`0.12 ms/min` (up to `PACE_FAR = 6.0 ms`), `panel` can vary by 1–3+ ms between identical runs or over a flight purely from `ahead`. When comparing builds, read `panel` **together with `ahead`** (`panel − ahead` tracks the viewer's own decode+scale time).
  2. `LATENCY.md:13` ("ถ้าแก้โค้ดแล้ว B ลด A ต้องลดเท่ากันโดยประมาณ"): holds for `cleaner`/`decode`/`scaler` processing changes across fresh runs, **except** (a) radio-hook/USB framing changes (e.g., `cp_offload` adds `0.18 ms` before USB, `README.md:161`) shift `b->ideal` and are invisible in `panel` (B) while affecting A, and (b) any future decoder filter that adds whole-line lookahead without adjusting `V.sent` would also shift A without showing up in B.
- **Suggested fix:** Optional brief note in `LATENCY.md` reminding the experimenter to compare `panel` together with `ahead` across runs.

---

## Point-by-Point Check Against Review Criteria

1. **`view.c` correctness and safety:**
   - **Threads & lock order:** `flight_report()` runs on `main` (`SCHED_FIFO` prio 5) once every 10 s (`t - last < 10000000u`). `C.mu` is unlocked at line 798 before `G.mu` is locked at line 806; no lock is ever nested across the entire file (`pacer` takes only `G.mu`, `cleaner` takes `C.mu` and `G.mu` disjointly, `scaler` takes `P.mu`, `G.mu`, `S.mu` disjointly, `later_run` takes no locks). Zero deadlock risk, zero blocking on flash I/O (`later_to()` is lock-free and drops if busy). Only minor lock improvement is moving `snprintf` outside `G.mu` (Finding 4).
   - **Reset of `G.n/G.sum/G.max/G.tears`:** `report()` (`!g_status`, line 1054) and `flight_report()` (`g_status`, line 1070) are strictly mutually exclusive; nothing else reads these four fields, and `G.p.*` pacing state is not modified.
   - **Formats, arg order, division by zero, overflow:** All 5 format specifiers in `snprintf(lat, ...)` and all 19 in `flight_log(...)` match their argument types and order (verified with `gcc -Wformat=2`). Division by `G.n` is guarded by `if (G.n)`; division by `shown - shown0` is guarded by `shown != shown0` (unsigned subtraction handles 32-bit wrap). `G.n` (~72k/10 s) and `G.sum` (~1.4e9 µs/10 s) have huge headroom against overflow/precision loss; `lat_sum` (`uint64_t` µs) does not overflow for millennia.
   - **Buffer size & truncation:** `flight_log()` itself stays in-bounds (`sizeof line - n - 1` leaves room for `\n\0`), and `lat[128]` holds at most ~78 bytes. However, `later.h:24` is still `text[512]`, causing a mismatch with `line[768]` (Finding 1).
2. **Meaning of `panel` (NTSC, PAL, `G.p.off`) & wording:**
   - `b->ideal` (`skew_ideal`) is the zero-jitter monotonic arrival time of the block's last sample (= air time + constant minimum radio/USB delay). `V.sent` (`view.c:540`) subtracts `(n - k + D.ph_pend_n + D.vb_len - D.line_start) * 1e6 / RADIO_RATE`, giving the ideal air-completion time of the last completed line (`have - 1`, modulo constant radio/USB delay).
   - In `scaler()` (`view.c:246`), `sent - (have - rows * f->h / g_height) * (f->h == 288 ? 64.0 : 63.5556)` estimates when the source line at output row `rows` completed on the air (within ~1–2 lines / ~0.1–0.2 ms due to integer division and the 4-tap vertical cubic lookahead), and `t + w` is when the panel's scanout reaches row `rows` (with `w` jumping by `+T` when a batch arrives late, triggering `G.tears++` for `w > T - 2000`).
   - Both **NTSC** (`f->h == 240`, `63.5556 µs/line`, `pace_period ≈ 16.68 ms <= 18 ms`) and **PAL** (`f->h == 288`, `64.0 µs/line`, `pace_period ≈ 20.0 ms > 18 ms`) are handled consistently in `pace.h` and `view.c:216, 246`.
   - When **`G.p.off` becomes 1**, `, whole fields` is printed only on the single transition line and drops off subsequent `field X ms` lines (Finding 2).
   - Wording in `README.md` and `LATENCY.md` is clear and does **not** falsely claim `panel` is camera-to-eye; see Finding 6 for the `panel` vs `ahead` nuance.
3. **Impact on picture-path latency, timing, or CPU:**
   - Negligible / unmeasurable. `cleaner`, `scaler`, `pacer`, and `decode` are completely unchanged. `flight_report()` runs once every 10 s on `main`, adding ~5–15 µs (~0.0001% CPU) and a brief `G.mu` lock once per 10 s.
4. **`LATENCY.md` 240 fps method:**
   - Fundamentally sound concept (external optical camera-to-eye paired with internal `panel` in `radio.log`), but needs fixes for rolling-shutter alignment, waiting for beam-chasing lock post-blink, the line-39 parentheses typo, and PWM/VFR/statistics/settings notes (Finding 3).
5. **Anything stopping RAM install on the goggles now:**
   - **No.** Safe to RAM-install to verify the new `radio.log` output on real hardware; fix Findings 1–3 before filming the formal 240 fps baseline or shipping permanently.

---

## Verification & What Was NOT Checked / NOT RUN

- **Checked / run:**
  - Read-only `git status`, `git log`, `git diff 191dd24..bc3c039`, and full source inspection of `mods/analog/view/view.c`, `pace.h`, `later.h`, `screen.h`, `screen.c`, `picture.h`, `picture.c`, `radio.h`, `radio.c`, `fm_cvbs_demod.h`, `fm_cvbs_demod.c`, `mods/analog/README.md`, `docs/tangzlol/evidence/phase5/LATENCY.md`, `mods/analog/test/pace_test.c`, and `mods/analog/test/later_test.c`.
  - Compiled and ran `mods/analog/test/pace_test.c` with w64devkit `gcc -O2 -Wall -Wextra -std=gnu11` in an external scratch directory: compiled cleanly, output `ok`.
  - Compiled and ran a standalone format/length check harness in an external scratch directory with `gcc -O2 -Wall -Wextra -Wformat=2 -std=gnu11` covering `flight_report()`'s exact format strings: zero warnings; typical line 305 B, worst-realistic 352 B, field-fallback 271 B (all including `\n`).
- **NOT RUN / NOT CHECKED:**
  - `./tg dev build --only=analog` (Android NDK r27c cross-compilation of `view.c` — developer-reported pass, not re-run here).
  - `mods/analog/test/*.test.ts` (including Linux-only tests `later.test.ts` and `pace.test.ts` via tsx).
  - Runtime execution of `analog_view` on Linux or on DJI Goggles 3 hardware (RAM install, `radio.log` capture, NTSC/PAL live signals, `G.p.off` fallback).
  - 240 fps camera-to-eye filming.

CONDITIONAL PASS
