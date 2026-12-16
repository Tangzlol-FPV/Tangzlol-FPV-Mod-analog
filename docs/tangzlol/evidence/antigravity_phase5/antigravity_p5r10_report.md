# Phase 5 Round 10 Code Review (`b6b2fbc..1960803`)

Target: `C:\Users\thani\tzmod-review\p5r10\repo` at `1960803` (read-only).

## Verification of Round 9 Fixes

1. **R9 MAJOR-1 (`mods/analog/view/pace.h:48-49,75,136-143,193`) — VERIFIED FIXED**
   - `pace_fit()` now runs strictly inside `if (!p->bad)` (`pace.h:193`), so out-of-bounds looks never enter the fit.
   - `PACE_TRIM_JUMP = 600.0` us (`pace.h:49,138-139`) clears the fit on single-step jumps > 600 us; `p->flast` is guarded by `p->fn > 0` before being read and updated unconditionally right after, so it is never read stale after `pace_fit_clear()`.
   - `PACE_TRIM_RMS` tightened `400.0 -> 200.0` us (`pace.h:48`).
   - **Re-run of R9 step-jump scenario (`+1400 us` at 90 s, plus `±550..±1500 us` at 90 s without `pace_new`)**:
     - `+1400 us` at 90 s (which in R9 picked `-10.43 ppm`, had `13,321` late fields, and fell back to `off = 1` whole fields): now clears the fit on the jump, falls back cleanly to `trim = 0` at `t = 115 s`, and trims cleanly to `+2.18 ppm` at `t = 276 s` with **`late = 0, off = 0`**.
     - All tested step jumps (`+550, +590, +650, +1000, +1400, +1500, -1000, -1400 us` at 90 s) completed with **`late = 0, off = 0`**.
   - **Real goggles baseline log (`radio_20261216_ram_749608b_R8_panel.log`)**: 64 samples up to the re-set at `t = 2830` → **`0` jump clears**, `pace_drift` returns `1` (`slope = +6.70 ppm`, `rms = 122.0 us < 200 us`).
   - **Re-run of R9 slow-warming-camera scenario (`tau = 60 s, 25 ppm` total warming, `+10 ppm` rate error, `+1.5 ms` late first start)**: unchanged from R9 (`set #2` at `t = 172 s` picks `-4.38 ppm`, `set #3` at `t = 401 s` recovers to `+2.18 ppm`, `late = 0, off = 0`). See Note 2.

2. **R9 MINOR-2 (`mods/analog/view/pace.h:196,203`, `mods/analog/view/view.c:98`) — VERIFIED FIXED**
   - `pace_set()` clears `p->trim = 0` (verified `0.0` after `pace_set` in C).
   - `pace_end()` only calls `pace_trim()` when `p->sets < PACE_SETS` and sets `p->trim = 0` on the `p->off = 1` branch.
   - `pace_now()` reads `trimmed = G.p.trim > 0` in the first `G.mu` lock block alongside `h, v, at, warm`.

3. **R9 MINOR-3 (`mods/analog/view/pace.h:51-54,210-212`, `mods/analog/view/view.c:98,115`) — PARTIALLY FIXED (see Finding 1)**
   - `pace_again(missed, tries, first)` correctly applies `PACE_LATER_FIRST` (600 us) when `first != 0` and `PACE_LATER` (900 us) when `first == 0` on try 1 only (`tries < 2`), leaving `tries >= 2` (`-PACE_EARLY`, `PACE_LATEST`) and `STARTS = 6` unchanged.
   - However, `initial = G.p.sets == 0` in `view.c:98` is also `1` on normal mid-flight re-sets after > 5 minutes because `pace.h:195` resets `p->sets = 0` when `p->looks > PACE_LONG`. See Finding 1 (MINOR).

4. **R9 MINOR-4 (`mods/analog/view/view.c:87,119,813,819-820`) — VERIFIED FIXED**
   - `G.set_ok` is stored under `G.mu` in `pace_now()`, copied under `G.mu` in `flight_report()`, and appends `", failed"` when `!sok`.
   - **Worst-case `radio.log` line length (verified in C with all parts present, including `, failed`)**:
     - `dr[40]`: 17 bytes
     - `lat[128]`: 88 bytes realistic / 91 bytes extreme
     - `set[96]`: **83 bytes** (` | panel set 4300x1320 from the drift, 6 tries, off -10.0 ms, warm 25.0 ppm, failed`)
     - Full `flight_log` line including 20-byte timestamp and `\n`: **446 / 512 bytes** realistic worst case (**454 / 512 bytes** extreme worst case), comfortably under `later.h`'s 512-byte buffer (511 chars + NUL).

