# Antigravity Review — Phase 10 Round 1 (`0.3.4-holdclock`, `9bc18fa8`)

**Scope:** Independent, read-only review of Tangzlol-FPV Mod analog test build `0.3.4-holdclock` (`9bc18fa8`, branch `tz/port-0.6.0-holdclock`) against `0.3.4-hold` (`46beb6ed`), `0.3.4-clock` (`5181eeca`), and `radio_0.3.4-hold_flight.log`.

---

## Summary of Checks

### 1. Are `TZ_HOLD_NOISY_LINES=1` and `TZ_CLOCK_FOLLOW=1` independent?
**Yes — the two flags operate on disjoint state and data paths, with no hazardous interaction.**

- **`TZ_HOLD_NOISY_LINES=1` (`mods/analog/view/fm_cvbs_demod.c:1181-1183, 1218`):**
  - Only disables the `8ba6565` blanking-clean clamp on `d->line_noise[y]`.
  - Its only runtime consumers are:
    1. `mods/analog/view/fm_cvbs_demod.c:1232` (`d->line_noise[y] == 0`), which is invariant because `8ba6565` only clamps values `> CLEAN_MOST` (`2`) down to `2`, never to `0`.
    2. `mods/analog/view/view.c:371` -> `mods/analog/view/picture.c:669-697` (`field_calm`), which holds torn lines (and `after = m->burst`) for up to `HOLD_MAX = 2` frames.
- **`TZ_CLOCK_FOLLOW=1` (`mods/analog/view/trim.c:36-41`):**
  - Only enables `trim_open()` -> `G.p.lock = 1` (`mods/analog/view/view.c:1090`), activating `pace_follow()` / `pace_clock()` / `trim_set()` (`mods/analog/view/pace.h:152-167`, `view/view.c:146-151`) and `lock == 1` timing selection in `pace_timing()`.
- **Does line holding affect pacer inputs (`P.clear`, `least[]`, `ahead`) or row timing?**
  - `P.clear[i]` (`view/view.c:398, 421`) and `g_learn` (`view/view.c:415`) are driven by `D.hsync_count` and `noise_steps()` (`view/video.h`), never by `line_noise` or `field_calm()`.
  - `camera_rate()` (`view/view.c:318-342`), `g_skew` (`view/view.c:168-175`), and `G.p.vsync` (`view/view.c:146`) are completely independent of `line_noise` and `field_calm()`.
  - **Only indirect timing link:** In `scaler()` (`view/view.c:254-276`), `field_calm(&calm, f, l, e)` runs immediately before `t = now_us()` is sampled for `pace_rows(&G.p, rows, t)`. When a line is held (`picture.c:682-687`), `field_calm()` performs three `memcpy` calls (1440 bytes total) and skips the NEON `calm()` temporal filter. Because `memcpy` is slightly *faster* than `calm()`, holding lines shifts `t` *earlier* by a few microseconds per 8-line batch (tens of µs across a field), which slightly *increases* the measured lead `w` (`ahead`) rather than causing late rows or tears. That tiny shift is well inside normal jitter (`PACE_GAP0 = 280 µs`, `PACE_AHEAD = 1000 µs`) and is smoothly absorbed by `pace_follow()` (10 s pull constant, `PACE_STEP = 1.0 ppm/refresh`).
- **Does `TZ_CLOCK_FOLLOW=1` affect `field_calm` or `HOLD_MAX`?**
  - No. `trim_set()` and `G.p.lock` never touch demodulation, `line_noise`, or `calm_t`.

### 2. Do both flags reach `analog_view`'s compile?
**Yes — both flags are applied to every translation unit in `analog_view` and participate in the object-cache key.**

