# Antigravity Review — Phase 19 Round 2 (Tangzlol-FPV Mod 0.3.9-b3)

Reviewed commit: `3efb47f1` (`3efb47f1674bc17db17a811b5ecd7ee33f3cd637`), diff from `74580ae8` (`changes_74580ae8_to_3efb47f1.diff`, verified exact match to `git diff 74580ae8..3efb47f1 -- device/ mods/ host/`).
Repository remained clean and read-only; no adb, USB, installs, pushes, or deploys were performed.

## Verification summary (what was run vs NOT RUN)

### Ran (host, Windows, `w64devkit` GCC 16.2.0, in scratch folder outside repo)
- `mods/analog/test/pages_test.c` with `-O2 -Wall -Wextra -Werror -Wno-unused-parameter -Wno-format-truncation -DTG_HOST -D_GNU_SOURCE -DO_CLOEXEC=0 -DO_NONBLOCK=0` plus stub `sys/resource.h` and `sys/file.h`, against `device/lib/ui/font`: **PASS** (`pages: ok`).
- `mods/analog/test/tone_test.c` with `-O2 -Wall -Wextra -Werror -Wno-unused-function -I device/lib/ui`: **PASS** (`tone: ok`).
- `test_adjust.c` (real `mods/analog/adjust.c` with winpthreads and stubbed `tgc_*`/`dgram_*`/`tg_ui_*`, `-O2 -Wall -Wextra -Werror`): **PASS** (`test_adjust: ALL OK`) — verified idle `adjust_finish()` is a no-op; close during succeeding in-flight save does 1 write and calls `tell(out)` once (`tells_in_finish=1`); close during failing in-flight save retries once (2 writes) and calls `tell(out)`; unsaved close saves once and calls `tell(out)`; in-flight save plus newer change does 2 writes and sends the newest `tone_pack` in `adjust_finish()`; `adjust_draw()` compares note text by content across distinct stack buffers and detects in-place mutation of the same pointer.
- `test_errno.c` (real `mods/analog/adjust.c` with `tone_print` forced to `-1` and `0` while `errno = ENOENT`): **PASS** — overwrote stale `ENOENT` with `EOVERFLOW` (MinGW `strerror(EOVERFLOW)` produced `"Unknown error"`, confirming `ENOENT` was not logged).
- `test_grab.c` (exact slice `device/lib/ui/ui.c:570-635` with stubbed `open`/`close`/`ioctl`/`poll`/`read`, `-O2 -Wall -Wextra -Werror`): **PASS** (`test_grab: ALL OK`) — verified `EBUSY` sets `grab_due = 3` and `keys_open` returns `0`; `key_next(50)` retries at entry (`t=0`) and again when `poll` wakes at `t=50` before returning `TG_UI_NONE`; clearing `EBUSY` to `0` / `EPERM` clears `grab_due`, logs `"no grab on event3"` once, and stops retrying; permanent `EBUSY` for 10 s (`key_next(10000)`) issued 102 `ioctl` calls with 0 logs; fallback re-open after `open()` failure on `i=1` leaves `grab_due == 1` in `keys_close()` and clears it on the subsequent `keys_open()`.
- `host/web/lang/en.json` JSON parse and key check for all lines mentioning `0.3.9-b3` in `host/web/src/routes/+page.svelte` and `host/web/src/routes/about/+page.svelte`: **PASS** (`bad=0`).
- Diff check: `changes_74580ae8_to_3efb47f1.diff` matches `git diff 74580ae8..3efb47f1 -- device/ mods/ host/` (`len=14911`); `git status --short` empty.

### NOT RUN
- `tsc`, `mods/ui/web` test suite (438 tests), and NDK/Android arm64 build — **NOT RUN**.
- Linux CI suite including `mods/analog/test/finder.test.ts` (`pages_test.c` without Windows stubs, `beeper_test.c`) — **NOT RUN**.
- Hardware tests / timing on DJI Goggles 3 for `0.3.9-b3` (including `EVIOCGRAB` retry behavior and quick bar timing) — **NOT RUN**.

---

## Round 1 items check

