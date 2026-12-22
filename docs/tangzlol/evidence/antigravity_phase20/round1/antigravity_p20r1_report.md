# Antigravity Review — Phase 20 Round 1 (Tangzlol-FPV Mod 0.3.9-b4)

Reviewed commit: `c870347b` (`c870347b41ecfa5fea92d5490909296fb72d4496`), diff from `4d987182` (`changes_4d987182_to_c870347b.diff`, exact match to `git diff 4d987182..c870347b`).
Repository remained clean and read-only (`git status --short` empty); no installs, adb, USB access, pushes, or deploys were performed.

## Verification summary (what was run vs NOT RUN)

### Ran (host, Windows, `w64devkit` GCC, scratch folder outside repo)
- Diff verification: `changes_4d987182_to_c870347b.diff` equals `git diff 4d987182..c870347b` verbatim.
- `git diff d1d722e6..3efb47f1 -- mods/analog/stock_ui.c mods/analog/entry.c mods/analog/aircraft_switch.c device/core/display/` is empty (`0.3.9-b3` touched none of those boot-path files).
- Log timing analysis over `all_starts_lines.txt` (53 `loader[...]` starts, 42 with `analog was on last:`): verified counts, ranges, PID split, and `svc - ui` deltas.
- `host/web/lang/en.json` JSON parse and key check for all `0.3.9-b4` lines in `host/web/src/routes/+page.svelte` and `host/web/src/routes/about/+page.svelte`: **PASS** (`Total missing: 0`).
- Scratch C unit test (`scratch_p20r1.c`, `-O2 -Wall -Wextra -Werror -std=gnu11`) exercising verbatim extracted logic for:
  - `resume_now()` and `worker()` wait loop (`mods/analog/entry.c:48-53, 538-560`): **PASS** (also confirmed 760 ms settle after `ready_at=6240ms`, and premature warning at `t=29750ms` when `ready_at=29900ms`).
  - `watch_ready()` / `stock_ui_ready()` (`mods/analog/stock_ui.c:442-450`): **PASS** (including `g_ready==0`, `root==NULL`, focus on dialog, missing OSD child, and latch at `2`).
  - `keys_grab()` / `keys_close()` (`device/lib/ui/ui.c:573-586, 600-603`): **PASS** (two devices, `EBUSY` boundary at 2000 ms vs 2001 ms, single `'W'` log, bit clear on device 0 while device 1 stays busy, `grab_due = 0` on close, non-`EBUSY` `'I'` log).

### NOT RUN
- Full `mods/analog/test/entry_test.c` (requires Linux headers) — **NOT RUN**.
- `tsc`, the 438-test suite, `device/lib/ui/test/fork_version.test.ts`, Linux CI, and NDK/Android arm64 build — **NOT RUN**.
- Any test on real DJI Goggles 3 hardware for `0.3.9-b3` or `0.3.9-b4` — **NOT RUN**.

---

## Check 1 — Developer claims 1 to 3 against the logs

- **Claim 1 (mostly supported, with unverified pieces):**
  - Confirmed in `goggles_logs_excerpt.txt:234-266`: `23:25:23.035` (`key code 0x05`, `"handled in group", @, ZV902::Application`) occurred *before* the first popup (`23:25:25.456`), and `DriveKeyboardHitting` fired at `23:25:23.034/213` (`:128-129`). `quickbar` opened and closed 5 times (`:50-95`), confirming `popup.lock` was not stuck and `ui_busy` was absent (`mods/analog/view/quickkey.c:54-62`). `0.3.9-b3` did not modify any code running before `23:25:25` (`git diff d1d722e6..3efb47f1` on `stock_ui.c`, `entry.c`, `aircraft_switch.c`, `device/core/display/` is empty).
  - **Not verifiable from the provided files:** the adb grab / `popup.lock` check output and the `"focus path without DuOSD::View"` line at `23:25:23` are not in `goggles_logs_excerpt.txt`. Also lines `:234-268` are reformatted/summarized (`FOCUS DuGlobalDialogs::GlobalDialogLayer`).
  - **Extra observation:** `23:25:28.328 FOCUS DuGlobalDialogs::GlobalDialogLayer` appears 19 ms *after* `popup closed` (`23:25:28.309`), switching the handling group from `ZV902::Application` to `DuGlobalDialogs::GlobalDialogLayer`. `popup_apply` adds an enabled group (`device/core/display/display.c:522`, unlike overlay/badge at `:698, :850`) and `popup_remove` removes it (`:456`). Focus was already wrong before that popup, so `0.3.9-b3`'s closing order did not cause the initial failure, though a good-start trace after popup close should confirm `Focus` returns to `DuOSD::View`.
