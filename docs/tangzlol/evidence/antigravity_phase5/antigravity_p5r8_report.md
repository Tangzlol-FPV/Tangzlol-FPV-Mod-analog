# Independent Code Review — Phase 5 Round 8 (`bc3c039..567dd5b`)

- **Reviewer:** Antigravity (Gemini 4 Neon, High)
- **Reviewed commit:** `567dd5b` (`bc3c039..567dd5b`, net `191dd24..567dd5b`) in `C:\Users\thani\tzmod-review\p5r8\repo` (read-only, untouched)
- **Changed code/docs in this commit:**
  - `mods/analog/view/view.c` (+6 / -5)
  - `mods/analog/README.md` (+3 / -1)
  - `docs/tangzlol/evidence/phase5/LATENCY.md` (+18 / -9)
  - (Plus archived round 7 raw prompt/report under `docs/tangzlol/evidence/antigravity_phase5/`)

---

## Summary of Findings

- **BLOCKER:** 0
- **MAJOR:** 0
- **MINOR:** 0
- **NOTE:** 1 (carried over from Round 7; no action required)

All four MINOR findings and NOTE-6 from Round 7 are cleanly resolved, with no regressions introduced.

---

## Verification of Round 7 Fixes

1. **MINOR-1 (`mods/analog/view/view.c:751` vs `mods/analog/view/later.h:24`) — RESOLVED:**
   - `flight_log()` restores `char line[512];` matching `later.h`'s `char text[512];`, preserving the invariant that `flight_log()`'s trailing `\n` (`line[n]`, `n <= 510`) is never truncated away by `later_to()`.
   - Verified with a standalone `gcc -O2 -Wall -Wextra -Wformat=2` harness against `flight_report()`'s exact format strings:
     - Typical 10 s line (`antennas` + `panel ...`): **305 bytes** including `\n` (206 bytes headroom in 512 B).
     - Worst-realistic 10 s line (`t=99999`, 100% loss, `99999` pauses/gains, `antennas 100/100/100/100 %`, `panel 19.9 ms (max 25.0), ahead -15.0 ms, missed 100.0%, whole fields`): **353 bytes** including `\n` (158 bytes headroom in 512 B).
     - Worst-realistic `field` + `whole fields` line: **311 bytes** including `\n` (200 bytes headroom in 512 B).
   - Zero `-Wformat=2` warnings.

2. **MINOR-2 (`mods/analog/view/view.c:807, 815-816`, `mods/analog/README.md:82-84`, `docs/tangzlol/evidence/phase5/LATENCY.md:24-25`) — RESOLVED:**
   - `off = G.p.off` is captured under `G.mu` and appended to both the `panel` line (`view.c:810-811`) and the `field` fallback line (`view.c:815-816`), so every 10 s line after the panel gives up remains visibly marked `, whole fields`.
   - Both `README.md:82-84` and `LATENCY.md:24-25` explicitly explain that `field` omits field accumulation (16.7 / 20 ms) and the wait for the panel, and must not be compared directly with `panel`.

3. **MINOR-3 (`docs/tangzlol/evidence/phase5/LATENCY.md:31-50`) — RESOLVED:**
   - Line 46 fixes the missing outer parentheses: `((เฟรมที่ไฟในแว่นติด) − (เฟรมที่ไฟจริงติด)) × 4.17 ms`.
   - Lines 40-41 add rolling-shutter alignment (real LED and goggle lens placed close together on the same horizontal level, plus adequate lighting).
   - Lines 42 and 44 add waiting ~10 s after the picture appears (past the startup blink) before flashing, matching `radio.log` time (goggles wall clock), and verifying the test window stayed in `panel` mode with low `missed`.
   - Lines 33, 36-37, and 46-49 add the non-PWM/non-ramping LED guidance, DVR off, picture shape + camera model, 1-field (16.7 ms) phase spread, `mean ± SD` + `median` + `min–max`, 20-event sensitivity (≥4–5 ms vs 1–2 ms), and VFR/duplicate-frame check.

4. **MINOR-4 (`mods/analog/view/view.c:806-811`) — RESOLVED:**
   - `gn`, `tears`, `gsum`, `gmax`, `ahead`, and `off` are copied to locals with matching types (`unsigned`, `double`, `int`) and `G.n/G.tears/G.sum/G.max` are reset under `G.mu`; `G.mu` is unlocked before `snprintf` runs on line 810. Critical section is minimal (~20 ns), no nested locks, no division by zero (`if (gn)` and `shown != shown0`).

5. **NOTE-6 (`mods/analog/README.md:83-84`, `docs/tangzlol/evidence/phase5/LATENCY.md:26-27`) — RESOLVED:**
   - Both files advise reading `panel` together with `ahead`, and `LATENCY.md:27` notes that hook/USB changes (such as CP offload) can move A without showing up in B.

---

## Remaining / New Findings

### 1. [NOTE] Pre-existing unsynchronized write vs atomic load on `g_out.shown` / `g_out.lat_sum`
- **Location:** `mods/analog/view/view.c:813-814` (readers) and `mods/analog/view/view.c:268, 272` (writers, unchanged)
- **What is wrong:** Carried over from Round 7 (and pre-existing in `report()`): `scaler()` updates `g_out.shown` and `g_out.lat_sum` with plain writes while `flight_report()` reads them with `__atomic_load_n(..., __ATOMIC_RELAXED)`. On aligned 32/64-bit AArch64 accesses this is single-copy atomic in hardware, and a 1-field skew across two separate loads is ~0.17% over 10 s (guarded against div-by-zero by `shown != shown0`).
- **Suggested fix:** None needed for this commit (keeps `scaler()` untouched); if `scaler()` is edited later, switch those two writes to `__atomic_store_n(..., __ATOMIC_RELAXED)`.

*(Tiny editorial trivia, not a finding: `LATENCY.md:36` lists `(4:3 / 16:9)` while `picture_shape` also has `Native 2x`; harmless.)*

---

## Verification & What Was NOT Checked / NOT RUN

- **Checked / run:**
  - Read-only `git status`, `git log`, `git diff bc3c039..567dd5b`, and full inspection of the changed sections in `mods/analog/view/view.c`, `mods/analog/README.md`, and `docs/tangzlol/evidence/phase5/LATENCY.md`.
  - Compiled and ran a standalone C format and 512-byte line-length harness in an external scratch folder using w64devkit `gcc -O2 -Wall -Wextra -Wformat=2 -std=gnu11` covering typical `panel`, worst-realistic `panel ... , whole fields`, and worst-realistic `field ... , whole fields` lines (0 warnings, max 353 B ≤ 511 B, no truncation).
- **NOT RUN / NOT CHECKED:**
  - `./tg dev build --only=analog --no-cache` (NDK r27c cross-compilation — developer-reported pass, not re-run here).
  - `mods/analog/test/*.test.ts` and Linux runtime tests.
  - Running `analog_view` on DJI Goggles 3 hardware (RAM install, `radio.log` capture, NTSC/PAL, `G.p.off` fallback) and 240 fps filming.

PASS
