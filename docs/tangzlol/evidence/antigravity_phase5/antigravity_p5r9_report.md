# Phase 5 Round 9 Code Review (`60edfd0..b6b2fbc`)

Target: `C:\Users\thani\tzmod-review\p5r9\repo` at `b6b2fbc` (read-only).

## Summary of Verification Checks

1. **`pace_fit` / `pace_drift` / `pace_trim` math & precision (`mods/analog/view/pace.h:134-161`)**
   - **Units & sign**: Correct. `x = (t - p->f0) / 1e6` is in seconds (`p->vsync` is in us of the goggles' monotonic clock) and `y = ahead - PACE_AHEAD` is in us, so `b = sxy / sxx` is in us/s = ppm and `*d = b * 1e-6` is fractional drift. Since `ahead = panel_scan_time - row_write_time`, a growing `ahead` (`d > 0`) means the panel is slower than the camera ($T_p / T_c = 1 + d$).
   - **Prediction & target**: Correct. With current pixels `now = (double)p->h * p->v`, the camera's field in panel pixels is `now / (1 + d)`, so a candidate `(h, v)` has predicted drift $(1 + d) \cdot h \cdot v / \text{now} - 1$, and targeting drift `PACE_SLOWER` requires `now * (1 + PACE_SLOWER) / (1 + d)`. Because `pace_timing()` uses `k = ceil(want / i)`, `trimmed >= PACE_SLOWER` (+2 ppm) holds automatically (giving a +2 ppm margin against small positive errors in `d`). If `plain` and `trimmed` pick the exact same `(h, v)`, `plain == trimmed` bit-for-bit, so `pace_trim()` returns `0` ("from the rate").
   - **Numeric precision**: Sound. Subtracting `p->f0` keeps `x` starting at 0, and `y` is bounded within a few ms; even over hours of flight, `sxx`, `sxy`, `syy - b * sxy` retain ~50+ bits of `double` precision with no `sqrt` (no NaN if rounding yields `-1e-12`). `sxx <= 0` guards against division by zero, and `fabs(*d) < PACE_TRIM_MAX` / `rest < PACE_TRIM_RMS * PACE_TRIM_RMS` reject NaN.
   - **PAL/NTSC switch & `moved` & > 3 s fades**: Safe. `camera_rate` (`view.c:306-312`) calls `pace_new(&G.p); G.p.set = 0;` on standard change; > 3 s signal loss (`view.c:386-391`) calls `pace_new(&G.p)`, clearing `p->trim` and `pace_fit_clear(p)`. The `moved` case only triggers during `p->looks < PACE_FIRST` (5 s), well below `PACE_TRIM_SEEN` (100 s), so `pace_drift` returns 0.
   - **Jump contamination (< 3 s reset/glitch without `pace_new`)**: **Issue found — see Finding 1 (MAJOR).**

2. **`pace_timing` safety inside `pace_trim` and `p->trim` lifecycle (`mods/analog/view/pace.h:108-117,150-167,192-204`)**
   - `pace_timing()` reads `p->trim`, `p->field` (and `pace_pal`/`pace_in`), `p->skew`, `p->warm`, and `p->rows`. When `pace_trim()` runs in `pace_end()`, `p->field > 0` and `p->set != 0` are already checked (`pace.h:171`), `p->h` and `p->v` are non-zero, `p->rows` is 960 or 1080, and `|d| < 50e-6` keeps `want` within ±52 ppm of `now` (safe hardware range). `p->trim` is restored to `0` before `pace_trim()` returns.
   - **Lifecycle gap**: `pace_set()` does not clear `p->trim`, `pace_end()` computes/stores `p->trim` even on the `p->off = 1` branch, and `view.c:116` reads `G.p.trim` after `pace_now()`'s start loop rather than before it — **see Finding 2 (MINOR).**

3. **`PACE_LATER = 400` us (`mods/analog/view/pace.h:50,208-210`, `mods/analog/view/view.c:90-122`)**
   - `PACE_LATER` is only checked on try 1 (`tries < 2`). For `tries >= 2`, `pace_again()` only retries on `missed < -PACE_EARLY (-400)` or `missed > PACE_LATEST (+2500)`. Worst-case starts per `pace_now()` remain capped at `STARTS = 6` (~0.9 s), and `p->sets` (compared against `PACE_SETS = 3`) is incremented once per `pace_now()` call in `pace_set()`, not by `tries`, so extra retries cannot cause tearing or push the pacer into `whole fields`.
   - **Start-jitter / mid-flight caveat**: **see Finding 3 (MINOR).**

4. **`view.c` threads/locks, new `G` fields, formats, worst-case line length (`mods/analog/view/view.c:86-88,95-121,809-840`)**
   - **Locking**: All new `G` fields (`said, set_h, set_v, set_tries, set_trim, set_off, set_warm`) are accessed exclusively under `G.mu`. `pace_drift(&G.p, &drift)` under `G.mu` is O(1) (~10 FP ops), safe to hold across. (One snapshot ordering race on `G.p.trim` in `pace_now()` — see Finding 2.)
   - **Line length**: Verified in C with all sections present (`antennas 100/100/100/100 %`, `panel`, `drift -49.9 ppm`, `whole fields`, `panel set 4300x1320 from the drift, 6 tries, off -10.0 ms, warm 25.0 ppm`):
     - `dr[40]`: 17 bytes max
     - `lat[128]`: 88–91 bytes max
     - `set[96]`: 75 bytes max
     - Full `flight_log` line including 20-byte timestamp and `\n`: **438 bytes** realistic worst case (**446 bytes** with extreme values like `t=100000`, `pauses 9999 (10000 ms)`, `panel 100.0 ms (max 999.9)`), comfortably under `later.h`'s 512-byte buffer (511 chars + NUL).
   - **Formats**: All `snprintf` format specifiers match argument types. One missing `, failed` indicator when `ok == 0` — **see Finding 4 (MINOR).**

---

## Findings

### 1. [MAJOR] Out-of-bounds looks enter `pace_fit`, and `PACE_TRIM_RMS = 400.0` us passes midpoint step jumps up to 1600 us (can pick negative drift → tearing / `whole fields`)
- **Location**: `mods/analog/view/pace.h:48`, `mods/analog/view/pace.h:186`
- **What is wrong**:
  1. `pace_fit(p, p->vsync, p->ahead)` (`pace.h:186`) runs *before* the out-of-bounds check (`pace.h:189`). Thus the `PACE_LOOKS` (3) bad looks that trigger a re-set are always added to the OLS fit at the extreme right endpoint (maximum leverage). In C simulation, if a sudden jump (e.g., < 3 s camera reset without `pace_new`) triggers 3 bad looks at `span = 120 s`, a `+3000 us` jump produces `RMS = 325 us < 400 us` (passing `pace_drift`) and biases `d` by `+1.81 ppm`; at minimum `n = 60` over `100 s` (after fades), a `+2000 us` jump biases `d` by `+6 ppm` while still passing RMS.
  2. For a step jump of height $H$ near the midpoint of $[0, L]$ (e.g., a < 3 s camera reboot or sync slip whose new phase lands inside `[150, 6000]` us), the OLS residual RMS is $H/4$ and the spurious slope is $3H / (2L)$. With `PACE_TRIM_RMS = 400.0` us, any step up to $H = 1600\text{ us}$ passes (`RMS <= 400 us`) and adds up to `+20 ppm` of false positive drift at `L = 120 s`. By comparison, clean-flight RMS is `11–49 us` in simulation (even at 1500 us row jitter) and `94–126 us` on the real goggles baseline log (`docs/tangzlol/evidence/phase5/radio_20261216_ram_749608b_R8_panel.log`, 64 samples up to the re-set at `t=2830`). In our C simulation, a `+1400 us` < 3 s jump at 90 s passed `pace_drift`, caused `pace_trim` to select a timing with `-10.43 ppm` true drift, drove `ahead` into `PACE_LATE` in 88 s, exhausted `PACE_SETS = 3`, and permanently fell back to `whole fields` (`p->off = 1`, 13,321 late fields).
  3. As a lesser related case, if a slow-warming camera (`tau = 60 s`, `25 ppm` total warming) hits `PACE_FAR` early (~170 s), the equal-weight OLS over `[0, 170]` s averages the steep early warming curve with the flatter tail, biasing `d` high enough to pick `-4.38 ppm` drift (causing one extra blink at 401 s, though 0 late fields).
- **Suggested fix**:
  1. Move `pace_fit(p, p->vsync, p->ahead);` into the good-look path (`pace.h:190`):
     ```c
     if (!p->bad) { pace_fit(p, p->vsync, p->ahead); p->looks++; return; }
     ```
  2. Tighten `PACE_TRIM_RMS` from `400.0` to `200.0` us (still ~1.6x above the ~125 us RMS observed on the goggles, halving the maximum undetectable step jump to 800 us).
  3. Optionally, store the last good `ahead` (`double flast`) and call `pace_fit_clear(p)` whenever `p->fn > 0 && fabs(ahead - p->flast) > 600.0` (the real goggles log had a max 10 s step of `500 us`, so 600–700 us cleanly resets the fit on a < 3 s phase jump without false resets).

### 2. [MINOR] `p->trim` is not cleared in `pace_set()` (nor skipped on the `p->off` path), and `pace_now()` snapshots `G.p.trim` after the start loop
- **Location**: `mods/analog/view/pace.h:193-194`, `mods/analog/view/pace.h:198-204`, `mods/analog/view/view.c:95-98`, `mods/analog/view/view.c:116`
- **What is wrong**:
  1. `pace_set()` leaves `p->trim` non-zero after applying a trimmed setting. Currently this is masked only because `pace_end()` overwrites `p->trim` on the next re-set and `pace_new()` zeroes it, but it violates the `pace_t` invariant (`0: from the camera's rate`) and leaves stale state if `pace_timing()` is ever called while `p->set == 1`. Likewise `pace_end:193` computes and stores `p->trim = pace_trim(p)` even when `p->sets >= PACE_SETS` and the panel is giving up (`p->off = 1`).
  2. `pace_now()` snapshots `h, v, at, warm` under `G.mu` before the `do ... while` loop (`view.c:95-98`), but reads `const int trimmed = G.p.trim > 0;` *after* the loop (`view.c:116`, 150–900 ms later). If the main thread calls `pace_new(&G.p)` during the loop (`g_bad == GONE_AFTER` or `pal != K.pal`), `G.p.trim` is zeroed and `radio.log` misreports `"from the rate"` for a trimmed setting.
- **Suggested fix**:
  - In `view.c:97`, move `const int trimmed = G.p.trim > 0;` into the first `G.mu` lock block next to `warm = G.p.warm`.
  - In `pace.h:202` (`pace_set`), add `p->trim = 0;`.
  - In `pace.h:193-194` (`pace_end`), change to:
    ```c
    if (p->sets < PACE_SETS) { p->trim = pace_trim(p); p->set = 0; }
    else { p->trim = 0; p->off = 1; }
    ```

### 3. [MINOR] `PACE_LATER = 400` us sits inside slow-start jitter and also applies to mid-flight re-sets
- **Location**: `mods/analog/view/pace.h:50-52`, `mods/analog/view/pace.h:208-210`, `mods/analog/view/view.c:99-114`
- **What is wrong**:
  1. Per upstream measurements (`screen.h:26-27` and prior `pace.h` comment), slow starts are "most within 0.5 ms", "some are 1-2 ms late", and 28/62 (~45%) land at `SCREEN_START_FAST` (100 us). Lowering `PACE_LATER` from `900` to `400` us triggers a retry on try-1 starts that are `401–900 us` late. Because `tries < 2` is false on try 2, try 2 accepts anything up to `PACE_LATEST` (+2500 us) — so retrying a `+450 us` start can both add a blink and land on a *worse* `+1.0–2.5 ms` start, or flip to `SCREEN_START_FAST` (`missed ≈ -7.8 ms < -PACE_EARLY`) and force 3+ blinks (up to `STARTS = 6`).
  2. The comment frames the extra start as happening "at the beginning, before a flight", but `pace_again()` is shared with mid-flight re-sets (`p->sets > 0`), so a mid-flight re-set that lands `+450 us` late will also take an extra blink (or 3+ if it flips fast/slow) in flight.
- **Suggested fix**: Safe to observe on a RAM test (since `radio.log` now logs `N tries, off X ms`), or tighten the scope before flying by either: (a) using `PACE_LATER` of `550–600` us (clearing the "most within 0.5 ms" bulk while still retrying the `+0.9 ms` start seen on R8), or (b) passing `p->sets == 0` into `pace_again()` so `400` us is used only on the initial pre-flight start and mid-flight re-sets keep `900` us.

### 4. [MINOR] `radio.log`'s `panel set` omits `, failed` when `pace_now()` fails (`ok == 0`)
- **Location**: `mods/analog/view/view.c:87`, `mods/analog/view/view.c:118-121`, `mods/analog/view/view.c:819-820`
- **What is wrong**: `pace_now()` appends `", failed"` to `stderr` when `!ok` (`view.c:121`), which sets `G.on = 0` and permanently disables beam-chasing for the run. `radio.log` omits this flag, logging `| panel set 3508x1130 from the rate, 1 tries, off 0.0 ms, warm 0.0 ppm`, which looks identical to a successful zero-offset start.
- **Suggested fix**: Store `G.set_ok = ok;` under `G.mu` in `pace_now()`, copy `sok = G.set_ok` in `flight_report()`, and append `sok ? "" : ", failed"` in `snprintf(set, sizeof set, ...)` (8 extra bytes: `set` max 83/96, full line max 446–454/512).

### 5. [NOTE] `pace_test.c` does not cover PAL drift, negative-drift recovery, or jump rejection
- **Location**: `mods/analog/test/pace_test.c:144-148`
- **What is wrong**: The new 40-minute test only runs NTSC with `g_field_err` in `-2..+6` ppm; it does not test PAL, negative drift correction, `PACE_TRIM_MAX`, or `PACE_TRIM_RMS` rejection. (We tested PAL and `g_field_err` in `-10..+15` ppm externally: PAL trimmed cleanly from `+7.25` to `+5.36` ppm with 0 late and 0 off.)
- **Suggested fix**: Add unit checks in `pace_test.c` for PAL drift, negative `d` recovery, out-of-bounds look exclusion, and midpoint step-jump rejection after applying Finding 1.

---

## Flight-Test Readiness (RAM Install)

No crash, deadlock, buffer overflow, or sign/math error was found. However, **Finding 1 (MAJOR)** — specifically excluding bad looks from `pace_fit` and tightening `PACE_TRIM_RMS` — and **Finding 2 (MINOR)** are ~6 lines of trivial fixes that directly protect against a < 3 s dropout/reset causing negative drift and `whole fields` mid-flight. Apply Findings 1 and 2 before RAM-installing for a flight test (Findings 3 and 4 are optional for a first test flight, though worth watching in `radio.log`).

---

## What Was Run / Not Run

- **Run (PC `w64devkit` gcc)**:
  - Compiled (`-Wall -Wextra -Werror -O2`) and ran `mods/analog/test/pace_test.c` → `ok`.
  - Compiled and ran standalone C harnesses testing: NTSC & PAL 40-min flights (`g_field_err` `-10..+15` ppm), cold-camera warming curves, midpoint and end-of-window step jumps, clean-flight RMS across jitter `200..1500 us`, OLS slope/RMS on the real goggles log (`radio_20261216_ram_749608b_R8_panel.log`), and worst-case `radio.log` `snprintf` line lengths.
- **NOT RUN**:
  - Android NDK cross-build (`./tg dev build --only=analog --no-cache`) and compilation of `mods/analog/view/view.c` (reviewed statically).
  - On-goggles execution (`screen_stop`/`screen_start`/`screen_vsync` start-jitter behavior under `PACE_LATER = 400`, live `later.h` `radio.log` output).

CONDITIONAL PASS
