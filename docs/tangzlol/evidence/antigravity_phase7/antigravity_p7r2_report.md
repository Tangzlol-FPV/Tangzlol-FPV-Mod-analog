# Antigravity Review, Round 2 — Tangzlol-FPV Mod Analog (Port of Upstream v0.6.0)

- **Reviewed tree:** `C:\Users\thani\tzmod-review\p7r2-ag\repo` at detached HEAD `513e6763` (clean working tree; fixes since port `887eb125`: `bfeccf41` and `513e6763`)
- **Comparison baselines:** `64282ba5` (fork 0.3.3), `upstream/b2267d5` (merge base), `upstream/v0.6.0` (`11d6449`)
- **Scope:** Read-only audit + standalone C test execution via w64devkit gcc into an external scratch directory. No repository edits, installs, ADB, USB, or deploy actions.

---

## 1. Round 1 Findings Audit (Both Reports)

### Codex Round 1 (`887eb125`, HOLD — 3 MAJOR, 6 MINOR, 2 NOTE)

| ID | Round 1 Severity | Status | Verification |
|---|---|---|---|
| Codex MAJOR-1 | MAJOR | **FIXED** (`bfeccf41`) | `mods/analog/entry.c`, `mods/analog/test/entry_test.c`, and `mods/analog/test/channels.test.ts` are now byte-for-byte identical (after LF normalization) to `upstream/v0.6.0`. `TO_SEARCH_FROM_R5` is declared at `test/channels.test.ts:154`. Linux execution of `channels.test.ts` remains **NOT RUN** on Windows. |
| Codex MAJOR-2 | MAJOR | **DEFERRED** | `lock=0` row-chasing continues in noise (`view/view.c:230,257,285,409`). Matches upstream v0.6.0 intentionally. Detailed analysis in Section 2(a). |
| Codex MAJOR-3 | MAJOR | **DEFERRED** | `pace_now` / `due` / `h1` format-change race (`view/view.c:97,120,133,318`, `view/pace.h:174`). Matches upstream v0.6.0. Detailed analysis and smallest fix in Section 2(b). |
| Codex MINOR-1 | MINOR | **STILL OPEN** | `bfeccf41` shortened `"Live Spectrum unavailable"` (`th.txt:663-664`, which is a header note at `channels.c:1041,1310`) instead of `"Sweep error"` (`th.txt:747-748`, which is the failed status card title at `channels.c:513,516`). See **MINOR-1** below. |
| Codex MINOR-2 | MINOR | **MOSTLY FIXED** (`bfeccf41`) | `mod.json:28` and `README.md:208,289-292` now accurately state that this build (`TZ_CLOCK_FOLLOW=0`) changes blanking only and does not touch the panel's pixel clock. `README.md:10` still carries upstream's `"Status: stable ... Tested with one NTSC transmitter, on the bench and in flight"` (tracked under **NOTE-1** for Step D). |
| Codex MINOR-3 | MINOR | **FIXED** (`bfeccf41`, `513e6763`) | `README.md:16-17,74`, `mod.json:209-214`, and `entry.c:133,142` now all agree: `search_on_open` is off by default and first entry opens the Matrix directly without a forced scan. |
| Codex MINOR-4 | MINOR | **FIXED** (`bfeccf41`) | `mod.json:13,16` link the upstream credits and this fork's source repo; `README.md:404-409` credits `kalabayevaltair` and cites upstream `v0.6.0 (11d6449)`. |
| Codex MINOR-5 | MINOR | **DEFERRED** | Shared `LATER_FLIGHT` slot between `cleaner` (`gain_follow`, `view.c:659`) and `main` (`view.c:1007`, `later.h:80`). Inherited from upstream v0.6.0. See **MINOR-2** below. |
| Codex MINOR-6 | MINOR | **DEFERRED** | Restart delta baseline (`view.c:849,910`) and fallback latency denominator (`view.c:285,888`). Inherited from upstream / old fork. See **MINOR-3** below. |
| Codex NOTE-1 | NOTE | **FIXED** (`bfeccf41`) | `docs/tangzlol/DEV_PLAN_0.6.0.md:61` updated from 0.4 ms to 0.6 ms (`PACE_LATER_FIRST`). |
| Codex NOTE-2 | NOTE | **DEFERRED / NOT RUN** | Bundle size exceeds the 3 MiB warning (`host/cli/src/build.ts:21,383`; developer-reported 3126 KB). Independent build **NOT RUN**. |

