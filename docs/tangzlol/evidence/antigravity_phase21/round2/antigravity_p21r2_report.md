# Antigravity Review — Phase 21 Round 2 (Tangzlol-FPV Mod 0.3.9-b5)

Reviewed commit: `c6a4d876` (`c6a4d876e4eb5e0eafe53f87d31148add9cd8ae4`), diff against Round 1 commit `4355df0f` (`changes_4355df0f_to_c6a4d876.diff`).
Repository stayed clean and read-only (`git status --short` empty); no installs, adb, USB access, pushes, or deploys were performed.

## Verification summary (executed vs NOT RUN)

### Ran (host, Windows, `w64devkit` GCC, Node, Python — scratch folder outside repo)
- `git -C repo status --short` (clean), `git rev-parse HEAD` (`c6a4d876e4eb5e0eafe53f87d31148add9cd8ae4`), `git diff --stat 4355df0f..c6a4d876` (8 changed code/site files plus the 2 archived Round 1 files, matching `changes_4355df0f_to_c6a4d876.diff`).
- `Select-String` confirming all references to `watch_ready`, `g_ready`, `READY_*`, `stock_ui_ready`, `stock_ui_unknown`, `leave_step`, `picture.conf`, and `four` across `mods/analog/` (plus `mods/sounds/mod.json:38`, `host/web/src/lib/mod-th.ts:128`, and `mods/analog/stock_ui.c:245-252` verifying `CoreRoot__DoesNeedUpdate` ordering).
- Scratch C harness (`p21r2_probe.c`, `-O2 -Wall -Wextra -Werror -std=gnu11`) exercising verbatim `g_ready` / `stock_ui_ready()` / `stock_ui_unknown()` / `watch_ready()` / `stock_ui_start()` CAS transitions (`mods/analog/stock_ui.c:444-463, 642-643`) and verbatim `leave_step()` / `ui_settled()` / `resume_now()` / `worker()` wait-exit logic (`mods/analog/entry.c:312-321, 539-573`): **PASS** (`ALL_P21R2_SCRATCH_TESTS_OK`, exit 0).
- `node --test device/lib/ui/test/fork_version.test.ts mods/analog/test/menu_entries.test.ts host/web/test/lang-overlay.test.ts`: **PASS** (7/7 pass, 0 fail).
- `python device/lib/ui/lang/gen_lang.py --check`: **PASS** (exit 0).
- Scratch Node script (`check_p21r2.mjs`): **PASS** (exit 0) — verified `host/web/lang/en.json` has `TOTAL=1012 UNUSED=0`, all text lines in `host/web/src/routes/+page.svelte:92-101` and `host/web/src/routes/about/+page.svelte:36-45` match verbatim in both Thai and English (lines `<ul>` / `</ul>` only have no `en.json` entry, as expected), `mods/analog/mod.json:186` matches `host/web/src/lib/mod-th.ts:53` and `host/web/lang/en.json:770`, and `mod.json`'s `config` strings are translated in `mod-th.ts` (only numeric/pre-existing `10 MHz`, `20 MHz`, `4:3`, `16:9`, `Native 2x` absent). `MOD_CAPS_COUNT=18 IN_MOD_TH=0` (capabilities are not translated via `mod-th.ts`).

### NOT RUN
- Compiling `mods/analog/entry.c` or `mods/analog/stock_ui.c` directly (no Linux/Android headers on Windows) — **NOT RUN**.
- Linux-only C tests (`entry_test.c`, `hud_test.c`, `beeper_test.c`, `pages_test.c`), NEON `picture_test.c` (`qemu-aarch64`), `tsc`, full 438-test suite, static site build + built-site test, Linux CI on `c6a4d876` (not run since `b3`), and Android NDK build — **NOT RUN**.
- Real DJI Goggles 3 hardware testing (bench or flight) for `0.3.9-b5` — **NOT RUN**.

---

## Verification of Round 1 items in `c6a4d876`

