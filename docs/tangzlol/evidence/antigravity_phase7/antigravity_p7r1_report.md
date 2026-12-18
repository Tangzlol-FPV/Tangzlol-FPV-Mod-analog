# Independent Code Review: Tangzlol-FPV Mod analog — Port of Upstream v0.6.0 (`64282ba5..bfeccf41`)

- **Reviewed tree:** `C:\Users\thani\tzmod-review\p7r1-ag\repo` at detached HEAD `bfeccf41` (commits `887eb125`, `0e3af9de`, `bfeccf41`)
- **Comparison baselines:** `64282ba5` (fork 0.3.3), `upstream\b2267d5` (merge base), `upstream\v0.6.0` (`11d6449`)
- **Mode:** Read-only audit + standalone C test execution via w64devkit gcc into an external scratch directory.

---

## Summary of Checklist Results

1. **Pacer merge (`view/pace.h`, `view/view.c`, `test/pace_test.c`) — CLEAN.**
   - **`lock == 0` (this build):** Exact behavioural parity with fork 0.3.3. `pace_follow()` returns immediately; `p->trim` and `p->clock` remain `0.0` everywhere (`pace_period` divides by `1 + 0`, `pacer` never sees `clock != G.p.clock`); `pace_timing()` uses `p->trim_px` when `> 0` else `p->field * PACE_PIXELS * (1 + p->skew) * (1 + p->warm + PACE_SLOWER)` with the single `ceil(want / i)` pass and `ppm * 150 + rows / 2` cost; `pace_end()` records good looks via `pace_drift_fit()` and computes `p->trim_px = pace_trim_px(p)` on re-set; `pace_new()` and `pace_set()` clear `trim_px` and drift accumulators; `pace_again(missed, tries, 0, initial)` uses `PACE_LATER_FIRST` (600 us) on the first setting (`G.p.sets == 0 && G.p.looks < PACE_FIRST`) and `PACE_LATER` (900 us) thereafter.
   - **`lock == 1` (upstream clock follow):** Exact behavioural parity with upstream v0.6.0. `pace_timing()` ignores `trim_px` (`!p->lock && ...` is false) and uses the 2-candidate `floor(want / i)` loop with `PACE_FIT`; `pace_end()` skips `pace_drift_fit()` and `pace_trim_px()`; `pace_drift(&G.p, &drift)` in `flight_report()` returns `0` (`fn == 0`) so no `drift` text is logged; `G.set_trim` is set to `2` (`"clock follows"`); in `pace_again()`, `(tries < 2 && !lock)` is `0`, so the right branch reduces to `missed > PACE_LATEST` (2500 us) because `PACE_LATER_FIRST` (600) `< PACE_LATER` (900) `< PACE_LATEST` (2500) — `first` cannot interfere when `lock == 1`.
2. **No clock/PLL writes in this build — VERIFIED.**
   - `view/trim.c:36-41`: `TZ_CLOCK_FOLLOW` defaults to `0`, and `trim_open()` returns `-1` before touching `/proc/device-tree` or `/dev/mem`. No build config or flag defines `TZ_CLOCK_FOLLOW=1`.
   - `T.reg` stays `NULL`, making `trim_set()` (`trim.c:72`) and `trim_close()` (`trim.c:80`) immediate no-ops.
   - `trim_back()` (`trim.c:86`) calls `trim_open()`, gets `-1`, skips `trim_close()`, and returns `-1`; `service.c:157` only logs an error on `-2`.
   - `view.c:1084` sets `G.p.lock = g_chase && trim_open() == 0` -> `0`.
   - Grep across `mods/analog/` confirms no other file opens `/dev/mem` or maps PLL registers.