- **MINOR 1 (`keys_grab` / `grab_due` in `device/lib/ui/ui.c:573-578, 587, 602` and `device/lib/ui/ui_internal.h:43`)**: **Done, with 1 new MINOR (see below).** `i == 0` maps to `TG_KEY_BACK_DEV` (`event0`) and `i == 1` to `TG_KEY_UP_DEV` (`event3`), matching `devs[2]` at `ui.c:581`. `errno` is saved immediately after `ioctl`. Non-`EBUSY` errors clear `grab_due` bit `i` and log once. `grab_due` is zero-initialized by `calloc` at `ui.c:751`. `TG_HOST` builds are unaffected (code is inside `#ifndef TG_HOST`).
- **MINOR 2 (`errno` in `mods/analog/adjust.c:37`)**: **Done.** Setting `errno = EOVERFLOW` when `n <= 0` prevents stale `errno` in `strerror(errno)` (verified in `test_errno.c`). `device/runtime/common/tgc.c:94-99` (`tgc_write_atomic`) was left as upstream, as stated.
- **MINOR 3 (`adjust_finish()` final `tell(out)` in `mods/analog/adjust.c:135-146`)**: **Done.** Capturing `const int saving = g_saving;` before `save_end(1)` and returning only if `!g_unsaved && !saving` ensures `tell(out)` runs after an in-flight save finishes in `adjust_finish()`, without writing the file a second time when `g_unsaved == 0` (verified in `test_adjust.c`). Reopen race within one flash write is left as stated.
- **MINOR 4 (`adjust_draw.h:71, 81, 89, 110-111`)**: **Done.** `static char line[96];` with content comparison replaces pointer equality, and `memcpy(drawn[i], now, strlen(now) + 1);` removes the uninitialized-byte copy (verified in `pages_test.c` and `test_adjust.c`).
- **MINOR 5 (`host/web/src/routes/+page.svelte:106`, `host/web/src/routes/about/+page.svelte:50`, `host/web/lang/en.json:919, 1013`)**: **Done.** The `0.3.9-b2` caveat now says `"ปรับแก้ในรุ่น 0.3.9-b3 ซึ่งยังไม่ได้ลองบนแว่น"` / `"changed in 0.3.9-b3, which has not been tried on goggles yet"` in Thai and both English entries, matching `en.json` keys (`bad=0`).
- **NOTE 2 (`device/lib/ui/ui.c:824-825`)**: **Done.** Comment now qualifies the grab-release cause as `"most of it probably for giving back the grabbed buttons (inferred)"`, matching `mods/analog/README.md:471-472`.

---

## Findings (new and residual)

### MINOR

1. **[MINOR] Silent, unbounded `EVIOCGRAB` retries when a device stays `EBUSY` indefinitely** — `device/lib/ui/ui.c:573-578, 602-608`.
   - Previously (`74580ae8` and upstream), `keys_open()` always logged `"no grab on %s (%s): core.display filters the UI's keys"` when `EVIOCGRAB` returned `EBUSY`. Now `keys_grab()` returns silently on `EBUSY` with no retry limit, no backoff, and no delayed log.
   - If `event0` or `event3` stays grabbed for a long time (e.g., another tool or a stuck closing process), every `tg_ui` app retries `ioctl(EVIOCGRAB, 1)` on every `key_next()` iteration for its entire lifetime — ~10/s per busy device when idle (`poll` wait capped at 100 ms at `ui.c:607`), and up to 2 calls per short-timeout `tg_ui_key()` cycle because `keys_grab()` runs before the `now >= end` check at `ui.c:605` (confirmed in `test_grab.c`: `key_next(50)` issued 2 calls per invocation; `key_next(10000)` issued 102 calls with 0 logs). CPU cost is negligible and there is no busy-spin, and `core.display` still filters `dji_glasses` (`display.c:275-277`), but there is zero log output explaining why grab was never acquired.
   - **Fix**: log once if `EBUSY` persists past a short deadline (e.g., ~1–2 s) or after the first few retries, and optionally cap or slow retries thereafter (e.g., once per second).

### NOTE

1. **[NOTE] `keys_close()` does not clear `ui->grab_due`** — `device/lib/ui/ui.c:592-594, 782-794, 803`.
   - Benign today across popup-to-full-screen fallback (`popup == 1` in `settings.c:1269` and `channels.c:1096`): if `keys_open()` grabs `i = 0` with `EBUSY` and fails `open()` on `i = 1`, `keys_close()` closes `key_fd[0]` leaving `grab_due == 1`, then fallback calls `keys_open()` again at `ui.c:803` which overwrites both bits (or jumps to `fail:` and frees `ui`). Verified in `test_grab.c` G3. Clearing `ui->grab_due = 0;` in `keys_close()` is trivial defensive hygiene.