### Antigravity Round 1 (`bfeccf41`, CONDITIONAL PASS — 1 MAJOR, 3 MINOR, 2 NOTE)

| ID | Round 1 Severity | Status | Verification |
|---|---|---|---|
| AG MAJOR-1 | MAJOR | **FIXED** (`513e6763`) | `channels.c:369` changed `"live"` to `"Live"` (Thai `"สด"`). Exact widths verified against `small.tgf` (Section 3). Complete and clean. |
| AG MINOR-1 | MINOR | **FIXED** (`513e6763`) | `README.md:16-17` updated to match v0.6.0 first-entry Matrix behavior. |
| AG MINOR-2 | MINOR | **FIXED** (`513e6763`) | `"highlights cleanest"` -> `"เน้นช่อง|ที่สะอาดสุด"` added in `th.txt:639-640` and regenerated in `lang_th.h:223`; `gen_lang.py --check` exits 0. |
| AG MINOR-3 | MINOR | **DEFERRED** | Overlaps Codex MAJOR-3 (`pace_now` race) and Codex MINOR-5 (`LATER_FLIGHT` shared slot). |
| AG NOTE-1 | NOTE | **DEFERRED** | `mod.json:8,19` and `README.md:10` still say `stable` (planned for Step D beta decision). |
| AG NOTE-2 | NOTE | **FIXED** (`513e6763`) | `test/pace_test.c:196` now asserts `!pace_again(700, 1, 1, 1) && !pace_again(2400, 1, 1, 1)`; compiled and passed. |

---

## 2. Analysis of Codex's Two Deferred MAJORs

### 2(a). `lock=0`: rows keep being written into the shown buffer in noise (`mods/analog/view/view.c:230,257,285,409`)

- **Is it real?** Yes. In fork 0.3.3 (`64282ba5`), `g_follow` dropped to `0` after 30 consecutive bad fields (`g_bad >= 30`), switching `scaler()` from front-buffer row-chasing (`screen_front()` + `screen_rows()`) to whole-field pushing (`screen_get()` + `screen_push()`), and resumed chasing after 10 clear fields. In `513e6763`, `g_follow` was replaced by `g_learn`, which only gates `pace_end(&G.p)` and clearing `G.p.n`, while `follow = G.on && !G.p.off` and `chase = follow && G.p.set && (f->h == 288) == (pace_period(&G.p) > 18000)` stay active during noise.
- **Same in upstream v0.6.0?** **Yes, 100% identical** (`upstream/v0.6.0/view/view.c:185-188,222-226,249-258,270-276,401` and `README.md:208`). This is an explicit upstream design change documented at `view.c:193-195`.
- **Could it harm a flight?**
  - *Crash or freeze:* **No.** `screen_front()` returns the last pushed buffer (`S.last`, initialized by `show_black()`, with fallback to `screen_get()` if NULL).
  - *Wrong timing kept:* **No.** `learn` goes to `0` after 30 bad fields, and `pace_end(&G.p)` is gated by `if (learn && state == SHOW && P.clear[i])`, so noise never feeds drift fitting or pacing decisions. After 3 s of total loss (`GONE_AFTER = 180`), `pace_new(&G.p)` resets counters while keeping `G.p.set = 1` and `before = ahead` so a returning signal is re-checked against `PACE_MOVED` / `PACE_NEAR`.
  - *Visual / flight effect:* Pure static/snow may tear while chasing in deep noise, and `G.tears` / `G.sum` telemetry continues accumulating during noise. However, keeping `chase=1` avoids a +16.7 ms latency jump and buffer-mode toggle right at the edge of range when `g_bad` hovers around 30.
- **Acceptable to defer for beta?** **Yes.** Keeping upstream's intentional design until a test flight is appropriate and low-risk.

### 2(b). Format change clearing `due` / zeroing `h1` between pacer's check and snapshot or during `pace_now()` (`mods/analog/view/view.c:97,120,133,318`, `mods/analog/view/pace.h:174`)

