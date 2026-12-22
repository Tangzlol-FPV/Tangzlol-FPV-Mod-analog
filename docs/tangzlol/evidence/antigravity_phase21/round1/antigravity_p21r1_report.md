# Antigravity Review — Phase 21 Round 1 (Tangzlol-FPV Mod 0.3.9-b5)

Reviewed commit: `4355df0f` (`4355df0ffa8a4cc9237788d9a4dc563a1a9f5536`), candidate to replace live `0.3.8` (`924b47df`), incremental diff from `0ff1b40b` (`changes_0ff1b40b_to_4355df0f.diff`) and full diff from `924b47df` (`changes_live_to_4355df0f.diff`).
Repository stayed clean and read-only (`git status --short` empty); no installs, adb, USB access, pushes, or deploys were performed.

## Verification summary (executed vs NOT RUN)

### Ran (host, Windows, `w64devkit` GCC, Node, Python — scratch folder outside repo)
- `git status --short`, `git rev-parse HEAD` (`4355df0ffa8a4cc9237788d9a4dc563a1a9f5536`), `git diff --stat 0ff1b40b..4355df0f -- ':!docs/tangzlol/evidence/'` (8 files, +59/-126), `git diff --stat 924b47df..4355df0f` (69 files, +4028/-58), `git show 924b47df:mods/analog/view/settings.c` (rollback compatibility check).
- Scratch C harness (`p21r1_probe.c`, `-O2 -Wall -Wextra -Werror -std=gnu11`) exercising verbatim `ui_settled()`, `resume_now()`, the `worker()` wait loop (`mods/analog/entry.c:538-572`), and `watch_ready()` / `stock_ui_unknown()` / `stock_ui_start()` (`mods/analog/stock_ui.c:444-459, 638`): **PASS** (`ALL_P21R1_SCRATCH_TESTS_OK`; reproduced `stock_ui_start()` overwriting `READY_UNKNOWN` back to `READY_NO` -> `READY_YES`, `polls=1`).
- `mods/analog/test/finder_test.c` (`-O2 -Wall -Wextra -Werror -std=gnu11 -lm`): **PASS** (`finder: ok`).
- `mods/analog/test/tone_test.c` (`-O2 -Wall -Wextra -Werror -Wno-unused-function -std=gnu11 -I device/lib/ui -I device/sdk -lm`): **PASS** (`tone: ok`).
- `node --test device/lib/ui/test/fork_version.test.ts mods/analog/test/menu_entries.test.ts host/web/test/lang-overlay.test.ts`: **PASS** (7/7 pass, 0 fail).
- `python device/lib/ui/lang/gen_lang.py --check`: **PASS** (exit 0).
- Scratch Node script (`check_i18n.js`): parsed `host/web/lang/en.json` and checked all keys are used in their source files (**`TOTAL_KEYS=1012 UNUSED=0`**); verified every `0.3.9-b5` line in `host/web/src/routes/+page.svelte:92-101` and `host/web/src/routes/about/+page.svelte:24, 36-45` has a matching entry in `en.json` and matches verbatim between the two pages (TH and EN); checked `mods/analog/mod.json` config strings against `host/web/src/lib/mod-th.ts` (all new `signal_alarm` strings present; only pre-existing `picture_shape` option `"Native 2x"` absent).

### NOT RUN
- Linux-only C tests (`mods/analog/test/entry_test.c`, `hud_test.c`, `beeper_test.c`, `pages_test.c`) — no Linux headers on Windows — **NOT RUN**.
- `tsc`, full 438-test suite, Linux CI on `4355df0f`, static site build + built-site test, and Android NDK / `aarch64` build — **NOT RUN** (Linux CI results read from `docs/tangzlol/evidence/antigravity_phase17..19/linux_ci_2026-12-22.md` cover `b1`, `b2`, and `b3` only).
- NEON `picture_test.c` (no `qemu-aarch64` here) — **NOT RUN**.
- Any test on real DJI Goggles 3 hardware for `0.3.9-b5` (bench or flight) — **NOT RUN**.

