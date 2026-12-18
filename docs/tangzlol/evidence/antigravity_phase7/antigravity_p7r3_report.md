# Antigravity Review, Round 3 — Tangzlol-FPV Mod Analog (Port of Upstream v0.6.0)

- **Reviewed tree:** `C:\Users\thani\tzmod-review\p7r3-ag\repo` at detached HEAD `34873d49` (clean working tree; fix commit since Round 2 `513e6763`)
- **Upstream baseline:** `upstream/v0.6.0` (`11d6449`)
- **Diff reviewed:** `changes_513e6763_34873d49.diff` (`mods/analog/view/view.c`, `device/lib/ui/lang/th.txt`, `device/lib/ui/lang_th.h`) plus `docs/tangzlol/evidence/antigravity_phase7/`
- **Scope:** Read-only audit + standalone C test execution via w64devkit GCC 16.2.0 into an external scratch directory. No repository edits, installs, ADB, USB, or deploy actions.

---

## 1. Audit of the `pace_now()` Race Fix (`mods/analog/view/view.c`)

Both race windows from Round 2 Section 2(b) are **closed**. Every execution path and state variable was walked against `mods/analog/view/view.c`, `mods/analog/view/pace.h`, and `mods/analog/view/screen.c`:

### Window A — Early Return (`view.c:98-102`)
- **Guard:** Under `G.mu`, `pace_now()` reads `h = G.p.h1; v = G.p.v1;` and immediately returns if `!G.p.due || h <= 0 || v <= 0`.
- **Closure:** If `camera_rate()` (`view.c:323-329`) or `field_end()` at `GONE_AFTER` (`view.c:403-409`) calls `pace_new(&G.p)` (clearing `due = 0`) and/or `scaler` calls `pace_begin(&G.p)` (zeroing `h1 = 0`) between `pacer()`'s unlock (`view.c:140`) and `pace_now()`'s lock (`view.c:98`), `pace_now()` unlocks `G.mu` and returns without touching the panel. `screen_stop(0, v)` (which would also underflow `(uint32_t)v - 16` in `screen.c:203` if `v == 0`) and division by `T = 0.0` (`view.c:112`) are now unreachable.
- **Absence of `!G.on` check:** Safe. `G.on` is written only once in `main()` before `pacer` starts (`view.c:1092`) and inside `pace_now()` on the `pacer` thread itself (`view.c:126`), so `G.on` cannot change between `view.c:139` and `view.c:98`.
- **Pacer loop behavior on early return (`view.c:142-143`):** `pace_now()` returns to `pacer()`, which immediately executes `if (!on || screen_vsync() < 0) { usleep(20000); continue; }`. It blocks on `screen_vsync()` (one refresh, ~16.7–20 ms) or sleeps 20 ms if `screen_vsync() < 0`. It **never spins**.