- `mods/analog/mod.json:69-84`: `build.bins.analog_view` lists `src: ["view/*.c", "capture.c"]` (which includes both `view/fm_cvbs_demod.c` and `view/trim.c`) and `cflags: ["-O3", "-DCVBS_OUT_YUV", "-DTZ_HOLD_NOISY_LINES=1", "-DTZ_CLOCK_FOLLOW=1"]`.
- `host/cli/src/build.ts:254, 258, 293, 328`: `withLibs()` propagates `unit.cflags`, and `compile()` builds `flags = [tc.target, ...COMMON, ...(unit.cflags ?? []), "-fPIE"]` and passes that exact `flags` array to `cache.object(s, flags)` for every source file `s` in `analog_view`.
- `host/cli/src/objcache.ts:136`: `ObjCache.object()` hashes `[this.opts.salt ?? "", this.opts.cc, args, abs]` into the cache key, so switching from `0.3.4`, `0.3.4-clock`, or `0.3.4-hold` to `0.3.4-holdclock` cleanly invalidates stale `.o` files.

### 3. Do all Phase 8 PLL safety invariants still hold?
**Yes — zero code changes in the PLL/pacer/service safety path since Phase 8 PASS (`5181eeca`).**

- Verified via `changes_clock_5181eeca_to_9bc18fa8.diff`: `view/trim.c`, `view/trim.h`, `view/pace.h`, `view/view.c`, `view/service.c`, and `gen/tg_analog_contract.h` are byte-for-byte identical to `0.3.4-clock` (`5181eeca`).
- Re-verified invariants:
  - **Bounds:** `TG_CLOCK_MOST_PPM = 100` (`gen/tg_analog_contract.h:31`), `TRIM_MOST = 100.0` (`view/trim.h:11`), `PACE_TRIM = 100.0` (`view/pace.h:64`); `trim_set()` (`view/trim.c:72-76`) rejects `!(fabs(ppm) <= TRIM_MOST)` (including `NaN`) and out-of-range `f`, preserves the upper 8 bits `was & 0xff000000u`, and `trim_open()` (`view/trim.c:43-65`) validates all DT properties, `FRACTION_ON`, `M`-invariance (`own` within `[span, 1 - span]`), and `±200 ppm` current-rate sanity.
  - **Slew rate:** `pace_clock()` (`view/pace.h:164-167`) limits movement to `PACE_STEP = 1.0 ppm` per refresh.
  - **Restoration on every way out:**
    - Normal exit / `SIGINT` / `SIGTERM` / `SIGHUP` / `VIEW_RESTART` / error (`view/view.c:1172-1192`): joins `pacer` thread (`view.c:1181-1184`) before calling `trim_close()` (`view.c:1187`), preventing concurrent `trim_set()` races.
    - `pace_now()` failure (`view/view.c:127, 130`): resets `G.p.trim = G.p.clock = 0` and calls `trim_set(0)`.
    - Pacer give-up (`view/pace.h:247`): sets `p->trim = 0` so `pacer` slews clock back to `0`.
    - Child crash / hang / `SIGKILL` / return to digital (`view/service.c:169, 175, 292, 330`): calls `clock_back()` -> `trim_back()` -> `trim_open()` + `trim_close()` (`trim_set(0)`).

### 4. Analysis of `radio_0.3.4-hold_flight.log` (17:12 session) and "latency felt worse"
Compared the `0.3.4-hold` flight (`radio_0.3.4-hold_flight.log:3185-3233`, 17:12:08) against the `0.3.4` flight in the same log (`radio_0.3.4-hold_flight.log:2931-2979`, 16:29:26):

- **Did `0.3.4-hold` fall back to `whole fields`?**
  - **No.** Neither `, whole fields` nor `field ... ms` appears after `t=150`; row-chasing (`chase == 1`) stayed active for the entire flight (`t=160..480`).
- **Panel timings (`3388x1170` vs `3228x1228` vs `3109x1275`):**
  - `3388x1170` (`t=220..410`) has `pace_row = 3388 / 237.6 = 14.259 µs/row`, giving `15400 µs` for 1080 rows vs NTSC active `15253 µs` (`+0.15 ms` difference — very tight top-to-bottom tracking, reflected in `panel 3.5 ms (max 3.6)`).
  - By comparison, `3109x1275` (`t=160..210`) takes `14132 µs` (`-1.12 ms`), and `0.3.4`'s `3228x1228` takes `14673 µs` (`-0.58 ms`).
  - During the main steady flight (`t=260..410`, 160 s), `0.3.4-hold` had `synced=100%`, `noise=0.0%`, `missed=0.0%`, `panel 3.5–4.0 ms (max 3.6–4.2)`, `ahead 1.1–2.0 ms`, `drift 3.3–3.6 ppm` — **1.0 to 2.1 ms lower** than the `0.3.4` flight's `panel 4.4–6.1 ms (max 4.8–6.5)`, `ahead 2.1–4.0 ms`. So panel timing does **not** explain worse felt latency.