- **Claim 2 (verified):**
  - `all_starts_lines.txt` has 42 starts with `analog was on last:`; 39 had `UI layers:` before `starting the radio's service`, and 3 had analog first (all 3 are **cold boots**, `pid < 2500`):
    - `2026-12-11T11:48:15.940Z` pid `2350`: `ui=+6.058 s`, `was=+5.062 s`, `svc=+5.430 s` (`svc - ui = -0.628 s`; note the unusual 368 ms gap between `was` and `svc`).
    - `2026-12-21T13:15:16.348Z` pid `2378`: `ui=+5.103 s`, `was=+5.051 s`, `svc=+5.053 s` (`svc - ui = -0.050 s`).
    - `2026-12-22T16:22:32.314Z` pid `2398`: `ui=+6.106 s`, `was=+5.046 s`, `svc=+5.048 s` (`svc - ui = -1.058 s`).
  - A **4th** cold boot (`2026-12-21T10:31:01.421Z` pid `2374`) had `ui=+4.984 s`, `svc=+5.056 s` (`svc - ui = +0.072 s`). Because `updateFocus 35: focus on osd layer` came **0.430 s after** `UI layers:` in the good start `pid 2397` (`23:00:44.712` → `45.142`), `pid 2374` very likely also started analog before `updateFocus 35`.
  - Cold boots (`pid < 2500`, 13 starts): `UI layers:` ranged `3.933–6.106 s` (mean `4.553 s`), so 3/13 (23%) beat `UI layers:` and 4/13 were within `+0.072 s`. UI restarts (`pid >= 2500`, 29 starts): `3.279–4.368 s` (mean `3.771 s`).
  - In `pid 2398`, `OSDLayer changed ... true, true` and `updateFocus 35: focus on osd layer` are indeed absent from `goggles_logs_excerpt.txt:98-129`.
- **Claim 3 (`likely, not proven`) — assessment of alternatives:**
  - Analog's early start (`analog_view serve` runs `radio_load()` → `agent(0, AGENT_MS)` stopping `dji_sdrs_agent` at `mods/analog/view/load.c:406`) is a **plausible** cause, especially for suppressing `onSdrPairStateChanged 2` (`23:00:44.790`), `onSYSModeLevelChanged 1` (`45.073`), `onNoviceEvent 2` (`45.124`), `OSDLayer changed ... true, true` (`45.141`), and `updateFocus 35` (`45.142`). And the blind 5 s wait is upstream's too, so live `0.3.8` shares the race.
  - **Caveat (why it remains unproven):** in `pid 2398`, lines `98-117` match `pid 2397`'s `150-169` verbatim up to `DuNotificationView::HintWindowView` (`23:22:38.388` vs `23:00:44.677`), then *even* the lines that preceded `onSdrPairStateChanged 2` by 112 ms in `pid 2397` (`MenuEntranceLayer`, `HintWindowLayer ... true, false`, `OALayer/NotificationLayer/DrawerContainerLayer/BgLayer ... true, true`, `IdleManager.onBecomeBusy`) are missing from `:117-120`. And `ConnectedWithPC` appears at `23:22:38.872` without `EnterBusy 1` (while `pid 2397` logged `EnterBusy: ConnectedWithPC` at `23:00:45.340`, *after* `updateFocus 35`).
  - Alternative causes:
    - **`0.3.9-b3`:** unlikely (no boot-path changes).
    - **`core.display`:** unlikely (`background suppressed` ran at `23:22:41.476`, 3 s *after* `23:22:38.388`; `ui_tick` only reads `visible` and `Focus`).
    - **`stock_ui`:** unlikely (`the stock UI's O4 parts are hidden` ran at `23:22:38.677`, 0.29 s after `HintWindowView`, opacity only).
    - **Tutorial line (`23:22:35.928`, `0x73`):** `tutorial_clear` (`device/core/display/tutorial.h:19-26`) only zeroes uninitialized garbage at `+0x38` to avoid a crash; unlikely to suppress `MenuEntranceLayer`, but cannot be compared because `pid 2397`'s `tinkerglass.log` is not included.
    - **Install / USB / cold-boot timing (`ConnectedWithPC`, `dji_glasses` slowness):** cannot be ruled out yet — `pid 2398` reached `HintWindowView` at `+6.074 s` vs `+4.168 s` in `pid 2397`, and we don't know from the excerpt when `dji_sdrs_agent` actually stopped relative to `23:22:38.388`.
  - **What would tell them apart:** (1) inspect DJI `system.log` for the other three near/early starts (`2026-12-11` pid `2350`, `2026-12-21` pid `2378` and `2374`) for `MenuEntranceLayer`, `onSdrPairStateChanged 2`, `OSDLayer ... true, true`, and `updateFocus 35`; (2) compare `tinkerglass.log` (`tutorial's state pointer`) of good starts vs `pid 2398`, `pid 2398`'s `service.log` timestamps, the omitted `system.log` lines before `23:22:38.379`, and the exact `23:25:23` focus path; (3) test cold boots both USB-connected to PC and unplugged with analog delayed past `updateFocus 35`.