### Window B — Generation Check (`view.c:90,102,123-130,327,407`)
- **Path 1 — `G.gen == gen`, `ok == 1`:** `G.p.h1 = h; G.p.v1 = v; pace_set(&G.p);`, `G.on = 1`, `G.sets += tries`, `G.set_*` updated for `radio.log`. `pace_set()` sets `h, v`, clears `vsync = 0`, sets `set = 1`, increments `p.sets`, clears `due/bad/n/looks/trim_px/drift`, and updates `p.trim` when `lock == 1`. Consistent.
- **Path 2 — `G.gen == gen`, `ok == 0`:** Runs `pace_set(&G.p)`, sets `G.on = 0`, `G.sets += tries`, zeroes `G.p.trim = G.p.clock = 0`, records `G.set_ok = 0` for `radio.log`, and calls `trim_set(0)` after unlocking. `scaler` sees `follow = 0` (whole fields). In `pacer()`, the local `on` is still `1` for that single iteration so it does one `screen_vsync()` + `pace_vsync()` + `pace_clock()` (with `trim == clock == 0`, so `move == 0`), and on the next iteration sees `G.on == 0` and sleeps 20 ms thereafter (same as upstream).
- **Path 3 — `G.gen != gen` via `camera_rate()` (`pal != K.pal`, `G.p.set = 0`, `view.c:323-329`):**
  - `pace_now()` takes the `else` branch (`view.c:125`): `G.p.h = h; G.p.v = v; G.p.vsync = 0;`.
  - `pace_set()` is **not** called, so `G.p.set` stays `0` and `G.p.sets` stays `0` (preserving the new standard's full `PACE_SETS` budget and `initial = 1`).
  - `G.p.h`/`G.p.v` accurately reflect the valid, non-zero timing programmed into the panel; `G.p.vsync = 0` forces a clean phase re-lock on the next vsync.
  - `G.p.due` stays `0` (or, in a hypothetical >3.5 s stall where the new standard already became due again, its `h1`/`v1`/`at`/`due = 1` are preserved untouched and picked up on the next `pacer` iteration).
  - `G.on = ok`, `G.sets += tries`, and `G.set_*` accurately log the hardware setting that occurred to `radio.log`.
  - If `!ok`: `G.on = 0`, `G.p.trim = G.p.clock = 0`, and `trim_set(0)` is called.
  - If `ok && lock`: `G.p.trim`/`G.p.clock` remain at their valid in-range values matching hardware (`G.p.learnt` was already zeroed by `pace_new()`), so the next `pace_now()` accounts for `G.p.clock` in `T` and `pace_set()` computes the new `trim`.
- **Path 4 — `G.gen != gen` via `field_end()` at `g_bad == GONE_AFTER` (`view.c:403-409`):**
  - `pace_end()` (`pace.h:236`) only sets `due = 1` when `!p->set`, and `pace_set()` (`pace.h:255`, called only from `pace_now()` on the single `pacer` thread) is the sole place `p->set = 1` is written. Therefore `G.p.set` is **always `0`** whenever `pace_now()` is executing.
  - If `field_end()` hits `GONE_AFTER` during `pace_now()`, `pace_new(&G.p); G.gen++;` leaves `G.p.set == 0`, and `pace_now()` takes the `else` branch (`G.p.h = h; G.p.v = v; G.p.vsync = 0;`) without marking the stale timing as `set`.
  - Outside `pace_now()` (normal steady state with `G.p.set == 1`), `field_end()` at `GONE_AFTER` keeps `G.p.set == 1` as designed by upstream, and `G.gen++` is harmless.

### State Consistency Summary
- No inconsistency found in `G.on`, `G.p.h`/`v`/`vsync`, `G.p.due`, `G.p.set`/`sets`, `G.p.trim`/`clock`, `G.sets`/`G.set_*` (`radio.log`), or `trim_set(0)`.

---

## 2. Normal Flight Behaviour (`lock=0` and `lock=1`)

- **Unchanged.** When neither a PAL/NTSC switch (`camera_rate()`) nor a 3 s total blackout (`field_end()` at `GONE_AFTER`) occurs during `pace_now()`:
  - `G.p.due == 1` and `h1 > 0, v1 > 0` (since `pace_timing()` produces `v1` in `[1112, 1320]` and `h1 > 0`), so the early return never triggers.
  - `G.gen == gen` always holds, and `pace_begin()` could not alter `h1`/`v1` while `due == 1`, so `G.p.h1 = h; G.p.v1 = v; pace_set(&G.p);` executes identically to Round 2 / upstream for both `lock=0` and `lock=1`.

---

## 3. Thai Translation for `"Sweep error"` (`device/lib/ui/lang/th.txt`, `lang_th.h`)

- **Meaning & fit:** `"ผิดพลาด"` ("Error") in `th.txt:747-748` and `lang_th.h:190` is natural and unambiguous inside the Live Spectrum failed-state status card (red dot + `"ผิดพลาด"` on the left, `"BACK เพื่อหยุด"` on the right), parallel to `"หยุดแล้ว"` ("Stopped", 103 px).
- **Exact TGF glyph widths (measured from `body.tgf` and `small.tgf`):**
  - Card width `w1 = 350` (`channels.c:506`); title starts at `x = 49` (`dot_pad=25 + 12 + 12`, `channels.c:514-516`); right-aligned `"BACK เพื่อหยุด"` (`small.tgf`, **150 px**, 0 missing glyphs) starts at `x = 188` (`350 - 150 - 12`, `channels.c:527`). Available title width = **139 px**.
  - Thai `"ผิดพลาด"` (`body.tgf`): **105 px** (0 missing glyphs), ends at `x = 154` → **34 px clear gap** before `"BACK เพื่อหยุด"` (replaces `"กวาดความถี่ผิดพลาด"`, 249 px, which overlapped by 110 px).
- **Other uses of `"Sweep error"`:** `git grep "Sweep error"` confirms `mods/analog/channels.c:513` is the **only** code reference in the repository.
- **Generator check:** `python device/lib/ui/lang/gen_lang.py --check` exited **0**.

---

## 4. Findings Summary

**New problems introduced by `34873d49`:** None (0 BLOCKER, 0 MAJOR).

### Remaining Deferred / Pre-Release Items (Unchanged from Round 2)

| Severity | Location | Origin | Finding & Fix |
|---|---|---|---|
| **MINOR** (deferred) | `mods/analog/channels.c:513,516,527` | upstream | **English `"Sweep error"` overlap in Live Spectrum failed card.** `"Sweep error"` (`body.tgf`, 180 px, ends at x=229) still overlaps `"BACK to stop"` (`small.tgf`, 150 px, starts at x=188) by 41 px when UI language is English (Thai is now fixed with 34 px clearance). **Fix:** Shorten English label or clip/shrink `st_title` if desired; fine to keep upstream diff minimal. |
| **MINOR** (deferred) | `mods/analog/view/view.c:659,1007`, `mods/analog/view/later.h:80` | upstream | **Shared `LATER_FLIGHT` slot race (Codex MINOR-5).** `cleaner` (`gain_follow`) and `main` both write `LATER_FLIGHT` without a mutex. **Fix:** Give `gain_follow` its own `later` slot or atomic flag flushed by `main`. |
| **MINOR** (deferred) | `mods/analog/view/view.c:285,849,888,910` | upstream / old fork | **Restart and fallback latency accounting (Codex MINOR-6).** Event check advances the 10 s restart baseline; `g_out.lat_sum` counts whole-field pushes while `g_out.shown` also counts chased fields. **Fix:** Separate restart snapshots and keep a whole-field counter alongside `lat_sum`. |
| **NOTE** (deferred) | `mods/analog/mod.json:8,19`, `mods/analog/README.md:10` | upstream | **`maturity: "stable"` vs beta release plan (AG NOTE-1).** Update to beta/test wording in Step D if released before full flight sign-off. |
| **NOTE** (deferred) | `host/cli/src/build.ts:21,383` | old fork / this port | **Bundle size > 3 MiB warning (Codex NOTE-2).** Verify clean build size breakdown before release (**NOT RUN**). |

---

## 5. Independent Test Results (Windows, w64devkit GCC 16.2.0)

Compiled and executed into an external scratch directory outside `repo/` (`-O2 -std=gnu11 -w ... -lm`):

- **PASS (18 C tests):** `pace_test`, `antenna_test`, `burst_gain_test`, `colour_test`, `cp_mrc4_test`, `despike_test`, `fastgain_test`, `gain_test`, `headband_test`, `iqlp_test` (+ `iqlp.c`, `mrc4.c`), `iqrec_test` (scratch dir), `mrc4_test` (+ `mrc4.c`), `offset_test`, `pair_test` (+ `pair.c`), `picture_test`, `sync_test`, `torn_test`, `video_test`.
- **BUILD PASS:** `iqreplay.c` (+ `iqlp.c`, `offset.c`, `-O3 -std=gnu11`).
- **PASS:** `python device/lib/ui/lang/gen_lang.py --check` (exit 0).

### NOT RUN
- **POSIX-only C tests (10):** `aircraft_switch_test.c`, `capture_test.c`, `clip_poll_test.c`, `entry_test.c`, `gfsk_test.c`, `hud_test.c`, `later_test.c`, `movtime_test.c`, `service_test.c`, `spectrum_test.c` — **NOT RUN** (require Linux/POSIX headers).
- **`settings_test.c`:** **NOT RUN** (hardcodes POSIX `/tmp/tg-settings-XXXXXX`).
- **TypeScript / Linux suites (`channels.test.ts`, `spectrum.test.ts`, `lang.test.ts`, `iqrec.test.ts`), `./tg dev build` (NDK bundle & size check), and on-goggles bench/flight validation:** **NOT RUN**.

---

PASS