---

## Check 1 — New changes (`0ff1b40b..4355df0f`)

### Phase 20 round 2 items
- **MINOR 1 (wait-exit log on early break and partial settle at 30 s) — Done.** `mods/analog/entry.c:538, 554-567`. `ui_settled(ready)` is shared between `resume_now()` and the log branch; the O4 break sets `o4 = 1; i++; break;`, so `i * POLL_MS` matches the slept duration and logs cleanly for all three outcomes (O4 `TG_INFO`, settled `TG_INFO`, timeout/partial settle `1 <= ready <= 4` `TG_WARN`). Verified in `p21r1_probe.c`.
- **MINOR 2 (`g_coming` after O4 break; `conf_set_mode` failure inversion) — Done** (microsecond residuals in NOTE 3 below). `mods/analog/entry.c:568-572` reads `chosen = access(g_leave, F_OK) == 0` before `leave_step()`, clears `g_coming = 0` when `o4 && !service_runs()`, and skips `service_resume()` when `chosen` is true.
- **NOTE 1 (stop 10 Hz `watch_ready` polling after wait) — Done on the normal path**, except when `stock_ui_unknown()` runs before `stock_ui_start()` (see MINOR 1 below).
- **NOTE 2 (leftover `"แก้"` in `about/+page.svelte:24`) — Done.** Replaced by the unified `0.3.9-b5` bullet without `"แก้"`.

### Every way out of the wait loop (`mods/analog/entry.c:555-572`)
1. `resume == 1`, UI settled (`!o4 && ui_settled(ready)` at `i >= 20`, 5.0 s or later): calls `stock_ui_unknown()`, logs `TG_INFO "DJI's UI is up: analog comes back %d ms after the start"`, checks `chosen`, runs `leave_step()`, clamps `g_coming` to `<= 20` (5 s), calls `service_resume()` if `!chosen`.
2. `resume == 1`, 30 s timeout (`i = 120`, `0 <= ready <= 4`, `!o4`): calls `stock_ui_unknown()`, logs `TG_WARN "DJI's UI has not come up in 30000 ms: analog starts all the same"`, checks `chosen`, runs `leave_step()`, `g_coming` is `20` (5 s), calls `service_resume()` if `!chosen`.
3. `resume == 1`, armed O4 or `g_leave` at `(i + 1) * POLL_MS >= 5000` (`o4 = 1`, `i++`): calls `stock_ui_unknown()`, logs `TG_INFO "the wait for DJI's UI ended after %d ms for an O4 aircraft"`, checks `chosen`, runs `leave_step()`, sets `g_coming = 0` if `!service_runs()`, skips `service_resume()` if `chosen`.
4. `resume == 0` (5.0 s, or O4 break at 5.0 s): calls `stock_ui_unknown()`, logs nothing, `g_coming` remains `0`, runs `leave_step()`, skips `service_resume()` if `chosen`.

---

## Check 2 — Combined diff against live `0.3.8` (`924b47df..4355df0f`)