---

## Findings

### BLOCKER
None.

### MAJOR
None. (Armed O4 safety is preserved: `flying_step()` runs inside the wait loop at `mods/analog/entry.c:554` and `service.c:258` still refuses analog if `flying` exists. Thread ordering on `g_ready` uses release/acquire at `mods/analog/stock_ui.c:444, 447, 449, 629`.)

### MINOR

1. **[MINOR] `install()` failure or missing `libew_gls.so` leaves `g_ready == 0` forever (30 s wait + misleading warning)** — `mods/analog/aircraft_switch.c:357-369`, `mods/analog/stock_ui.c:443, 629`, `mods/analog/entry.c:558`.
   - `stock_ui_start(H)` is only called if `install(&s)` succeeds. If `install()` fails (e.g., symbol mismatch, layout check, `mprotect` failure) or `libew_gls.so` never loads within 40 s on fw 01.00.1600, `g_ready` remains `0`, so `stock_ui_ready()` stays `0`. `entry.c`'s worker waits the full 30 s, keeps `g_coming` set (Home shows amber `"Starting…"` for 30 s even though `g_display == NULL`), and logs `"DJI's UI has not come up in 30 s: analog starts all the same"`.
   - **Fix:** expose a small helper (e.g., `stock_ui_ready_skip()` storing `2` to `g_ready`) and call it when `install(&s)` returns `0` or `libew_gls.so` fails to load.

2. **[MINOR] Extending `g_coming` up to 35 s widens UI-faking side effects when `DuOSD::View` is unfocused** — `mods/analog/entry.c:173-178, 479-480, 549-566`, `mods/analog/aircraft_switch.c:210-244`, `mods/analog/stock_ui.c:217-226, 514-518`.
   - While `resume == 1` and `g_coming > 0`, `stock_ui_analog()` returns `1` for up to 30 s during the wait (plus up to 5 s after, clamped at `entry.c:560`). If a DJI dialog or menu stays open from boot (so `root->Focus` is not `DuOSD::View`):
     - **O4 aircraft armed during the wait:** `service.c:258` still refuses analog once started, **but** meanwhile `stock_ui_analog() == 1` hides O4 OSD elements (`stock_ui.c:488`) and `home_text()` overwrites `"O4 armed"` with `chan` and `"Starting…"` (`entry.c:173-178`) for up to 30 s.
     - **Aircraft chosen during the wait:** opening Select Aircraft itself keeps focus off `DuOSD::View`, so `leave_step()` does not run until the wait ends (up to 30 s). Then `service_resume()` runs first (`entry.c:561`), appends `set-mode analog` (harmless log noise because `leave_step()` appends `set-mode digital` right after at `:564` and `decide_service()` returns `S_DROP` at `:128`), and `g_coming` stays clamped to 5 s (`:560`), so switching to a different aircraft (`set_type`, `stock_ui.c:517`) can take up to `30 + 5 + 3 = 38 s`.
     - **ANALOG pressed during the wait:** `entry_step()` does not run in the wait loop; after > 5 s (`ENTER_FRESH_MS`), `analog-enter` goes stale and is ignored (`service_resume()` still resumes analog if `mode=1`, but does not open the channel list).
   - **Fix:** run `leave_step()` (or check `stock_ui_flying()` / `g_leave` to drop `g_coming` and clear `resume`) during the wait loop, and stop `g_coming` / show `"O4 armed"` when `stock_ui_flying()` is true.