- **MINOR 1 (`stock_ui_start` and `watch_ready` CAS) — Done.** `mods/analog/stock_ui.c:455-462, 642-643`. Both transitions use strong `__atomic_compare_exchange_n(..., 0, __ATOMIC_RELEASE, __ATOMIC_RELAXED)`: `stock_ui_start()` moves only `READY_UNSEEN -> READY_NO/READY_UNKNOWN`, and `watch_ready()` cannot overwrite `READY_UNKNOWN` even if `stock_ui_unknown()` fires between the `ACQUIRE` load at line 455 and the CAS at line 462. `READY_UNKNOWN` is strictly absorbing. Also checked `CoreRoot__DoesNeedUpdate` (`stock_ui.c:245-252`): if it runs before `stock_ui_start()` finishes line 643, `g_ready` is `READY_UNSEEN` or `READY_UNKNOWN`, so `watch_ready()` returns immediately without touching unresolved `U.osd`/`U.count`/`U.at`. Verified in `p21r2_probe.c` (cases 1–4).
- **MINOR 2 (`"Apply to all sounds"` qualifier) — Done.** `mods/analog/mod.json:186`, `host/web/src/lib/mod-th.ts:53`, `host/web/lang/en.json:770`. Matches `mods/sounds/mod.json:38` (`"Apply to all sounds"`) and `host/web/src/lib/mod-th.ts:128` (`"ใช้กับทุกเสียง"`).
- **MINOR 3 (`mod.json` `capabilities`) — Done.** `mods/analog/mod.json:35-36` now describes the quick bar's lost-drone finder, picture brightness/contrast/colour stored for four cameras in `picture.conf`, and waiting up to 30 s after switching on until DJI's UI is up before resuming analog.
- **MINOR 4 (quick-bar speed claim removed) — Done.** Removed from `host/web/src/routes/+page.svelte:98`, `host/web/src/routes/about/+page.svelte:42`, and `host/web/lang/en.json:914, 998`.
- **MINOR 5 (site entry wording and test guidance) — Done.** `host/web/src/routes/+page.svelte:98-99, 101`, `host/web/src/routes/about/+page.svelte:42-43, 45`, `host/web/lang/en.json:914-916, 998-1000`. Timing now reads `"อาจกลับมาช้าลงได้ถึงราว 3 วินาที"` / `"may come back up to about 3 seconds later"`; `"Not known yet"` now says `"ลองทีละส่วนบนแว่นจริงบนโต๊ะแล้วใช้ได้"` / `"tried part by part on real goggles on the bench and working"` and asks users to `"บอก Tangzlol_FPV"` / `"tell Tangzlol_FPV"` if dead menu buttons recur; `"Help test"` now asks testers to try the alarm on the ground first, then fly close by, and to check `Picture` OSD stability and persistence across a power cycle.
- **NOTE 1 (`"DJI's UI cannot be watched"` log) — Done.** `mods/analog/stock_ui.c:446-450`, `mods/analog/stock_ui.h:17-19`, `mods/analog/entry.c:555, 561, 567-568`. `stock_ui_ready()` returns `2` for `READY_UNKNOWN`; `seen` is initialized to `0` and assigned before the ternary condition at line 561. Because `READY_UNKNOWN` is absorbing, `seen == 2` cleanly identifies the cannot-be-watched exit at 5000 ms (case 5 in `p21r2_probe.c`).
- **NOTE 2 (`leave_step()` return value) — Done.** `mods/analog/entry.c:312-321, 570-573`. Returns `1` whenever `g_leave` existed and was unlinked (even if `cmd_append` or `conf_set_mode` failed), so `chosen = leave_step()` clears `g_coming` via `(o4 || chosen) && !service_runs()` and skips `service_resume()` even when `g_leave` arrives between line 563 and line 570 (case 9 in `p21r2_probe.c`). Unused return at line 576 is fine in C.
- **NOTE 5 (four antennas parenthetical) — Done.** `host/web/src/routes/+page.svelte:96`, `host/web/src/routes/about/+page.svelte:40`, `host/web/lang/en.json:912, 996` add `"(เมื่อแว่นรับครบสี่เสา)"` / `"(while all four antennas are received)"`, matching `mods/analog/finder.h:93` (`f->last.four`) and `mods/analog/view/view.c:910` (`in->four = in->ants == 0x0fu`). Pre-existing `"Native 2x"` stays untouched as expected.
- **NOTE 3 & NOTE 4** — Left unchanged, as stated.