2. **[NOTE] Up-to-100 ms gap after previous grabber exits, and narrow comment** — `device/lib/ui/ui_internal.h:43`, `device/lib/ui/ui.c:571-572, 602-608`.
   - `poll()` does not wake when another process closes its grabbed fd, so after a closing app releases `EVIOCGRAB`, the new app acquires the grab on its next loop tick (≤ 100 ms idle, or on the next incoming key event, which `read()` delivers to the new app immediately). `core.display` filters `dji_glasses` throughout via `popup.lock` (`g_popup_now`) or `gui_hide` (`g_hidden_now && !g_alpha_now`) at `display.c:275-277`, and `mods/analog/view/quickkey.c:56, 91` checks `TG_FILE_POPUP_LOCK`. The comment says `"still grabbed by an app that is closing"`, though any `EBUSY` holder triggers retries; reclaiming the grab when it drops is the right behavior for the foreground app.
3. **[NOTE] `strncmp(..., sizeof line - 1)` in `adjust_draw()`** — `mods/analog/adjust_draw.h:110-111`.
   - Safe for all current strings (the default hint line is 63 bytes, notes are 18 and 31 bytes, all well under 96). If a caller ever passes strings ≥ 96 bytes differing only past byte 95, `strncmp` would skip redrawing; `strcmp(keys, line)` avoids that.
4. **[NOTE] Toolkit user audit** — every `tg_ui_open*` user in the repo was checked:
   - `device/core/settings/settings.c:1269` (`tg_ui_open_popup`, `tg_ui_key(ui, timeout)` at `1284`; `timeout == 0` triggers `refresh()` and resets `elapsed`, so no tight spin).
   - `mods/analog/channels.c:1096` (`tg_ui_open_popup`, `tg_ui_key` at `846` `200 ms`, `981` `100 ms`, `1165` `-1`, `1380` `3000 ms`).
   - `mods/analog/quickbar.c:395` (`tg_ui_open_popup_at`, `tg_ui_key(ui, 250)` at `410`), `finder.c:41` (`60 ms`), `adjust.c:98` (`50 ms` while saving, `250 ms` otherwise).
   - `device/lib/ui/draw.c:1491, 1606, 1676` (modals, `tg_ui_key(ui, -1)`).
   - Fallback from popup to full screen (`ui.c:768-807`) behaves properly for `popup == 1`; `EBUSY` does not cause `keys_open()` to return `-1` and does not trigger unintended fallback.
5. **[NOTE] Accepted Round 1 residuals & `0.3.9-b3` web wording** — `device/runtime/common/tgc.c:94-99` (`tgc_write_atomic` left as upstream), `mods/analog/adjust.c:135-146` (reopen race within one flash write, per-PID temp file avoids corruption), `device/lib/ui/ui.c:281-287` (pre-existing `popup_open()` lock-unlink race). In `host/web/src/routes/+page.svelte:95-96`, `about/+page.svelte:41-42`, and `en.json:923, 1018`, the `0.3.9-b3` bullet still says `"แก้"` / `"Fixed"` with `"ยังไม่รู้: ความเร็วใหม่นี้ยังไม่ได้ลองบนแว่นจริง"` / `"Not known yet: the new speed has not been tried on real goggles."` right beneath it — acceptable for a test page clearly labeled untried on goggles.

---

## Answers to review questions

1. **Are the Round 1 changes right?** Yes — MINOR 1–5 and NOTE 2 are all correctly implemented (with the two explicitly deferred upstream/residual items noted above).
2. **Do they bring anything new that is wrong?** No BLOCKER or MAJOR issues. The only new issue is MINOR 1 (silent, unbounded `EBUSY` retrying with no log if a device stays busy for long). Fallback from popup to full screen and every `tg_ui` caller (`settings`, `channels`, `quickbar`, `finder`, `adjust`, modals) are safe.
3. **May a TEST page be built from `3efb47f1`?** **Yes**, as a test page only, with its notes stating that the new speed has not been tried on goggles and with the live site remaining at `0.3.8`.
4. **What must be done before anything beyond a test page?**
   - Run and pass the Linux test suite (specifically `mods/analog/test/finder.test.ts`, including `pages_test.c` without Windows stubs and `beeper_test.c`), plus resolve/verify the pre-existing host/device test baseline.
   - Test and time `0.3.9-b3` on real DJI Goggles 3 hardware: quick bar → Picture and → Lost drone transitions, rapid button presses, BACK closing behavior, `quickbar` → `Search` (`channels`) handoff (checking `tinkerglass.log` for grab behavior and absence of stuck keys / leaks to stock UI), `picture.conf` persistence (including closing immediately after changing a value), and confirming `nice -10` and the larger `1624x236` popup slide cause no regression to live analog video, HUD, or `"No video signal"` display.
   - Optionally address MINOR 1 (delayed log / backoff on persistent `EBUSY`) and NOTE 1 (`ui->grab_due = 0` in `keys_close()`) when preparing the next commit.

CONDITIONAL PASS