- **HUD thread (`mods/analog/view/hud.c:251-270`):** runs `SCHED_OTHER` at nice 10, cleanly integrates HUD drawing (`hud_params` / `g3h_update_cache` / `hud_publish`), finder datagrams (`FINDER_SOCKET`), signal alarm (`alarm_look` / `alarm_sound` -> `BEEP_SOCKET`), and `TONE_SOCKET` polling inside `wait_quit()` (200 ms windows, non-blocking sends with `MSG_DONTWAIT | MSG_NOSIGNAL`). `hud_params()` runs even when `hud_side == Off`, so the signal alarm works with the HUD hidden. `alarm_reset()` runs while the finder is open, so closing the finder re-arms cleanly for 3 s. `tone_read()` (`mods/analog/view/view.c:1241`) runs before `scaler` and `hud_start()`, `scaler()` reads `hud_tone()` once per field (no mid-field tearing), and `hud.c:267` unlinks `TONE_SOCKET` before releasing `R.lock`.
- **Quick bar pages (`mods/analog/quickbar.c`, `finder.c`, `adjust.c`, `pages.h`, `device/lib/ui/ui.c`):** `POP_Y`/`POP_H` are statically asserted to enclose both page cards (`quickbar.c:120-123`); `wipe(ui)` clears between pages; `ui->pop_last` diffs changed rows cleanly; `tg_ui_close(ui)` unlinks the popup file and drops `popup.lock` before releasing grabbed keys or running `adjust_finish()`. `tgc_write_atomic()` uses PID-based `.tmp.<pid>` (`device/runtime/common/tgc.c:91`).
- **UI process beeper (`mods/analog/beeper.c`, `aircraft_switch.c:363`):** started only after `install(&s)` succeeds, calls `BuzzerManager::playBack` so the Sounds mod's `gs_buzzer_playback` wrapper applies when `"Apply to all sounds"` is on (`mods/sounds/sounds.c:96-105`), bounds every datagram to `<= 1000 ms` (`beep.h:22-32`), and plays only the newest waiting pattern (`dgram_newest()`).
- **Lifecycle check:**
  - *Start-up:* `tgd_tree_ensure()` (`device/runtime/tgd/tree.c:96-126`) creates `run/analog` and `data/analog`. `entry.c` waits for DJI's UI ready (5–30 s). `analog_view` calls `tone_read()` before starting `scaler` and `hud_start()`.
  - *Channel change:* `analog_view` restarts per tune; `hud_stop()` unlinks `TONE_SOCKET` before releasing `R.lock`; the new viewer reads `picture.conf` and binds `TONE_SOCKET` anew; if `adjust_page` finishes a save across the restart, `adjust.c:121` sends `tell(out)` again.
  - *Leaving analog:* `hud_stop()` withdraws the overlay and unlinks `TONE_SOCKET`. If `finder_page` is open, it shows `"Analog is not running"` after 1.5 s and closes after 15 s (or `BACK`). If `adjust_page` is open, `tell(out)` reports `"No analog picture to show it on"` and still saves `picture.conf`.
  - *Recording:* `field_tone()` runs before scaling (`view.c:278`), so recordings include adjusted brightness/contrast/colour. `mods/analog/README.md:272-274` documents 13/3582 clear fields late by `<= 0.5 ms` on the bench with settings + bar + recorder active (vs 0.15% in the 0.3.8 flight without them); settings' own share is not isolated.
  - *Sleep:* `stay_awake()` (`stock_ui.c:393-406`) holds `BUSY` while `on || g_coming > 0` (up to 35 s on `resume == 1`, cleared immediately on `o4 && !service_runs()`).
  - *Uninstall:* `device/runtime/tgd/install.c:683-697` removes `run/` (all sockets), keeps `config/analog.conf` and `data/analog/picture.conf` unless purged, and deletes all data on purge.
  - *Update from 0.3.8:* keeps `analog.conf` and `config/analog.conf`; missing `picture.conf` leaves the picture bit-for-bit identical to 0.3.8; missing `signal_alarm` defaults to `Soft` (on).
  - *Rollback to 0.3.8:* `924b47df:mods/analog/view/settings.c` ignores unknown key `signal_alarm`, `device/runtime/common/tgc.c:673` preserves unknown keys across config writes, and `0.3.8` never reads `picture.conf`. Both files remain harmless on disk.

---

## Check 3 — `mod.json` (`mods/analog/mod.json`)

- `version` (`"0.3.9-b5"`) matches `device/lib/ui/draw.c:700`; `build.bins.quickbar.src` and `menu` match `menu_entries.test.ts`; `signal_alarm` options (`Off`, `Soft`, `Loud`), default (`Soft`), and `live: true` match `mods/analog/view/settings.c:24,42,66` and `hud.c:252` (read every 1 s); all new `signal_alarm` labels/options/help are present in `host/web/src/lib/mod-th.ts:185-188`.
- Two small accuracy gaps remain (MINOR 2 and MINOR 3 below).

---