---

## Findings on `c6a4d876`

### BLOCKER
None.

### MAJOR
None.

### MINOR
None.

### NOTE
1. **Unreachable-in-practice timeout wording if `READY_UNKNOWN` starts at 29.25–30.0 s** — `mods/analog/entry.c:567-569` (reproduced in `p21r2_probe.c` `EDGE_UNKNOWN_LATE`). If `stock_ui_ready()` first returns `2` between 29.25 s and 30.0 s (`ready < 5` at `i = 120`), line 569 logs `TG_WARN "DJI's UI has not come up in 30000 ms: analog starts all the same"` even though `seen == 2`. Harmless (only possible if `install()` fails or missing-symbol `stock_ui_start()` finishes in that narrow 0.75 s window); no change required.
2. **Site entry does not explicitly say `0.3.9-b5` itself has not been on goggles** — `host/web/src/routes/+page.svelte:99`, `host/web/src/routes/about/+page.svelte:43`, `host/web/lang/en.json:915, 999`. `"tried part by part on real goggles on the bench and working"` / `"ลองทีละส่วนบนแว่นจริงบนโต๊ะแล้วใช้ได้"` is truthful and clear for a TEST page; once `0.3.9-b5` is tried on the bench and flown, update this line with the exact `b5` results before publishing live.

---

## Thai / English text check & TEST page decision

- **Thai and English texts true and equal?** Yes. All changed lines in `host/web/src/routes/+page.svelte`, `host/web/src/routes/about/+page.svelte`, `host/web/lang/en.json`, `host/web/src/lib/mod-th.ts`, and `mods/analog/mod.json` accurately match the code, carry equal meaning in Thai and English, keep zero unused keys in `en.json` (`1012/1012`), and pass `lang-overlay.test.ts` (3/3).
- **May a TEST page be built from `c6a4d876`?** **Yes.** The changes introduce no new defects. The **live site stays at `0.3.8`**.

---

## Still needed before the live site

1. **Linux CI passing on `c6a4d876`** (not run since `b3`), covering `entry_test.c`, `hud_test.c`, `beeper_test.c`, `pages_test.c`, `tone_test.c`, `finder_test.c`, `picture_test.c`, Node tests, device build, and static site build/tests.
2. **Bench verification of the exact `0.3.9-b5` build on DJI Goggles 3 (fw `01.00.1600`):**
   - Multiple cold power cycles with analog on last, checking `tinkerglass.log` for the new `entry.c:566-569` wait-exit lines against `core.display` `UI layers:` / DJI `updateFocus 35`, with no dead menu buttons.
   - Quick bar -> `Picture` (rapid keys, immediate `BACK`, `picture.conf` kept across reboot), -> `Lost drone` (`OK`/`LEFT`/`BACK`), and -> `Search` (`channels`) handoff, checking for clean button-grab release / no stuck keys.
   - O4 exit during the start wait (armed O4 aircraft and choosing an aircraft in Select Aircraft) verifying `"O4 armed"` and clean digital switch.
   - Ground check of `Signal alarm` (`Soft`/`Loud`/`Off`) + Sounds mod interaction (`all: true` vs `all: false` / `Off`).
3. **Owner flight test** on this combined build, checking `radio.log` for late rows, sync, and CPU headroom (with non-zero `Picture` settings, recording, HUD, and signal alarm active), OSD stability, and alarm behavior in real range loss.
4. **Update `"Not known yet"`** in `host/web/src/routes/+page.svelte:99`, `host/web/src/routes/about/+page.svelte:43`, and `host/web/lang/en.json:915, 999` with the actual `0.3.9-b5` bench and flight results (and keep `device/lib/ui/draw.c:700` and `mods/analog/mod.json:6` identical if the version changes for live release).

*(Verdict for the `c6a4d876` changes and TEST page only; live site remains at `0.3.8` until the 4 items above are complete.)*

PASS
