# Antigravity Review — Phase 19 Round 1 (Tangzlol-FPV Mod 0.3.9-b3)

Reviewed commit: `74580ae8` (diff from `d1d722e6`, `changes_d1d722e6_to_74580ae8.diff`), intended for a test page only.
Repository was kept read-only; no adb, USB, deploy, or installs were performed.

## Verification summary (what was run vs NOT RUN)

### Ran (host, Windows, `w64devkit` GCC 16.2.0, in scratch folder outside repo)
- `mods/analog/test/pages_test.c` (compiled with `-O2 -Wall -Wextra -Werror -Wno-unused-parameter -Wno-format-truncation -DTG_HOST -D_GNU_SOURCE -DO_CLOEXEC=0 -DO_NONBLOCK=0` plus stub `sys/resource.h` and `sys/file.h`, run against `device/lib/ui/font`): **PASS** (`pages: ok`).
- Extra pixel-equality harness (`test_pages_extra.c` against `quickbar.c` and `adjust_draw.h`, English and Thai, all 4 cameras × values `-10..+10`, note transitions `NULL` / `"No analog picture to show it on"` / `"Could not be saved"` / `NULL`, empty `standard`, `-120 dB`, sync thresholds `0,19,20,44,45,69,70,89,90,100`): **PASS** (`extra_pages: ok (188 checks, sizeof(tone_file_t)=16)`).
- `tg_popup_write_rows` & `popup_present` edge-case harness (`test_popup.c`: transparent first frame, unchanged frame skipping writer, alpha=0 RGB change returning 0, row 0 and row `h-1` changes, failed `malloc` + recovery, inverted/empty/out-of-bounds row ranges, first frame with inverted range, `seq` wraparound `0xfffffffe -> 2`, premultiplied caller): **PASS** (`popup_edge: ok`).
- `adjust.c` state-machine harness (`test_adjust.c`, real `mods/analog/adjust.c` with winpthreads and stubbed `tgc_*`/`dgram_*`/`tg_ui_*`): **PASS** (idle, single save, change during in-flight save, close during succeeding save, close during failing save, failed save sets `"Could not be saved"` and does not spin-retry, failed save then change retries, `pthread_create` failure synchronous fallback).
- `host/web/lang/en.json` JSON parse & key match check for `0.3.9-b3` entries in `+page.svelte` and `about/+page.svelte`: **PASS** (`bad=0`).
- Visual inspection of `quickbar_pages_host_render.png`: English and Thai quick bar, adjuster, and finder all render cleanly within bounds with proper Thai vowel/tone placement and transparent outer regions. Error-note lines (`"Could not be saved"`, `"No analog picture to show it on"`) are not depicted in that PNG (tested in pixel harness above).
- Reference scan for removed entries (`analog.2`, `analog.3`, `bin/finder`, `bin/adjust`, `FINDER_ENTRY`, `ADJUST_ENTRY`): none remain outside `docs/tangzlol/evidence/` (historical review reports from phases 17–18).
- Timing check against `goggles_log_2026-12-22_excerpt.txt`:
  - `quickbar` OK → `closed`: `0.329 s` (`15:32:58.389`→`.718`), `0.339 s` (`15:33:33.668`→`34.007`), `0.269 s` (`15:34:34.327`→`.596`).
  - `quickbar` OK → `popup shown` / `popup in front`: `0.517 / 0.526 s`, `0.469 / 0.470 s`, `0.518 / 0.536 s`.
  - `adjust` last log → `closed`: `0.300 s`, `0.308 s`, `0.372 s`.
  - Matches `README.md:470-472` (`0.47 to 0.54 s`, `0.27 to 0.37 s`) and `ui.c:815` (`0.27 to 0.37 s`).