## Check 4 — Site entry (`+page.svelte`, `about/+page.svelte`, `host/web/lang/en.json`)

- All 1,012 keys in `host/web/lang/en.json` are used (`UNUSED=0`), `lang-overlay.test.ts` passes (3/3), and `+page.svelte:92-101` and `about/+page.svelte:36-45` match identically in Thai and English, with `about/+page.svelte:24` matching the unified entry.
- Wording inaccuracies / omissions for a live candidate are listed in MINOR 4 and MINOR 5 (and NOTE 5) below.

---

## Findings

### BLOCKER
None.

### MAJOR
None. (Armed O4 protection is preserved: `flying_step()` runs every round, `entry.c:562` exits at `>= 5 s` when armed, and `mods/analog/view/service.c:258` still refuses analog when `F.flying` exists.)

### MINOR

1. **`stock_ui_unknown()` called before `stock_ui_start()` is overwritten back to `READY_NO`** — `mods/analog/stock_ui.c:638` (with `mods/analog/entry.c:564`, `mods/analog/stock_ui.c:447-458`).
   - Reproduced in `p21r1_probe.c` (`REPRO_STOCK_UI_START_OVERWRITE: g_ready=2 polls=1`). If `entry.c` finishes its wait loop before `aircraft_switch.c:362` calls `stock_ui_start()` (any `!resume` start where `libew_gls.so` takes > 5 s to load, or a `resume` start where `libew_gls.so` loads between 30 s and 40 s), line 638 unconditionally writes `READY_NO`, re-enabling `watch_ready()`'s 10 Hz `child(root, U.osd, 0)` polling for the whole session even though `stock_ui_ready()` is never called again.
   - **Fix:** when `U.count && U.at && U.osd`, use `__atomic_compare_exchange_n` from `READY_UNSEEN` to `READY_NO` instead of an unconditional store (leaving `READY_UNKNOWN` intact); otherwise store `READY_UNKNOWN`.