3. **Upstream parity & fork code preservation — VERIFIED.**
   - Automated three-way byte comparison (LF-normalised) of `64282ba5:mods/analog`, `bfeccf41:mods/analog`, `upstream\b2267d5`, and `upstream\v0.6.0`:
     - All files unchanged by the fork vs `b2267d5` are byte-for-byte identical to `upstream\v0.6.0`.
     - All 4 fork-only files (`view/iqrec.h`, `test/iqrec_test.c`, `test/iqrec.test.ts`, `test/iqreplay.c`) are byte-for-byte intact.
     - The 4 files replaced with upstream v0.6.0 (`channels.c`, `entry.c`, `test/entry_test.c`, `test/channels.test.ts`) had zero commits by `Tangzlol_FPV` in `64282ba5` (confirmed via `git log`); they were older upstream copies, so nothing of the fork's own code was lost.
     - Only the expected 6 files differ from `upstream\v0.6.0`: `view/pace.h`, `view/view.c`, `view/trim.c`, `test/pace_test.c`, `mod.json`, `README.md`.
4. **`view/view.c` merge — CLEAN.**
   - `flight_log` forward declaration (`view.c:643`) and definition (`view.c:815`) both return `int`, returning `later_to(LATER_FLIGHT, path, line, 1)`. All callers checked; `rec_say` (`view.c:937`) and `rec_end` (`view.c:1007`) properly wait/retry on its return value.
   - Buffer sizes: `later.h:24` has `text[640]`, `flight_log` has `line[640]` with safe truncation (`vsnprintf(line + n, sizeof line - n - 1, ...)` leaves room for `'\n'` and `'\0'`). `share[160]` (~118 max), `lat[128]` (~88 max), `set[96]` (~83 max), and the combined `radio.log` line (~536 max including timestamp) all fit within `640` bytes.
   - Recorder (`replay` payload length via `iqrec_payload`, `iqrec_frame`, `rec_begin`/`rec_asked`/`rec_end`) is cleanly integrated.
5. **Thai entries (`device/lib/ui/lang/th.txt`, `device/lib/ui/lang_th.h`) — 1 MAJOR + 1 MINOR.**
   - `gen_lang.py --check` exits `0` (`lang_th.h` matches `th.txt`; no duplicate keys; `%d`/`%s` count and order match; `|` only in Thai).
   - **Collision found (MAJOR-1 below):** `channels.c:369` draws `"live"` inside a 62 px chip, which matches the existing Settings entry `"live" -> "มีผลทันที"` (`th.txt:253`).
   - **Untranslated detail part (MINOR-2 below):** `"highlights cleanest"` in `channels.c:807`.
6. **Licence and credit — VERIFIED.**
   - `LICENSE` (AGPL-3.0-or-later), `mod.json` (`"license": "AGPL-3.0-or-later"`), and SPDX headers on new files are intact.
   - `NOTICE` preserves `tinkerglass`, `toolya` (AGPL 7(b)), and `natartos` attributions and identifies the fork.
   - `THIRD-PARTY-NOTICES:480-505` (OpenDJI MIT, Copyright (c) 2026 LAP87) and `mods/analog/view/LICENSE.OpenDJI` still cover the radio hook/loader/decoder code.
   - `mod.json` and `mods/analog/README.md` credit all upstream authors (including `kalabayevaltair` for Live Spectrum) and cite upstream `v0.6.0 (11d6449)`.
7. **C tests re-run — 18 PASS, 11 NOT RUN on Windows.** (Details below.)

---

## Findings