### NOT RUN
- `mods/analog/test/finder.test.ts` on Linux (including `pages_test.c` without Windows stub headers) — **NOT RUN**.
- `tsc`, `mods/ui/web` test suite, device tests, and NDK/Android arm64 build — **NOT RUN**.
- Hardware tests / timing on DJI Goggles 3 since `d1d722e6` — **NOT RUN**.
- Late-field claim in `mods/analog/README.md:450` (13 of 3582 clear fields, ≤ 0.5 ms) — not included in `goggles_log_2026-12-22_excerpt.txt` — **NOT RUN / unverified**.

---

## Findings

### MINOR

1. **[MINOR] `EVIOCGRAB` `EBUSY` race when `popup_close()` precedes `keys_close()`** — `device/lib/ui/ui.c:817-819` (with `device/lib/ui/ui.c:579`, `mods/analog/quickbar.c:434-435,453`).
   - Because `tg_ui_close()` now releases `popup.lock` inside `popup_close(ui)` before calling `keys_close(ui)` (which took 0.27–0.37 s in the 2026-12-22 goggles log), a popup launched immediately as the previous one closes (in particular `quickbar`'s `Search`, which launches `channels` / `analog.0 --entry-search` and then closes, or any popup launched via `tg ui`) can acquire `popup.lock` while the closing process still holds `EVIOCGRAB` on `event0`/`event3`.
   - `keys_open()` then fails `ioctl(EVIOCGRAB, 1)` with `EBUSY`, logs `"no grab on ..."`, and never retries. The new popup runs without `EVIOCGRAB` for its entire lifetime, relying only on `core.display`'s key filter (which still keeps buttons from `dji_glasses` while `g_popup_now == 1`, and `quickkey.c` checks `TG_FILE_POPUP_LOCK`, so no functional break was found with current consumers).
   - **Fix**: in `keys_open()`, retry `EVIOCGRAB` briefly on `EBUSY` (or retry lazily in `key_next()` once after `EBUSY`), or accept and document the downgrade to `core.display` filtering.

2. **[MINOR] Stale `errno` when `tone_print()` fails (and `close`/`unlink` in `tgc_write_atomic`)** — `mods/analog/adjust.c:33-40` (and pre-existing `device/runtime/common/tgc.c:94-99`).
   - In `save()`, if `tone_print(text, sizeof text, t) <= 0`, `errno` is not set by `tone_print()`, so `strerror(errno)` logs whatever stale value `errno` held.
   - Separately, in pre-existing `tgc_write_atomic()`, `close(fd)` and `unlink(tmp)` run before `return -1` without saving and restoring `errno`.
   - **Fix**: handle `n <= 0` separately in `save()` (log `"adjust: not saved: format failed"` without `strerror(errno)`), and optionally save/restore `errno` across `close`/`unlink` in `tgc_write_atomic()`.

3. **[MINOR] `adjust_finish()` skips final `tell(out)` on in-flight success and can race an immediate reopen** — `mods/analog/adjust.c:134-144`, `mods/analog/quickbar.c:453-454`.
   - If `adjust_page()` closes while `g_saving == 1` and the in-flight save succeeds inside `save_end(1)` (`g_unsaved == 0`), `adjust_finish()` returns without calling `tell(out)`. Unlike `adjust_page()` (`adjust.c:119-120`), if the viewer restarted between the change and the file landing, it keeps what it read from the old file. (Observed in `test_adjust.c` S4: `tell_in_finish=0`.)
   - Because `adjust_finish()` runs after `tg_ui_close()` has released both `popup.lock` and `EVIOCGRAB`, if flash is slow and the user immediately reopens `quickbar` → `Picture`, the old process's `save(&g_set)` / `tell(out)` can overlap with the new process's `tone_parse()` / `tell(out)` and briefly overwrite a newer file or live preview (per-PID temp file rename avoids corruption).
   - **Fix**: call `tell(out)` when `save_end(1) > 0` as well (if anything changed), and optionally guard `picture.conf` / document the brief reopen race.

4. **[MINOR] Pointer-equality cache for hint/note line and over-sized `memcpy`** — `mods/analog/adjust_draw.h:89,108-110`.
   - `if (keys == line) return;` compares string *pointers*, not contents. Works today because all callers pass string literals (`NULL`, `"Could not be saved"`, `"No analog picture to show it on"`), but breaks silently if a caller ever passes a formatted stack buffer or unpooled literal.
   - Line 89 calls `memcpy(drawn[i], now, sizeof now);`, copying uninitialized stack bytes past the NUL terminator into `drawn[i]` (safe for `strcmp`, but triggers uninitialized-read checks under sanitizers/Valgrind).
   - **Fix**: store `static char line[96];` and compare with `strcmp`; change line 89 to `memcpy(drawn[i], now, strlen(now) + 1);` (matching `quickbar.c:332`).

5. **[MINOR] `0.3.9-b2` web text says "fixed in 0.3.9-b3" before hardware verification** — `host/web/src/routes/+page.svelte:106`, `host/web/src/routes/about/+page.svelte:50`, `host/web/lang/en.json:919,1013`.
   - The `0.3.9-b3` entry directly above accurately states `"ความเร็วใหม่นี้ยังไม่ได้ลองบนแว่นจริง"` / `"the new speed has not been tried on real goggles"`, whereas the updated `0.3.9-b2` line says `"แก้ในรุ่น 0.3.9-b3"` / `"fixed in 0.3.9-b3"`.
   - **Fix**: soften to `"ปรับแก้ในรุ่น 0.3.9-b3 (ยังไม่ได้ลองบนแว่นจริง)"` / `"addressed in 0.3.9-b3 (not tried on real goggles yet)"`.

### NOTE

1. **[NOTE] Pre-existing `popup_open()` lock-unlink race** — `device/lib/ui/ui.c:281-287`, `device/core/display/display.c:323-336`.
   - Unlike `lease_take()` (`ui.c:520-533`), `popup_open()` does not verify `(st_dev, st_ino)` after `flock(LOCK_EX | LOCK_NB)`. Because `core.display`'s `lock_held(g_pop_lock, "popup")` unlinks an unlocked `popup.lock`, a popup opening at that exact instant can lock an unlinked inode and never be shown. Pre-existing from `d1d722e6`, only shifted in timing because `popup_close()` releases `popup.lock` sooner.

2. **[NOTE] Comment in `ui.c` states inferred cause as fact** — `device/lib/ui/ui.c:815-816`.
   - The comment writes `"the kernel gives the grabbed buttons back in its own time"` without qualifying it as inferred, whereas `mods/analog/README.md:471-472` correctly writes `"that most of it is the kernel giving back the grabbed buttons is inferred"`.

3. **[NOTE] Larger popup geometry, slide cost, HUD, and "No video signal"** — `mods/analog/quickbar.c:120-123`, `device/core/display/display.c:515,546-562,624-627`.
   - Popup is now `1624x236` (`x=148..1772, y=808..1044`, ~1.53 MB) vs `1624x168` (~1.09 MB, +40%). `core.display`'s 220 ms `slide_step()` and `popup_present()`'s `memcmp` scan touch ~40% more pixels during opening/updates; switching between quick bar, adjuster, and finder avoids closing, reopening, and re-sliding altogether.
   - DJI's `"No video signal"` (`y=678..842`, per `mods/analog/test/hud_test.c:210`) overlaps `POP_Y=808..842`; those rows are transparent (alpha 0) on the quick bar and adjuster, so it shows through visually (the old finder card already sat at `y=808..1044`). The reception HUD hides whenever `g_popup_now == 1`, unchanged.

4. **[NOTE] `nice -10` priority interaction** — `mods/analog/quickbar.c:394`, `mods/analog/view/view.c:60-64`, `mods/analog/view/radio.c:691`.
   - `setpriority(PRIO_PROCESS, 0, -10)` return value is unchecked (benign fallback to nice 0 if refused). No child processes are spawned. Picture/radio threads run `SCHED_FIFO` (pacer 37, cleaner/decoder/scaler 36, radio thread) and DJI's `dji_sys` runs `SCHED_FIFO` 19, all of which always preempt `SCHED_OTHER` nice `-10`. `adjust.c`'s writer thread inherits nice `-10` (short I/O-bound write). Normal-priority `SCHED_OTHER` threads (`dji_glasses` nice 0) share CPU with quick bar's brief draw/present work while the popup is open (idle close: 10 s bar, 30 s adjuster, 15 s no samples on finder).

5. **[NOTE] Benign `-Wformat-truncation` warning in `adjust_draw.h`** — `mods/analog/adjust_draw.h:96`.
   - GCC 16.2 `-Wall -Wextra` warns that `snprintf(s, 8, "%d", t->camera + 1)` could truncate for arbitrary `int` (`t->camera` is always `0..3`). `finder.test.ts:37` already passes `-Wno-format-truncation`.

6. **[NOTE] `pages_test.c` still unexecuted on Linux CI** — `mods/analog/test/finder.test.ts:35-41`.
   - Host-verified here with Windows stubs only; Linux CI execution remains required before promotion beyond a test page.

7. **[NOTE] `quickbar` state, `adjust.c` `W` thread safety, and `fresh()` sentinel** — `mods/analog/quickbar.c:356,366,437-455`, `mods/analog/adjust.c:43-72,118`, `mods/analog/tone.h:18-19`.
   - After `finder_page(ui)` or `adjust_page(ui)` returns, `quickbar.c` sets `close_after = 1` and breaks immediately without reading bar state again (`wipe(ui)` runs once before the page with no intermediate `tg_ui_present`, so no blank flash).
   - `W` access is race-free: `W.t` and `W.done = 0` are written before `pthread_create()`; worker only reads `W.t` and publishes `W.done` with `__ATOMIC_RELEASE`; main thread loads with `__ATOMIC_ACQUIRE` and joins before clearing `W.done` or reading `W.t` (`memcmp` at line 118). `sizeof(tone_file_t) == 16` with zero padding bytes.
   - Sentinel `"-"` in `fresh()` for `search_note`/`apply_note` does not collide with any current literal (`"OK?"`, `"Armed"`, `"Failed"`, `"Range"`).

8. **[NOTE] Licenses, versions, and test-page readiness** — `mods/analog/pages.h:1`, `mods/analog/test/pages_test.c:1`, `device/lib/ui/draw.c:700`, `mods/analog/mod.json:6,64-76,256-259`.
   - New files carry `SPDX-License-Identifier: AGPL-3.0-or-later`. `TZ_FORK_VERSION` and `mod.json` both say `"0.3.9-b3"`. `quickbar` links `quickbar.c`, `adjust.c`, `finder.c` with no external symbol collisions (`libs: ["m"]` kept for `lrintf`; bionic provides `pthread` in libc). Upgrading from `0.3.9-b2` cleanly drops the two hidden entries (`analog.2`, `analog.3`).

---

## Detailed answers to checklist items

1. **`ui.c` closing order & `popup_present`**:
   - Next-popup race: `popup_close()` unlinks `display/popup` while holding `popup.lock`, then closes `popup.lock`; `munmap`, `close(popup_fd)`, and `free(pop_last)` operate only on the unlinked inode/memory, safe against a new popup calling `O_CREAT | O_EXCL` on the same name. `popup_open()` failure when another app holds the lock leaves `popup_fd == -1` and `popup_lock == -1`, so `popup_close()` does not touch the holder's file. See NOTE 1 for the pre-existing `popup.lock` unlink race.
   - `core.display`'s `popup_poll()` / `popup_remove()`: safe. If `popup_poll()` runs between `unlink` and `close(popup_lock)`, it posts `popup_remove(g_pm)` and sets `g_pm = NULL`; if a new popup opens before `popup_poll()` runs, `stat(g_pop).st_ino != g_pm->ino` posts `popup_remove` for the old inode (keeping `g_pm->fd` open so the inode cannot be reused) before mapping the new file; `popup_remove()` executes before `popup_apply()` in the FIFO `g_uiq`, clearing `g_pop_have = 0`.
   - Keys between lock release and grab end: with `EVIOCGRAB` held, keys still go to the closing fd and are discarded (UI does not get them), though a popup launched immediately can hit `EBUSY` on `EVIOCGRAB` (MINOR 1). Where grab was refused (e.g. enforcing), `core.display` clears `g_popup_now` within 20 ms after `popup_lock` closes, so the UI gets keys once the card is gone.
   - Crash in between: kernel closes `popup.lock` (if still open) and `key_fd[]` automatically, releasing both lock and grab; `display/popup` is already unlinked.
   - Full-screen path & `popup_open()` failure paths: `popup_close()` is idempotent (`popup_fd == popup_lock == -1`, `popup_map == pop_last == NULL`, `popup == 0`). Falling back to full screen after a failed `popup_shown()` or `keys_open()` frees `pop_last`, clears `popup = 0`, resets `pushed = 0`, and enters `to_nv12`.
   - `popup_present()`: first frame works (even when completely transparent: `first == 1` writes all pixels and logs `"first popup frame"`); failed `malloc` leaves `pop_last == NULL` and passes `[0, h)` every frame until allocation succeeds, at which point `pop_last` syncs to the full card; `row0 == row1` skips `tg_popup_write_rows()`.
2. **`tg_popup_write_rows`**: Seqlock ordering (`seq + 1` with `RELEASE` fence before pixel writes, `next` with `RELEASE` store after `dx0..dy1`; `seq == 0` forces full frame; wraparound `0xfffffffe -> 2`; no-op restores `seq` with `RELEASE` and returns 0) and dirty rectangle bounds are intact. `tg_popup_write_card()` and `tg_popup_write()` delegate cleanly; all other callers are unchanged.
3. **`adjust.c`**: Every path (`save_begin`, `save_end`, `adjust_finish`, change while writing, failed save, close during save, `pthread_create` failure fallback, idle) behaves as intended and passed `test_adjust.c`. No data race on `W`. See MINOR 2 (`errno`) and MINOR 3 (`tell` on in-flight finish success and brief reopen race).
4. **Quick bar after page return & layout**: Closes immediately (`close_after = 1`), no bar state reused. `wipe(ui)` covers `[BAR_X, BAR_X+BAR_W) x [POP_Y, POP_Y+POP_H)` and `_Static_assert`s enforce containment. Idle times unchanged (10 s bar, 30 s adjuster, 15 s finder no-signal). See NOTE 3 for slide/HUD/`"No video signal"`.
5. **Drawing signatures (`fresh`, `drawn`)**: Every visual input to every tile in `quickbar.c` and `adjust_draw.h` is represented in the signature (verified statically and by `pages_test.c` + 188 extra checks in both languages). See MINOR 4 (`line` pointer compare and `memcpy` size) and NOTE 8 (sentinel `"-"`).
6. **`nice -10`**: Safe for `SCHED_FIFO` picture/radio/DJI threads (NOTE 4).
7. **Texts, versions, licenses, `docs/`**: `README.md` accurately distinguishes measured vs inferred timing. Versions and SPDX headers match. No stale `docs/` references outside `evidence/`. See MINOR 5 (`0.3.9-b2` `"fixed"` wording) and NOTE 2 (`ui.c` comment).
8. **Test-page build**: Nothing blocking found in `mod.json`, symbol linkage, or upgrade from `0.3.9-b2`; Linux CI (`pages_test.c`) and on-goggles timing are still pending.

CONDITIONAL PASS
