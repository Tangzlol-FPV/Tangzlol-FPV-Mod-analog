# Antigravity Review — Phase 20 Round 2 (Tangzlol-FPV Mod 0.3.9-b4)

Reviewed commit: `0ff1b40b` (`0ff1b40bd4142f6809074a03dbfe217074dc1918`), diff from `c870347b` (`changes_c870347b_to_0ff1b40b.diff`).
Note on diff scope: `changes_c870347b_to_0ff1b40b.diff` matches `git diff c870347b..0ff1b40b` verbatim for all 9 code/doc files (`':!docs/tangzlol/evidence/'`); the 4 newly added round-1 evidence files under `docs/tangzlol/evidence/antigravity_phase20/round1/` are omitted from the diff file.
Repository stayed clean and read-only (`git status --short` empty); no installs, adb, USB access, pushes, or deploys were performed.

## Verification summary (what was run vs NOT RUN)

### Ran (host, Windows, `w64devkit` GCC, scratch folder outside repo)
- Diff & git status check (`changes_c870347b_to_0ff1b40b.diff` vs `git diff c870347b..0ff1b40b -- . ':!docs/tangzlol/evidence/'`): exact match; repo clean.
- `host/web/lang/en.json` JSON parse and key check for all `0.3.9-b4` lines in `host/web/src/routes/+page.svelte:92-98` and `host/web/src/routes/about/+page.svelte:24, 39-45`: **PASS** (`TOTAL_MISSING=0`).
- Scratch C test (`scratch_p20r2.c`, `-O2 -Wall -Wextra -Werror -std=gnu11`) exercising verbatim `resume_now()` (`mods/analog/entry.c:538-542`), the wait loop (`mods/analog/entry.c:552-566`), and `watch_ready()` / `stock_ui_ready()` / `stock_ui_unknown()` (`mods/analog/stock_ui.c:443-459`): **PASS** (`ALL_SCRATCH_TESTS_OK`). Confirmed:
  - `ready@4000`: exits `i=20`, `5000 ms` slept, `ready=5`, no log.
  - `ready@6240`: exits `i=29`, `7250 ms` slept (`1010 ms` elapsed >= `1000 ms`), `ready=5`, `INFO` `7250 ms`.
  - Focus dips (`dip@7000`, `dip@7250`): `ready` resets to `0` and restarts the 5-look count (`8250 ms`, `8500 ms`).
  - `never_ready`: exits `i=120`, `30000 ms` slept, `ready=0`, `WARN` `30000 ms`, `g_coming=20` before and after clamp.
  - `ready@29900`: exits `i=120`, `30000 ms` slept, `ready=1`, logs `INFO` (not `WARN`).
  - `leave@10000` (unready): `break` at `i=39`, `10000 ms` slept, logs `WARN` `9750 ms`, `g_coming=20`.
  - `leave@10000` (`ready=1`): `break` at `i=39`, `10000 ms` slept, logs `INFO` `9750 ms`, `g_coming=20`.
  - `flying@boot`: `break` at `i=19`, `5000 ms` slept, no log, `g_coming=20`.
  - `watch_ready`: ignores `READY_UNSEEN` and `NULL` root; transitions `READY_NO <-> READY_YES` with 100 ms throttle; stays `READY_NO` without `osd`; `stock_ui_unknown()` stores `READY_UNKNOWN` and halts `watch_ready`.

### NOT RUN
- Full `mods/analog/test/entry_test.c` (requires Linux headers) — **NOT RUN**.
- `tsc`, the 438-test suite, `fork_version.test.ts`, Linux CI, and NDK/Android arm64 build for `0ff1b40b` — **NOT RUN**.
- Any test on real DJI Goggles 3 hardware for `0.3.9-b3` or `0.3.9-b4` — **NOT RUN**.

---

## Round 1 items status