### MAJOR-1 — `"live"` chip in Matrix screen collides with Settings Thai entry `"มีผลทันที"` (wrong meaning & 62 px pill overflow)
- **Location:** `mods/analog/channels.c:369-372` and `device/lib/ui/lang/th.txt:252-254`
- **Origin:** Introduced by this merge (upstream `channels.c` added `"live"` to the Matrix quick-tune bar, colliding with the fork's existing `th.txt` entry).
- **What is wrong:**
  `channels.c:369` draws a status chip inside a fixed **62 × 30 px** accent pill:
  ```c
  const char *chip_txt = c->mode ? "live" : "last";
  tg_ui_rect(ui, PX + 16, ay + 16, 62, 30, 8, C_ACCENT);
  int cw0 = tg_ui_text_width(ui, TG_FONT_SMALL, chip_txt);
  tg_ui_text(ui, TG_FONT_SMALL, PX + 16 + (62 - cw0) / 2, ay + 13, chip_txt, C_ACCENT_INK);
  ```
  In `device/lib/ui/lang/th.txt:253-254`, `"live"` is already mapped to `"มีผลทันที"` (`# the chips beside a setting's name, and a viewer's`, meaning "takes effect immediately"). When analog is active (`c->mode != 0`), the Matrix quick-tune pill will display `"มีผลทันที"` instead of "on air / live", and because `"มีผลทันที"` is substantially wider than 62 px in `TG_FONT_SMALL`, `(62 - cw0) / 2` becomes negative and the text overflows both sides of the pill (risking overlap with the channel label at `PX + 92`).
- **Suggested fix:**
  Per `th.txt:8-10` ("A mod that means something else by the same word needs its own wording in English first"):
  - Option A (minimal, fits 62 px pill): In `mods/analog/channels.c:369`, change `"live"` to `"Live"` (which already maps to `"สด"` in `th.txt:672`, fitting comfortably inside 62 px).
  - Option B (keeps `channels.c` byte-for-byte upstream): Disambiguate the Settings live-setting chip string in `device/core/settings` instead (e.g. `"instant"` or `"live setting"`) and map `"live"` to `"สด"` in `th.txt`, then re-run `python3 device/lib/ui/lang/gen_lang.py`.

### MINOR-1 — `README.md` `Using it` item 1 still describes pre-0.6.0 forced scan on first entry
- **Location:** `mods/analog/README.md:16-17`
- **Origin:** Introduced by this merge (three-way merge kept old fork/0.3.3 paragraph).
- **What is wrong:**
  Lines 16-17 state: *"The first time it searches all channels (about 13 s with the radio's start) and shows the list, strongest first..."*. This contradicts `mods/analog/README.md:74`, `mods/analog/mod.json:209-214`, and `mods/analog/channels.c:24`, where `search_on_open` is off by default and first entry opens the Matrix directly without scanning.
- **Suggested fix:**
  Update lines 16-17 to match upstream v0.6.0:
  > 1. Middle button > **Status** > **Switch** > **ANALOG**. If a channel is remembered it tunes straight to it; on the first entry it opens the channel matrix right away (no forced scan) so you can pick any channel or press **Search**.

### MINOR-2 — Untranslated `"highlights cleanest"` fragment in Live Spectrum menu row
- **Location:** `mods/analog/channels.c:807` and `device/lib/ui/lang/th.txt`
- **Origin:** Introduced by this merge (new v0.6.0 string not added to `th.txt`).
- **What is wrong:**
  `channels.c:807` formats `live_detail` as `"%s  ·  highlights cleanest"`. `draw.c`'s middot splitter translates the first segment (`"Continuous frequency sweep"` -> `"กวาดความถี่ต่อเนื่อง"` or `"Stops the picture"` -> `"ภาพจะหยุด"`), leaving `"highlights cleanest"` in English.
- **Suggested fix:**
  Add `highlights cleanest` -> `ชี้ช่องว่างที่สุด` (or similar concise Thai) to `device/lib/ui/lang/th.txt` and regenerate `device/lib/ui/lang_th.h` with `gen_lang.py`.

### MINOR-3 — Pre-existing concurrency hazards in `view/view.c` (also in upstream v0.6.0)
- **Location:** `mods/analog/view/view.c:94-126` (`pace_now`) and `mods/analog/view/view.c:659` (`gain_follow` -> `flight_log`)
- **Origin:** Upstream v0.6.0 (not caused by this merge).
- **What is wrong:**
  1. `pace_now()` releases `G.mu` across `screen_stop`/`screen_start`, then calls `pace_set(&G.p)` unconditionally; if `pace_new(&G.p)` ran in the meantime (e.g. standard switch or signal loss), `pace_set()` re-marks `G.p.set = 1` with the old timing.
  2. `gain_follow()` calls `flight_log()` (`LATER_FLIGHT`) from the `cleaner` thread while `main` also writes `LATER_FLIGHT`; `later.h:18` assumes single-producer per slot without a mutex, so a concurrent call can race on `g_later.f[LATER_FLIGHT]`.
- **Suggested fix:** Track as upstream issues (no need to diverge from upstream in this port unless observed in flight).

### NOTE-1 — `maturity: "stable"` vs `DEV_PLAN_0.6.0.md` Step D
- **Location:** `mods/analog/mod.json:8,18`, `mods/analog/README.md:10`
- **Origin:** Carried over from upstream v0.6.0.
- **Note:** `docs/tangzlol/DEV_PLAN_0.6.0.md:100` plans to label the fork release as beta/test until flight feedback returns, whereas `mod.json` currently has `"maturity": "stable"` and `"Stable: ..."`. Reconcile before Step D publication.

### NOTE-2 — Missing `pace_again(..., lock=1, first=1)` assertion in `pace_test.c`
- **Location:** `mods/analog/test/pace_test.c:196`
- **Origin:** Introduced by this merge.
- **Note:** `pace_again` is algebraically unaffected by `first` when `lock == 1`, but `pace_test.c:196` only asserts `lock=1, first=0`. Adding `!pace_again(700, 1, 1, 1)` would guard that invariant against future edits.

---

## Independent Verification & C Test Results (Windows, w64devkit gcc)

All binaries were compiled into an external scratch directory outside the repo (`gcc -O2 -std=gnu11 -w ... -lm`).

### Passed (18 C tests + 1 tool build + 1 mutation test + 1 generator check)
| Test | Result | Notes |
|---|---|---|
| `antenna_test.c` | **PASS** | `ok` |
| `burst_gain_test.c` | **PASS** | exit 0 |
| `colour_test.c` | **PASS** | exit 0 |
| `cp_mrc4_test.c` | **PASS** | `cp_mrc4: ok (4-ant gain 6.85 dB)` |
| `despike_test.c` | **PASS** | exit 0 |
| `fastgain_test.c` | **PASS** | `ok` |
| `gain_test.c` | **PASS** | exit 0 |
| `headband_test.c` | **PASS** | `headband: ok` |
| `iqlp_test.c` (+ `view/iqlp.c`, `view/mrc4.c`) | **PASS** | `iqlp: ok` |
| `iqrec_test.c` (run with scratch `<dir>`) | **PASS** | `ok` (exits 2 without `<dir>` arg) |
| `mrc4_test.c` (+ `view/mrc4.c`) | **PASS** | `mrc4: ok` |
| `offset_test.c` | **PASS** | exit 0 |
| `pace_test.c` | **PASS** | `ok` (both `lock=0` and `lock=1` paths) |
| `pace_test.c` mutation (`pace_trim_px` forced to `0`) | **PASS (16 FAILs)** | Independently confirms fork drift path is exercised under `lock=0` while `lock=1` still passes |
| `pair_test.c` (+ `view/pair.c`) | **PASS** | `pair: ok` |
| `picture_test.c` | **PASS** | exit 0 |
| `sync_test.c` | **PASS** | `sync: ok` |
| `torn_test.c` | **PASS** | `ok` |
| `video_test.c` | **PASS** | `video: ok` |
| `iqreplay.c` (+ `view/iqlp.c`, `view/offset.c`) | **BUILD PASS** | Compiles cleanly against v0.6.0 headers (`-O3 -std=gnu11`) |
| `device/lib/ui/lang/gen_lang.py --check` | **PASS** | exit 0 (`lang_th.h` in sync with `th.txt`) |

### Not Run (Windows host limitations / read-only scope)
- **POSIX-only C tests (10):** `aircraft_switch_test.c`, `capture_test.c`, `clip_poll_test.c`, `entry_test.c`, `gfsk_test.c`, `hud_test.c`, `later_test.c`, `movtime_test.c`, `service_test.c`, `spectrum_test.c` — **NOT RUN** (require Linux/POSIX headers such as `sys/mman.h`, `sys/socket.h`, `sys/un.h`, `dlfcn.h`).
- **`settings_test.c`:** compiles on Windows but calls `mkstemp("/tmp/tg-settings-XXXXXX")` -> aborts (exit 3) on Windows without `/tmp` — **NOT RUN**.
- **`./tg dev build`**, TypeScript tests (`*.test.ts`, including `channels.test.ts`, `spectrum.test.ts` Live Spectrum font-metric layout test with Thai font, `lang.test.ts`), Linux CI, and on-goggles flight/bench testing — **NOT RUN**.

---

CONDITIONAL PASS