3. **[MINOR] Settle count off-by-one and premature 30 s warning** — `mods/analog/entry.c:538-559`.
   - `ready++` counts observations after `usleep`, so 4 hits span `[750, 1000) ms` after `g_ready` becomes `2`, not a full 1000 ms (confirmed in `scratch_p20r1.c`: `ready_at=6240ms -> end=7000ms`, 760 ms elapsed).
   - `(i + 2) * POLL_MS == UI_WAIT_S * 1000 && !ready` fires at `i = 118` (`t = 29.75 s`) and uses exact equality `==`; if `stock_ui_ready()` turns `1` between `29.75` and `30.00 s`, the warning still logs `"has not come up in 30 s"` (confirmed: `ready_at=29900ms -> rf=1, warns=1 at t=29750ms`).
   - **Fix:** compare `ready > UI_SETTLE_MS / POLL_MS` (or track the round `ready` first became non-zero), and log `"has not come up"` *after* the loop exits if `!ready`.

4. **[MINOR] `README.md`, `entry.c` comment, and web wording inconsistencies** — `mods/analog/README.md:127-132`, `mods/analog/entry.c:50`, `mods/analog/stock_ui.c:440-441`, `host/web/src/routes/+page.svelte:95-96`, `host/web/src/routes/about/+page.svelte:42-43`, `host/web/lang/en.json:928-929, 1029-1030`.
   - `README.md:129`: `"three times longer than analog waited"` reads like `3×` longer (15 s) instead of `"on three occasions, longer than analog waited"`.
   - `README.md:129-130` (and `stock_ui.c:441`): says every button went to the unseen dialog layer; actually `23:25:23.035` went to `ZV902::Application`, and keys went to `DuGlobalDialogs::GlobalDialogLayer` from the first popup's end (`23:25:28.328`) onward.
   - `README.md:129` and `entry.c:50`: `"3.3 to 6.1 s"` is `core.display`'s `UI layers:` time (`3.279–6.106 s`), whereas `stock_ui_ready()` waits for `updateFocus 35` (~`0.43 s` later in `pid 2397`).
   - Web Thai/English: the `"แก้"` / `"Fixed"` bullet states the cause unconditionally (`"เพราะ analog เริ่มก่อนที่หน้าจอของ DJI จะพร้อม"` / `"because analog started before DJI's own screen was ready"`), contradicting the `"ยังไม่รู้"` / `"Not known yet"` bullet below that rightly calls it likely and unconfirmed. `"1 ถึง 2 วินาที"` / `"1 to 2 seconds later"` covers typical cold boots (`+0.7` to `+2.5 s` in the observed range; fastest UI restarts add `0 s`), though omits the 30 s timeout fallback.
   - **Fix:** soften the `"Fixed"` / `"แก้"` bullet to `"likely because..."` / `"น่าจะเป็นเพราะ..."` (and `"Changed"` or keep `"Fixed"` with the caveat inline); clarify `"on three occasions"` and the `ZV902::Application` vs `GlobalDialogLayer` split in `README.md`.

### NOTE

1. **[NOTE] `watch_ready` may trigger before `updateFocus 35` if `CoreGroup.Focus` matches `osd` during construction** — `mods/analog/stock_ui.c:445-450`.
   - In `pid 2397`, `MxFocus::FocusEngine.FocusChanged ... DuOSD::View` fired at `23:00:44.676` during layer setup and again at `23:00:45.141` (`updateFocus 35` at `45.142`, 466 ms later). `MxFocus::FocusEngine` is likely separate from `CoreGroup.Focus` (`root + 0x98`), and `UI_SETTLE_MS = 1000` covers 466 ms, but because `watch_ready` latches `g_ready = 2` on the first match, verify on goggles that `root + 0x98 == osd` does not happen early.
2. **[NOTE] `watch_ready` polling cost, duplicated offset, and `"last step"` comment** — `mods/analog/stock_ui.c:440, 442, 445-450`.
   - `watch_ready` calls `child(root, U.osd, 0)` on every `CoreRoot__DoesNeedUpdate` round while `g_ready == 1` (unlike `watch_aircraft`'s 250 ms throttle and `display.c`'s 1-in-3 cached `ui_tick`); harmless for ~12 children, trivial to throttle. `GROUP_FOCUS 0x98` duplicates `EW_GROUP_FOCUS 0x98` (`device/core/display/display.c:925`). `updateFocus 35` is the last focus/layer step, though `onConfirmSysmodeModuleState`, `OnSetIsNeedPasswordSetNovice`, and `EnterBusy: ConnectedWithPC` follow ~0.2 s later in `pid 2397`.