- **MINOR 1 (`stock_ui_unknown`) — Done.** `mods/analog/aircraft_switch.c:364, 369`, `mods/analog/stock_ui.c:444-447, 638`, `mods/analog/stock_ui.h:19-20`. `install()` failure sets `READY_UNKNOWN` immediately so the wait ends at 5 s. `stock_ui_start()` and `stock_ui_unknown()` are mutually exclusive; release/acquire ordering on `g_ready` is sound and ensures `U.count`/`U.at`/`U.osd` are visible before `watch_ready()` runs. (See NOTE 3 for the 40 s `libew_gls.so` timeout order.)
- **MINOR 2 (early exit on armed/chosen aircraft; `leave_step()` before `service_resume()`) — Mostly done.** `mods/analog/entry.c:560, 564-566`. The wait breaks at `>= 5 s` when `stock_ui_flying()` or `access(g_leave, F_OK) == 0`, preventing waits past 5 s when armed or switching away. Remaining small edge cases in `g_coming` and `conf_set_mode` failure are listed in MINOR 2 below.
- **MINOR 3 (5 looks in a row; one log line after the loop) — Mostly done.** `mods/analog/entry.c:123, 558, 562-563`. `(ready - 1) * POLL_MS >= UI_SETTLE_MS` enforces 5 consecutive 250 ms looks (`>= 1000 ms` across 4 sleeps), fixing the off-by-one settle window and the premature 29.75 s warning when `ready` stays `0`. Remaining log inaccuracies on `break` and `1 <= ready <= 4` at 30 s are listed in MINOR 1 below.
- **MINOR 4 (README and site texts) — Done** (one small Thai summary leftover in NOTE 2). `mods/analog/README.md:127-132` accurately reports 42 starts / 13 power-ups, `"on three occasions"`, the `ZV902::Application` vs dialog-layer split, and `"likely, not proven"`. Web Thai/English body bullets (`host/web/src/routes/+page.svelte:95-96`, `about/+page.svelte:42-43`, `en.json:928-929, 1029-1030`) properly say `"เปลี่ยน"`/`"Changed"`, `"น่าจะเป็นเพราะ"`/`"probably because"`, `"1 ถึง 3 วินาที"`/`"1 to 3 seconds"`, and `"30 วินาที"`/`"30 seconds"`.
- **NOTE 1 (focus followed, not latched; 100 ms poll) — Done.** `mods/analog/stock_ui.c:448-459`. Leaving `osd` resets `g_ready` to `READY_NO` and `entry.c:558` resets `ready = 0`. (See NOTE 1 below for steady-state polling.)

---

## Findings

### BLOCKER
None.

### MAJOR
None. (Armed O4 safety is unchanged: `flying_step()` runs each round, `entry.c:560` breaks at `>= 5 s` when armed, and `mods/analog/view/service.c:258` still refuses analog if `F.flying` exists.)

### MINOR

1. **[MINOR] Wait-exit log is misleading on early `break` and on partial settle at the 30 s fallback** — `mods/analog/entry.c:559-563`.
   - On `break` (`entry.c:560`) with `i >= 21`, `i++` does not run, so `i * POLL_MS` under-reports the slept duration by 250 ms (e.g., `9750 ms` when `10000 ms` were slept). Also `ready ? TG_INFO : TG_WARN` mislabels an early exit for an armed/chosen aircraft as either `"analog waited 9750 ms for DJI's UI"` (if `1 <= ready <= 4`) or `"analog waited 9750 ms, but DJI's UI has not come up"` (if `ready == 0`). (At `i = 19` or `i = 20`, `i * POLL_MS > 5000` is false so nothing is logged.)
   - On the 30 s fallback (`i = 120`), if `stock_ui_ready()` turned `1` during `29.00..30.00 s` (`1 <= ready <= 4`, not settled for 5 looks), `ready ? TG_INFO : TG_WARN` logs `TG_INFO "analog waited 30000 ms for DJI's UI"` instead of `TG_WARN` saying it hit the 30 s timeout without settling.
   - **Suggested fix:** track `broke`, report `(i + (broke ? 1 : 0)) * POLL_MS`, and distinguish `broke` (armed / aircraft chosen), settled (`ready >= UI_SETTLE_MS / POLL_MS + 1`), and 30 s timeout.