5. **R9 NOTE-5 (`mods/analog/test/pace_test.c:145-155`) — VERIFIED**
   - 40-minute drift test now runs both NTSC and PAL, plus `pace_again` checks for both `first = 0` and `first = 1`. Compiled with `w64devkit` gcc (`-Wall -Wextra -Werror -O2`) and ran → `ok`.

---

## Findings

### 1. [MINOR] `initial = G.p.sets == 0` is true on normal > 5 min mid-flight re-sets (resets `PACE_LATER` to 600 us instead of 900 us)
- **Location**: `mods/analog/view/view.c:98` (interaction with `mods/analog/view/pace.h:195`)
- **What is wrong**: `pace_end()` runs `if (p->looks > PACE_LONG) p->sets = 0;` (`pace.h:195`) before setting `p->set = 0`. On any normal mid-flight drift re-set after > 5 minutes (`PACE_LONG = 600` looks — e.g., 10.8 min on the goggles baseline, or `t = 415 s` in our C test), `G.p.sets` has just been reset to `0` when `pace_now()` reads `const int initial = G.p.sets == 0;`. Consequently, normal > 5 min mid-flight re-sets get `initial = 1` (`PACE_LATER_FIRST = 600` us) rather than upstream `PACE_LATER = 900` us as documented. (Not a flight-safety hazard: 600 us is above the 0.5 ms slow-start bulk, cannot cause tearing, and does not increment `p->sets`.)
- **Suggested fix**: In `mods/analog/view/view.c:98`, check `G.p.looks` (which is only cleared in `pace_set()` *after* `pace_now()`):
  ```c
  const int trimmed = G.p.trim > 0, initial = G.p.sets == 0 && G.p.looks < PACE_FIRST;
  ```
  This stays `1` on initial startup (`looks == 0`), PAL/NTSC switch (`pace_new` zeros `looks`), and > 3 s power-cycle `moved` (`looks < PACE_FIRST`), while reliably returning `0` (900 us) on every mid-flight drift re-set (both before and after `PACE_LONG`). (Alternatively, `G.sets == 0` if `600 us` is wanted strictly once per viewer start.)

### 2. [NOTE] Slow-warming camera early re-set & untested jump rejection in `pace_test.c`
- **Location**: `mods/analog/view/pace.h:137-152`, `mods/analog/test/pace_test.c:145-155`
- **What is wrong**:
  1. In the synthetic extreme slow-warming case (`tau = 60 s, 25 ppm` warming, `+10 ppm` rate error, `+1.5 ms` late start) where `PACE_FAR` is hit at `t = 172 s`, equal-weight OLS over `[0, 172]` s still averages the early warming curve with the flatter tail (residual RMS < 200 us), picking `-4.38 ppm` at `set #2` and recovering to `+2.18 ppm` at `set #3` (`t = 401 s`, `0` late fields, `0` whole fields). Acceptable as-is; real cameras warm faster (`PACE_TAU = 26 s`) and do not hit `PACE_FAR` at 2.8 min unless rate error is very large.
  2. As noted in the prompt, `pace_test.c` still does not unit-test `PACE_TRIM_JUMP` / `PACE_TRIM_RMS` rejection directly (though we verified both externally in C).
- **Suggested fix**: Non-blocking; optionally add a compact unit test in `pace_test.c` exercising `pace_fit`/`pace_drift` across a `> PACE_TRIM_JUMP` step and a `> PACE_TRIM_RMS` residual.

---

## Flight-Test Readiness (RAM Install)

Nothing blocks a RAM-install flight test on `1960803`. All R9 flight-safety issues (bad-look contamination, step-jump bias leading to tearing / `whole fields`, stale `p->trim`, `pace_now` snapshot race, missing `, failed`) are resolved and verified. Finding 1 (`view.c:98`) is a non-blocking 1-line MINOR fix that can be folded in either before or after the flight test.

---

## What Was Run / Not Run

- **Run (PC `w64devkit` gcc)**:
  - Compiled (`-Wall -Wextra -Werror -O2`) and ran `mods/analog/test/pace_test.c` → `ok`.
  - Compiled and ran a standalone C harness against `1960803`'s `pace.h`: R9 step-jump suite (`±550..±1500 us` at 90 s), R9 slow-warming camera suite, `G.p.sets == 0` check at > 5 min re-set (`t = 415 s`, `looks = 821`), real goggles baseline log (`radio_20261216_ram_749608b_R8_panel.log`) through `pace_fit`/`pace_drift`, and worst-case `radio.log` line length including `, failed`.
- **NOT RUN**:
  - Android NDK cross-build (`./tg dev build --only=analog --no-cache`) and compilation of `mods/analog/view/view.c` (reviewed statically).
  - On-goggles execution (live `screen_stop`/`screen_start`/`screen_vsync` timing jitter and `later.h` `radio.log` output).

PASS