3. **[NOTE] `keys_grab` (Phase 19 Round 2 MINOR 1 & NOTE 1 done) — minor polish** — `device/lib/ui/ui.c:573-603`, `device/lib/ui/ui_internal.h:43-44`.
   - Uses `tgc_mono_ms()` (`CLOCK_BOOTTIME` / `CLOCK_MONOTONIC`, `device/runtime/common/tgc.c:205-213`), logs once after `> 2000 ms`, clears `ui->grab_due = 0` in `keys_close()` (and `grab_from` is reset whenever `!ui->grab_due`). Because `key_next()` only calls `keys_grab()` for bits still set in `grab_due` (`ui.c:611`), two devices can only share `grab_from` if both were `EBUSY` at `keys_open()`. Minor polish: the `'W'` log line does not name which device (`event0`/`event3`) remained busy (unlike `:585`), and retries continue at ~10/s per busy device after the warning.
4. **[NOTE] UI restart while service already runs, service self-restart, and boot time** — `mods/analog/entry.c:436-451, 511-520, 548-561`.
   - Service restart after crash (`S_RESUME` at `:436-442`) bypasses the wait loop as intended. On a UI restart while `analog_view serve` already runs, `service_runs()` clears `g_coming = 0` on round 0 and `service_resume()` returns early (`:515`); only `entry_step`/`leave_step`/`service_step` wait (typically 5 s, up to 30 s if focus stays off `DuOSD::View`). Pre-existing `unlink(g_cmd)` at `:516` can drop an external `analog.cmd` (e.g., from `channels`) written during that widened window if the service died meanwhile.
   - Estimated time to `starting the radio's service` on observed starts: `~+5.0 s` on UI restarts (`+0 s`), `~+5.75 s` on `pid 2397` (`+0.7 s`), `~+6.5 s` on `pid 2374` (`+1.5 s`), `~+7.5 s` on `pid 2350`/`2398` (`+2.5 s`), plus the existing radio-load/lock time; up to `+25 s` extra if `DuOSD::View` never focuses within 30 s.
5. **[NOTE] Versions** — `device/lib/ui/draw.c:700`, `mods/analog/mod.json:6`, `host/web/src/routes/+page.svelte:92`, `about/+page.svelte:24, 39`, `host/web/lang/en.json:926, 1027, 1032`, and `mods/analog/README.md:128` all agree on `0.3.9-b4`.

---

## Check 6 — Test page & requirements before the live site

**Does anything speak against a test page built from `c870347b`?**
No BLOCKER or MAJOR issues speak against a **test page** built from `c870347b` (ideally tighten the web `"Fixed"` / `"แก้"` causal wording and `README.md:129` first, or before any wider release). Live site should stay at `0.3.8` until verified.

**What must be shown on the goggles before the live site:**
1. **Linux CI green on `c870347b`** (or the follow-up commit fixing MINORs): specifically `entry.test.ts` (`entry_test.c`), `fork_version.test.ts`, and `0.3.9-b3`'s `finder.test.ts` / `pages_test.c` (still included here).
2. **Repeated cold power cycles with analog on last** (e.g., 10+ cold boots, both USB connected to PC and unplugged): menu buttons work every time; `tinkerglass.log` shows no 30 s timeout warning; log `UI layers:`, `updateFocus 35: focus on osd layer`, and `starting the radio's service` timestamps to confirm `watch_ready` does **not** fire before `updateFocus 35` and to measure pilot-visible boot-to-picture time.
3. **Good-start popup focus trace:** open and close `quickbar` on a normal start and verify in `system.log` that `Focus` returns to `DuOSD::View` (not `DuGlobalDialogs::GlobalDialogLayer`).
4. **Edge cases:** boot from analog with a DJI dialog/menu open immediately, and try picking an O4 aircraft during the wait; test UI restart while `analog_view serve` already runs; test bench arming of an O4 aircraft (props off) during the wait; test booting with analog off last (no extra delay).
5. **All remaining `0.3.9-b3` hardware checks** (quickbar → Picture / Lost drone speed, rapid presses, BACK, `quickbar` → `Search`/`channels` handoff, `tinkerglass.log` grab behavior, `picture.conf` persistence, live video/HUD regression check).
6. **Follow-up log forensics** on `2026-12-11` (`pid 2350`), `2026-12-21` (`pid 2378`, `2374`), `pid 2398` (omitted pre-`23:22:38.379` `system.log`, `service.log`, `23:25:23` focus path), and good starts' `tinkerglass.log` (`tutorial's state pointer`), to confirm or refine the root-cause claim before calling it `"Fixed"` on the live site.

CONDITIONAL PASS