- **Is it real?** **Yes, 100% real** with two concrete failure interleavings:
  1. **Window A (narrow, between `view.c:135` and `view.c:97`):** `pacer` sees `on=1, due=1` and unlocks `G.mu`. Before `pace_now()` locks `G.mu`, `camera_rate()` (`view.c:318-323`, on a PAL/NTSC flip) calls `pace_new(&G.p)` (`field=0, due=0`) and `G.p.set=0`, then `scaler` calls `pace_begin(&G.p)` (`pace.h:173-174`), which sees `set==0 && n==0 && due==0 && field==0` and sets **`G.p.h1 = 0`**. `pace_now()` then snapshots `h = 0, T = 0.0` and calls **`screen_stop(0, v)`** (`view.c:107`), passing `w[T_H] = 0` to `duss_hal_display_timing_detail_set` (`screen.c:202,204`) and dividing by `T = 0.0` (`ceil((soon - at) / 0.0) * 0.0` -> `NaN`).
  2. **Window B (wide, ~120–700 ms during `view.c:103-118`):** `pace_now()` snapshots valid `h, v`, unlocks `G.mu`, and executes `screen_stop`/`usleep`/`screen_start`/`screen_vsync` (`ok = 1`). During that window, `camera_rate()` sees `pal != K.pal` -> `pace_new(&G.p); G.p.set = 0;`, and `scaler` calls `pace_begin(&G.p)` -> **`G.p.h1 = 0`**. When `pace_now()` finishes with `ok = 1`, it locks `G.mu` and calls `pace_set(&G.p)` (`view.c:120`, `pace.h:251-258`), which copies **`G.p.h = G.p.h1` (= `0`)** and sets **`G.p.set = 1`** with `G.on = 1`. On subsequent fields, `pace_period(&G.p)` is `0.0`: `pace_wait()`/`pace_vsync()` produce `NaN`, `p->ahead` becomes `NaN`, `p->bad` never increments (because `NaN < PACE_LATE` and `NaN > PACE_FAR` are both false), and on NTSC (`f->h == 240`), `(f->h == 288) == (0.0 > 18000)` is **true**, leaving `chase = 1` with a permanently poisoned pacer until another format flip or 3 s blackout.
- **Same in upstream v0.6.0?** **Yes, 100% identical** (`upstream/v0.6.0/view/view.c:88-129,221-227,310-316`, `upstream/v0.6.0/view/pace.h:167-171,220-226`).
- **Could it harm a flight?**
  - On a steady single-camera flight (constant NTSC or constant PAL), `pal != K.pal` does not fire once locked, and `g_bad == GONE_AFTER` (3 s) cannot be reached from `0` during a single `pace_now()` (~0.12–0.9 s). So probability during normal single-camera flight is low.
  - However, if a pilot switches between a PAL and NTSC VTX (or severe noise causes the demodulator to flip `D.out_h` 240 <-> 288) during `pace_now()`, Window A can pass `T_H = 0` to DJI's display HAL (which `screen.c:209-212` notes can stall the panel and crash the media service/kernel), and Window B leaves the pacer stuck with `G.p.h = 0` / `NaN` period and torn chasing.