- **Signal drops at `t=190..250` and two `panel set` with `warm 0.0 ppm`:**
  - Between `t=190` and `t=250` (lines 3204–3210), there were two multi-second signal drops (`t=200–210`: `synced=2%..33%`, `panel 8.5–10.8 ms (max 24.6)`, `missed 6.3–7.3%`; `t=230–240`: `synced=46%..31%`, `panel 5.8–9.5 ms (max 19.5)`, `missed 5.4–7.5%`). Each missed row is delayed by a full 16.7 ms refresh.
  - After each drop exceeded `GONE_AFTER` (3 s) and video returned, `pace_new()` + re-sync triggered `panel set 3388x1170 from the rate` twice (`t=220` with 2 tries, `t=250` with 1 try, ~10 ms blanking stop per try), with `warm 0.0 ppm` because the camera had already warmed up (non-positive slope in `rate_now()`). The `0.3.4` flight had zero drops (`synced=96–100%`, `missed=0.0%`). These drops/re-syncs could make the early part of the flight feel rough, though not the clean `t=260..410` segment.
- **Could holding lines itself (`TZ_HOLD_NOISY_LINES=1`) make a pilot feel more delay?**
  - **Yes — this is the most plausible explanation for feeling more delay during normal flight.**
  - In `mods/analog/view/picture.c:678-688`, every line flagged torn (plus the immediately following line via `after = m->burst`) is replaced with `m->y[k][l]` from the **previous frame of the same field parity** (**33.4 ms older** on NTSC / **40 ms** on PAL) for up to `HOLD_MAX = 2` frames (**up to 66.7 ms older** on NTSC / **80 ms** on PAL).
  - That **33–67 ms** visual staleness is **15×–30× larger** than the 1–2 ms panel latency difference. During weak-signal dips (`t=260..360` had `signal_db` down to `-70..-82 dB` with 14–59% of looks under `-75 dB`) or bright/high-deviation scene transitions, `TZ_HOLD_NOISY_LINES=1` freezes affected bands to 1–2 frames ago instead of showing live noisy pixels at the current frame's geometry, which can feel noticeably "sticky" or delayed on fast roll/pitch inputs.
- **Would clock follow (`TZ_CLOCK_FOLLOW=1`) change that?**
  - **No, not the held-line lag.** Clock follow keeps `ahead` flat near `1.0 ms` (`panel` flat near `3.2–3.5 ms` instead of creeping to `4.0 ms` or `6.1 ms`, saving ~0.5–3 ms depending on initial `off` and flight length), but it cannot reduce the 33.4–66.7 ms frame-old staleness of held lines or signal-drop spikes. Flying `0.3.4-holdclock` is still valuable as a controlled test: with panel drift eliminated, any remaining felt delay isolates `TZ_HOLD_NOISY_LINES=1` itself.

### 5. Metadata (`mod.json`, `README.md`)
- `mods/analog/mod.json:6, 28-29, 78-83`: `"version": "0.3.4-holdclock"` (valid pre-release SemVer), `capabilities` accurately discloses the `±100 ppm` `/dev/mem` PLL clock follow for this test build, and `analog_view.cflags` contains both flags.
- `mods/analog/README.md:208, 289-309`: accurately describes `0.3.4-holdclock`, `0.3.4-hold` (with the Phase 9 MINOR-1 fix applied), and the PLL safety model; two very small wording nits noted below.

### 6. C Test Results (w64devkit `gcc`, compiled in scratch dir outside repo)