2. **`mod.json` and `mod-th.ts` omit `"Apply to all sounds"` qualifier for `signal_alarm`** — `mods/analog/mod.json:185`, `host/web/src/lib/mod-th.ts:188` (carried over from Phase 17 Round 2 MINOR #1).
   - Both say `"The Sounds mod's volume and Off apply too."` / `"ความดังและการปิดเสียงของ mod Sounds มีผลด้วย"`, whereas `mods/sounds/sounds.c:97-105` and `mods/sounds/mod.json:36-41` only scale/mute `BuzzerManager::playBack` notes when `"Apply to all sounds"` (`all: true`, default) is enabled. The site entry (`+page.svelte:95`, `about/+page.svelte:39`) and `mods/analog/README.md:267-268` state this accurately.
   - **Fix:** qualify both strings with `"when its Apply to all sounds is on"` / `"เมื่อเปิด \"ใช้กับทุกเสียง\" ไว้"`.

3. **`mod.json` `capabilities` omits `Lost drone`, `Picture` / `picture.conf`, and waiting for DJI's UI at start** — `mods/analog/mod.json:35, 37`.
   - Line 35 still describes the quick bar only as `"band, channel, frequency and signal"`. Nothing in `capabilities` mentions brightness/contrast/colour adjustments saved in `picture.conf` (or waiting for DJI's UI focus on resume before taking the radio).
   - **Fix:** expand line 35 (or add a capability line) to cover the quick bar's `Lost drone` finder and `Picture` settings (saved in `picture.conf`), and optionally mention waiting for DJI's UI focus before resuming analog on start.

4. **Site entry overstates quick-bar speed and omits `"not timed yet"`** — `host/web/src/routes/+page.svelte:98-99`, `host/web/src/routes/about/+page.svelte:42-43`, `host/web/lang/en.json:914-915, 998-999`.
   - Says `"แถบเมนูที่ดันจอยขึ้นเปิดและปิดเร็วขึ้นด้วย"` / `"The menu bar of the joystick's up also opens and closes faster."` What `0.3.9-b3` actually sped up is switching *inside* the bar to `Picture` and `Lost drone`, taking the card off screen before closing/saving, and partial tile redraws — not launching the bar from joystick up (`quickkey.c` -> `core.menu` -> spawn `quickbar`). Per `mods/analog/README.md:297`, it has not been timed on the goggles yet, and `"Not known yet"` omits that. (English phrasing `"The menu bar of the joystick's up"` is also awkward.)
   - **Fix:** clarify that opening `Picture`/`Lost drone` from the quick bar and closing the bar are faster, and state in `"Not known yet"` that the speed has not been timed on real goggles.

5. **Site entry accuracy/test-guidance gaps for a live release** — `host/web/src/routes/+page.svelte:98-99, 101`, `host/web/src/routes/about/+page.svelte:42-43, 45`, `host/web/lang/en.json:914-916, 998-1000`.
   - `"1 ถึง 3 วินาที"` / `"1 to 3 seconds later"`: with UI layers ready at 3.3–6.1 s (`mods/analog/README.md:226`) and `UI_SETTLE_MS = 1000`, fast starts still resume at 5.0 s (0 s later), and a 6.1 s start resumes around 7.25 s (~2.25 s later). `"0 to ~3 seconds"` / `"up to about 3 seconds later"` is more accurate.
   - `"Not known yet"` says `"tried on real goggles on the bench and working"` under the `0.3.9-b5` heading without clarifying that `0.3.9-b5` itself has not been tested yet (`b1`, `b2`, and `b4` were tried separately on the bench; `b3` was not timed and had dead buttons until `b4`). Also, when telling users to power-cycle if menu buttons stay dead, it drops `b4`'s request to report it (leave goggles on / tell Tangzlol_FPV).
   - `"Help test"` tells testers to `"fly and listen..."` on an unflown build without suggesting checking the alarm on the ground first (as `b1` did), and omits checking `Picture` (OSD stability, values kept after reboot) and quick-bar responsiveness.
   - **Fix:** update these three sentences before publishing live (and reflect actual `0.3.9-b5` bench/flight results once run).

### NOTE

1. **Misleading `"DJI's UI is up"` log when `READY_UNKNOWN` triggers early exit** — `mods/analog/entry.c:566`, `mods/analog/stock_ui.c:446, 638`, `mods/analog/aircraft_switch.c:364`. If `install()` fails or `U.count`/`U.at`/`U.osd` are missing, `stock_ui_unknown()` causes `stock_ui_ready()` to return `1`, so after 5 looks `entry.c:566` logs `TG_INFO "DJI's UI is up: analog comes back 5000 ms after the start"` even though UI readiness was unknown. Functionally harmless; returning the `READY_*` enum would let the log distinguish `unknown` from `settled`.
2. **Microsecond `g_leave` windows after the wait loop** — `mods/analog/entry.c:562, 568-572`. If `g_leave` appears between lines 562 and 568, `o4` is `0` so `g_coming` stays clamped to 5 s instead of `0` (`service_resume()` is still skipped). If it appears between 568 and 569, `leave_step()` writes `"set-mode digital"` and `service_resume()` unlinks `g_cmd` (only resumes analog if `conf_set_mode()` also failed). Optional fix: have `leave_step()` return whether it consumed `g_leave`, use `const int chosen = leave_step();`, and clear `g_coming` when `(o4 || chosen) && !service_runs()`.
3. **Boot-armed O4 brief `service.lock` blip** — `mods/analog/entry.c:565, 571-572`, `mods/analog/view/service.c:258`. When `resume == 1` and `stock_ui_flying() == 1` at 5 s (`chosen == 0`), `g_coming` clears to `0` (Home shows `"O4 armed"` right away), then `service_resume()` still appends `set-mode analog` and `service_step()` spawns `analog_view serve`, which immediately refuses at `service.c:258` and calls `forget_mode()`. Safe (same gate as `0.3.8`).
4. **Socket cleanup on `beeper.c` error & default `signal_alarm=Soft` on upgrade** — `mods/analog/beeper.c:48-50` closes `fd` without calling `dgram_unlink(BEEP_SOCKET)` on poll error (harmless; the next `beeper_start()` unlinks and rebinds it). `mods/analog/view/settings.c:42` and `mod.json:178` enable `signal_alarm=Soft` by default for users upgrading from `0.3.8` (documented on the site; silenced if Sounds mod has `Off` + `Apply to all sounds`). Accepted Phase 19 residuals remain unchanged (`adjust.c:135-146` reopen-during-flash-write stale read, `device/lib/ui/ui.c:608-611` `keys_grab()` `EBUSY` retry).
5. **Finder Left/Middle/Right requires all four antennas; pre-existing `"Native 2x"`** — `mods/analog/finder.h:93` only supplies side bars when `f->last.four` is true (worth a brief parenthetical in the site entry). `mod.json`'s `picture_shape` option `"Native 2x"` (from `0.3.8`) has no entry in `host/web/src/lib/mod-th.ts`. `docs/tangzlol/DEPLOY.md:166-172` stops at `0.3.9-b4` as expected before `b5` is deployed.

---

## Check 5 — Before live site vs may stay open

### Must be shown before publishing to the live site
1. **Linux CI passing on `4355df0f` (or the follow-up commit fixing the MINORs):** full `build` job covering `entry_test.c`, `hud_test.c`, `beeper_test.c`, `pages_test.c`, `tone_test.c`, `finder_test.c`, `picture_test.c`, `fork_version.test.ts`, `menu_entries.test.ts`, `lang-overlay.test.ts`, device build, and static site build/tests.
2. **Fix or explicitly resolve MINOR 1–5** (`stock_ui.c:638` CAS guard, `mod.json:185`/`mod-th.ts:188`, `mod.json:35`, and the site entry wording in `+page.svelte`, `about/+page.svelte`, `en.json`). Note that `draw.c:700` and `mod.json:6` must stay identical if the version string changes for live release.
3. **Bench verification of the exact combined build (`0.3.9-b5`) on DJI Goggles 3 (fw `01.00.1600`):**
   - Multiple cold power cycles with analog on last, checking `tinkerglass.log` for the new `entry.c:565-567` wait-exit lines against `core.display` `UI layers:` / DJI `updateFocus 35`, with no dead menu buttons.
   - Quick bar -> `Picture` (rapid keys, immediate `BACK`, `picture.conf` kept across reboot) and -> `Lost drone` (`OK`/`LEFT`/`BACK`) and -> `Search` (`channels`) handoff, checking `tinkerglass.log` for clean button grab release / no stuck keys.
   - O4 exit during the start wait (armed O4 aircraft and choosing an aircraft in Select Aircraft) verifying `"O4 armed"` and clean digital switch.
   - Ground check of `Signal alarm` (`Soft`/`Loud`/`Off`) + Sounds mod interaction (`all: true` vs `all: false` / `Off`).
4. **Owner flight test** on this combined build, checking `radio.log` for late rows/sync/CPU headroom (with non-zero `Picture` settings, recording, HUD, and signal alarm active), OSD stability, and alarm behavior in real range loss.

### May stay open and be disclosed on the live site
- Fine-tuning alarm timing and loudness across VTX powers, distances, and environments (alarm is a helper, not a guarantee).
- Real-world usefulness of the finder's Left/Middle/Right bars (plus same-channel transmitter interference, FC low-power-when-disarmed range reduction, and 4-antenna requirement for side bars).
- PAL camera testing (still untested).
- Date write-back into the 2.4 GHz module when sleep fails (still never observed to run on real goggles, inherited from `0.3.8`).
- Long-term / multi-unit confirmation that waiting for DJI's UI eliminates the dead-buttons issue (cause is likely, not proven; rare occurrences may still need a power cycle).
- Isolated CPU/timing share of `field_tone` vs bar vs recorder, NEON `picture_test.c` under `qemu-aarch64`, and rare `keys_grab()` `EBUSY` / UI-restart-with-running-service edge cases.

CONDITIONAL PASS