- **Acceptable to defer for beta?** Conditionally acceptable for a **single-standard beta bench/flight test**, but **not recommended to leave unfixed for stable** because the fix is tiny (~10 lines) and eliminates a potential `T_H = 0` HAL call and `NaN` pacer lockup.
- **Smallest fix:**
  1. Add `unsigned gen;` to `G` (`view.c:83-90`). Increment `G.gen++` under `G.mu` in `camera_rate()` (`view.c:321`) and `field_end()` (`view.c:401`) alongside `pace_new(&G.p)`.
  2. In `pace_now()` (`view.c:97-102`), under `G.mu`:
     ```c
     if (!G.on || !G.p.due || G.p.h1 <= 0 || G.p.v1 <= 0) { pthread_mutex_unlock(&G.mu); return; }
     const unsigned gen = G.gen;
     ```
  3. In `pace_now()` (`view.c:119-124`), under `G.mu`:
     ```c
     if (G.gen == gen) { G.p.h1 = h; G.p.v1 = v; pace_set(&G.p); }
     else { G.p.h = h; G.p.v = v; G.p.vsync = 0; }
     G.on = ok; G.sets += (unsigned)tries;
     ```
     (If `G.gen != gen`, `G.p.set` stays `0` so the new format re-measures cleanly while `G.p.h`/`G.p.v` still accurately reflect the hardware's current timing.)

---

## 3. Regression Check on Fixes (`bfeccf41`, `513e6763`) & Clock Safety

1. **`channels.c:369` `"Live"` chip (English & Thai font widths, other `"live"` matches):**
   - Exact glyph-advance widths measured from committed `device/lib/ui/font/small.tgf`:
     - `"Live"` = **46 px** (fits 62 px pill with 8 px margin each side).
     - `"สด"` = **27 px** (fits 62 px pill with 17–18 px margin each side).
     - `"last"` = **40 px**; `"ล่าสุด"` = **49 px** (both fit 62 px pill cleanly).
     - (Previous `"live"` -> `"มีผลทันที"` was **84 px**, overflowing by 22 px.)
   - Grep across `mods/analog/` confirms no other UI code or test matches on `"live"` for the Matrix chip (`test/service_test.c:78` checks CLI argv `"live"`, unrelated; `channels.c:756` and `entry.c:179` already used `"Live"`).
   - `channels.c` differs from `upstream/v0.6.0/channels.c` **only** on line 369.
2. **New Thai entries & generated `lang_th.h`:**
   - `python device/lib/ui/lang/gen_lang.py --check` exits **0** (`lang_th.h` matches `th.txt`).
   - `"highlights cleanest"` -> `"เน้นช่อง|ที่สะอาดสุด"` (`th.txt:639-640`, `lang_th.h:223`): total width of `"กวาดความถี่ต่อเนื่อง  ·  เน้นช่องที่สะอาดสุด"` in `small.tgf` is **389 px** (vs 574 px in English — fits easily).
   - `"Live Spectrum unavailable"` -> `"Live ใช้ไม่ได้"` (`th.txt:663-664`, `lang_th.h:78`): **163 px** in `strong.tgf` (vs 426 px in English). Valid, though as noted in **MINOR-1** it did not fix the `"Sweep error"` card overlap.
3. **Three files equal to upstream v0.6.0 (`entry.c`, `test/entry_test.c`, `test/channels.test.ts`) vs fork code:**
   - Verified byte-for-byte equal (after LF normalization) to `upstream/v0.6.0`, as is `aircraft_switch.c`.
   - `aircraft_switch.c` only writes `analog-enter` and `menu.cmd`; `entry.c` consumes them cleanly and opens the Matrix (`E_LIST`) on first entry without a forced scan.
   - `quickbar.c:249` still launches `channels --entry-search`, which `channels.c:1084` still handles and `test/channels.test.ts:210-221` still tests. No breakage against fork code.
4. **`README.md` & `mod.json` wording vs build:**
   - `mod.json:28` and `README.md:208,289-292` accurately describe the timing-only (`TZ_CLOCK_FOLLOW=0`) default build.
   - `mod.json:209-215` and `README.md:16-17,74` accurately describe `search_on_open` off by default.
   - `mod.json:8,19` and `README.md:10` still say `stable` (tracked in **NOTE-1** for Step D).
5. **No PLL / clock write reachable in default build (`view/trim.c`, `TZ_CLOCK_FOLLOW`):**
   - **VERIFIED.** `mods/analog/view/trim.c:36-41` defaults `TZ_CLOCK_FOLLOW` to `0` and returns `-1` at the first line of `trim_open()` before any device-tree read or `/dev/mem` `open()`/`mmap()`.
   - `mods/analog/mod.json:77-80` sets only `-O3 -DCVBS_OUT_YUV`; repo-wide `git grep TZ_CLOCK_FOLLOW` confirms nothing enables `TZ_CLOCK_FOLLOW=1`.
   - `T.reg` stays `NULL`, so `trim_set()` (`trim.c:72`) and `trim_close()` (`trim.c:80`) are no-ops, and `trim_back()` (`trim.c:86`) returns `-1` without touching hardware. No other file in `mods/analog/` opens `/dev/mem`.

---

## 4. Remaining & Open Findings

| Severity | Location | Origin | Finding & Fix |
|---|---|---|---|
| **MAJOR** (deferred) | `mods/analog/view/view.c:97,120,133,318`, `mods/analog/view/pace.h:174` | upstream | **Format-change race in `pace_now()` (Codex MAJOR-3).** A PAL/NTSC switch during `pace_now()` clears `due` and lets `pace_begin()` zero `G.p.h1`, risking `screen_stop(0, v)` (Window A) or committing `G.p.h = 0, G.p.set = 1` with `NaN` period (Window B). Acceptable for single-standard beta flight testing only; apply the ~10-line `G.gen` + `h1 > 0` guard in Section 2(b) before stable. |
| **MINOR** (still open) | `mods/analog/channels.c:505-527`, `device/lib/ui/lang/th.txt:747-748` | upstream (EN) + this port (TH) | **Live Spectrum failed-state card overlap (Codex MINOR-1, missed by `bfeccf41`).** In the 350 px status card, `"BACK to stop"` / `"BACK เพื่อหยุด"` starts at x=188 (`small.tgf`, 150 px wide), while `"Sweep error"` (`body.tgf`) ends at x=229 (41 px overlap) and Thai `"กวาดความถี่ผิดพลาด"` ends at x=298 (**110 px overlap**). `bfeccf41` shortened `"Live Spectrum unavailable"` instead. **Fix:** Shorten `th.txt:748` to `"ผิดพลาด"` (ends at x=154, 34 px gap) and regenerate `lang_th.h`; optionally clip/fit `st_title` in `channels.c:516` to fix English too. |
| **MINOR** (deferred) | `mods/analog/view/view.c:659,1007`, `mods/analog/view/later.h:80` | upstream | **Shared `LATER_FLIGHT` slot race (Codex MINOR-5 / AG MINOR-3).** `cleaner` (`gain_follow`) and `main` both write `LATER_FLIGHT` without a mutex. **Fix:** Give `gain_follow` its own `later` slot or atomic flag flushed by `main`. |
| **MINOR** (deferred) | `mods/analog/view/view.c:285,849,888,910` | upstream / old fork | **Restart and fallback latency accounting (Codex MINOR-6).** Event check advances the 10 s restart baseline; `g_out.lat_sum` counts whole-field pushes while `g_out.shown` also counts chased fields. **Fix:** Separate restart snapshots and keep a whole-field counter alongside `lat_sum`. |
| **NOTE** (deferred) | `mods/analog/mod.json:8,19`, `mods/analog/README.md:10` | upstream | **`maturity: "stable"` vs beta release plan (AG NOTE-1).** Update to beta/test wording before publishing Step D if released prior to full flight sign-off. |
| **NOTE** (deferred) | `host/cli/src/build.ts:21,383` | old fork / this port | **Bundle size > 3 MiB warning (Codex NOTE-2).** Developer reported 3126 KB; verify clean build size breakdown before release (**NOT RUN**). |

---

## 5. Independent Test Results (Windows, w64devkit GCC 16.2.0)

All binaries were compiled into an external scratch directory outside `repo/` (`-O2 -std=gnu11 -w ... -lm`).

### Passed (18 C tests + 1 tool build + 1 generator check)
- **PASS (18 C tests):** `antenna_test`, `burst_gain_test`, `colour_test`, `cp_mrc4_test`, `despike_test`, `fastgain_test`, `gain_test`, `headband_test`, `iqlp_test` (+ `iqlp.c`, `mrc4.c`), `iqrec_test` (with scratch `<dir>`), `mrc4_test` (+ `mrc4.c`), `offset_test`, `pace_test` (including new `lock=1, first=1` assertions), `pair_test` (+ `pair.c`), `picture_test`, `sync_test`, `torn_test`, `video_test`.
- **BUILD PASS:** `iqreplay.c` (+ `iqlp.c`, `offset.c`, `-O3 -std=gnu11`).
- **PASS:** `python device/lib/ui/lang/gen_lang.py --check` (exit 0).

### NOT RUN
- **POSIX-only C tests (10):** `aircraft_switch_test.c`, `capture_test.c`, `clip_poll_test.c`, `entry_test.c`, `gfsk_test.c`, `hud_test.c`, `later_test.c`, `movtime_test.c`, `service_test.c`, `spectrum_test.c` — **NOT RUN** (require Linux/POSIX headers).
- **`settings_test.c`:** **NOT RUN** (hardcodes POSIX `/tmp/tg-settings-XXXXXX`).
- **TypeScript / Linux suites (`channels.test.ts`, `spectrum.test.ts`, `lang.test.ts`, `iqrec.test.ts`), `./tg dev build` (NDK bundle & size check), and on-goggles bench/flight validation:** **NOT RUN**.

---

CONDITIONAL PASS