| Test | Flags | Compile (`-Wall -Wextra -std=gnu11`) | Result |
| :--- | :--- | :--- | :--- |
| `pace_test.c` | `-O3` | 0 warnings | `ok` (exit 0) — NTSC/PAL & window clock-follow locked at 999–1001 µs ahead |
| `torn_test.c` | `-O3` (flag `0`) | 0 warnings | `ok` (exit 0) |
| `torn_test.c` | `-O3 -DTZ_HOLD_NOISY_LINES=1` | 0 warnings | `FAIL` (exit 1, 20 failures — expected, matches Phase 9) |
| `picture_test.c` | `-O3` | 0 warnings | `ok` (exit 0) |
| `sync_test.c` | `-O2` (flag `0`) | 0 warnings | `sync: ok` (exit 0) |
| `sync_test.c` | `-O2 -DTZ_HOLD_NOISY_LINES=1` | 0 warnings | `sync: ok` (exit 0) |
| `video_test.c` | `-O3` | 0 warnings | `video: ok` (exit 0) |
| `headband_test.c` | `-O3` | 0 warnings | `headband: ok` (exit 0) |

**NOT RUN:**
- ARM/aarch64 cross-compilation (`./tg dev build --only=analog`) and binary symbol/string inspection of the built bundle.
- TypeScript/Node test suite (`npx tsx --test mods/analog/test/*.test.ts`).
- `iqreplay.c` against recorded flight IQ.
- On-goggles RAM push and flight test.

---

## Findings

### MINOR-1 — `mods/analog/mod.json:8, 19` (origin: `this change` / inherited from `0.3.4`)
`"version"` is pre-release SemVer (`"0.3.4-holdclock"`), while `"maturity"` remains `"stable"` and `"description"` still states `"Stable: Goggles 3, firmware 01.00.1600 only."` (same as Phase 8 `0.3.4-clock` and Phase 9 `0.3.4-hold`).
**Fix:** Acceptable for a detached RAM-only test branch; ensure `0.3.4-holdclock` is never published to the stable/permanent install channel without updating maturity/description.

### MINOR-2 — `mods/analog/README.md:289, 294` (origin: `this change`)
Line 289 (the `0.3.4` bullet) still reads *"This build is made without `TZ_CLOCK_FOLLOW`"*, which is slightly ambiguous on the `0.3.4-holdclock` branch, and line 294 says *"the bullets after the next"* (plural) when only one bullet (`The panel's clock gets its rate back.`) describes clock follow after the `0.3.4-hold` bullet.
**Fix:** Optional wording cleanup if this text is carried forward: change *"This build"* on line 289 to *"0.3.4"* and *"the bullets after the next"* on line 294 to *"the bullet after the next"*.

### NOTE-1 — `mods/analog/view/picture.c:678-688` (origin: `old fork` / `upstream`)
When `TZ_HOLD_NOISY_LINES=1` triggers line holding on weak signal or bright/high-deviation regions, held lines show 1–2 frame old video (**33.4–66.7 ms** on NTSC, **40–80 ms** on PAL), which can make the pilot perceive more latency than `0.3.4` even when `radio.log`'s `panel` latency is lower. Clock follow (`TZ_CLOCK_FOLLOW=1`) flattens panel latency (~1 ms ahead) but will not eliminate held-line staleness. If `0.3.4-holdclock` still feels laggy despite flat `panel` latency, consider testing `HOLD_MAX = 1` or tuning `BLANK_STEP` rather than keeping full `HOLD_MAX = 2` on blanking-clean lines.

### NOTE-2 — `mods/analog/view/view.c:254-276` (origin: `upstream`)
In `scaler()`, `field_calm()` runs before `pace_rows()` timestamps `now_us()`. Held lines execute `memcpy` instead of `calm()`, making `field_calm()` slightly faster (tens of µs per field) and slightly increasing `ahead` margin. This interaction is benign and cannot trigger late rows or clock-follow instability. No fix needed.

### NOTE-3 — `mods/analog/view/trim.c:36-86` & `mods/analog/view/service.c:156-176, 292, 330` (origin: `upstream` / `this change`)
All Phase 8 PLL bounds (`±100 ppm`, DT validation, `M`-invariance, `1 ppm/refresh` slew) and clock-restoration paths (`trim_close()` after `pacer` join, `trim_set(0)` on `pace_now` failure, `clock_back()` on crash/SIGKILL/exit) are unchanged from `0.3.4-clock` (`5181eeca`). No fix needed.

---

PASS