2. **[MINOR] `g_coming` remains 5 s after `g_leave` / armed `break`, and `conf_set_mode` failure inverts `leave_step()` + `service_resume()`** — `mods/analog/entry.c:312-320, 511-520, 564-566`, `mods/analog/stock_ui.c:525-527`.
   - **`g_coming` after `break`:** on a `g_leave` break when `!service_runs()` and `leave_step()` succeeds, no service will start, yet line 565 clamps `g_coming` to `20` (5 s) instead of clearing it to `0`. `stock_ui_analog()` stays `1` (O4 parts hidden, Home shows amber `"Starting…"`) for 5 extra seconds, and `set_type` waits `5 + 3 = 8 s` instead of `3 s`. On a `stock_ui_flying()` break, `g_coming` likewise stays `20` (5 s) while `service_resume()` appends `set-mode analog` and `service.c:258` refuses it and calls `forget_mode()` (same 10 s total as `0.3.8` for boot-armed aircraft, showing amber `"Starting…"` instead of `"O4 armed"` during those 5 s).
   - **`leave_step()` early with a running service:** clean in the normal case — `service_resume()` sees `service_runs() == 1` (`entry.c:515`) and leaves `"set-mode digital"` in `g_cmd`. If the running service dies in the microsecond window between lines 564 and 566 (with `conf` already updated to `mode=0` and `ours == 1`), `service_resume()` unlinks `g_cmd`, `service_step()` picks `S_START` (`entry.c:131`), and `service.c:243, 332-335` exits with `W_NOTHING` after restoring the stock radio and unlinking `F.radio`.
   - **Failure-mode inversion:** if `!service_runs()` (or the service died between 564 and 566), `g_leave` exists, `cmd_append(g_cmd, "set-mode digital")` succeeds, and `conf_set_mode(g_conf, "0")` fails (`entry.c:316`, leaving `mode=1`), `service_resume()` unlinks `"set-mode digital"` and appends `set-mode analog ...`, resuming analog despite the chosen O4 aircraft. (In `c870347b`'s order, `"set-mode digital"` came last and dropped the start.) Unlikely (requires write/size failure on `analog.conf`).
   - **Suggested fix:** clear `g_coming = 0` when `g_leave` was handled (and `!service_runs()`) or when `stock_ui_flying()` is true; optionally pass/remember a `left` flag so `service_resume()` does not resume analog if `leave_step()` already consumed `g_leave`.

### NOTE

1. **[NOTE] `watch_ready` continues polling at 10 Hz for the whole session** — `mods/analog/stock_ui.c:448-459`.
   - Because `g_ready` stays `READY_NO` or `READY_YES` instead of latching, `watch_ready` calls `mono_ms()` every `CoreRoot__DoesNeedUpdate` and `child(root, U.osd, 0)` every 100 ms long after `entry.c`'s wait loop finishes and `stock_ui_ready()` is never called again. Low cost (~12 children), though a stop helper once the wait loop exits would avoid unnecessary UI-thread work.
2. **[NOTE] Leftover `"แก้"` in Thai summary bullet** — `host/web/src/routes/about/+page.svelte:24`.
   - The English translation (`host/web/lang/en.json:1032`) and both Thai body bullets (`+page.svelte:95`, `about/+page.svelte:42`) removed `"แก้"` / `"Fixed"`, but `about/+page.svelte:24` still reads `แก้ปุ่มเมนูไม่ตอบสนองหลังเปิดแว่น`.
3. **[NOTE] 40 s `libew_gls.so` timeout vs 30 s wait loop** — `mods/analog/aircraft_switch.c:351, 369`, `mods/analog/entry.c:53`.
   - If `libew_gls.so` never loads, `entry.c`'s 30 s fallback fires (with `TG_WARN`) before `aircraft_switch.c` calls `stock_ui_unknown()` at 40 s; harmless and accurate. Also if `pthread_create` fails at `aircraft_switch.c:398-400`, `g_ready` stays `READY_UNSEEN` (30 s fallback, extreme OOM only).
4. **[NOTE] 30 s fallback, UI-restart wait, and polling granularity** — `mods/analog/entry.c:544-566`, `mods/analog/stock_ui.c:455`.
   - At the 30 s fallback (`i = 120`), `g_coming` has decremented from `140` to `20` (5 s remaining, clamp is a no-op) and `service_resume()` starts analog as promised. During a UI restart while `analog_view serve` already runs, `stock_ui_step()` clears `g_coming = 0` on round 0 (`entry.c:472`), and `g_leave` now exits at `>= 5 s`, while `entry_step()`/`service_step()` still wait up to 30 s if focus remains off `DuOSD::View` (unchanged from round 1 NOTE 4). A focus dip strictly shorter than `watch_ready`'s 100 ms interval (or falling between two 250 ms looks in `entry.c`) can go unseen; acceptable for the ~466 ms startup dip seen in `pid 2397`.

---

## Test page decision

**May a TEST page be built from `0ff1b40b`?**
Yes. There are no `BLOCKER` or `MAJOR` findings, the round-1 fixes are functionally sound, and the new MINORs are small log/`g_coming`/disk-error-path polish items that do not block pilot testing on a test page (they can be folded in before a live release if desired). The live site should remain at `0.3.8` until:
- Linux CI passes on `0ff1b40b` (or follow-up commit), including `entry_test.c`, `fork_version.test.ts`, and `0.3.9-b3`'s tests.
- All goggles checks listed in Round 1 (`docs/tangzlol/evidence/antigravity_phase20/round1/antigravity_p20r1_report.md:105-111`) are completed, specifically cold power cycles confirming `watch_ready` logs and timing relative to `updateFocus 35`, `g_leave`/armed-O4 behavior during the wait, UI restart with a running service, and the remaining `0.3.9-b3` menu checks.

CONDITIONAL PASS
