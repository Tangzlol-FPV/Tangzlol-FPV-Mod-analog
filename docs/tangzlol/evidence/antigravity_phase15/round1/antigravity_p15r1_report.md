# Antigravity Review — Phase 15 Round 1: Tangzlol-FPV Mod (analog 0.3.7, Goggles date after analog)

- **Scope:** Read-only independent review of `f11e624c..f46f3d22` (`repo/` at `f46f3d22`, `changes_f11e624c_to_f46f3d22.diff`) against `upstream_tinkerglass-mod-clock_README.md` and `upstream_tinkerglass-mod-clock_src_clock.c`.
- **Target:** Test page (not the live site) for hardware testing.
- **Repository modifications:** None. No installs, no `adb`, no USB access, no push/deploy.

## Test Execution Status

- **RUN (this host, Windows, Node v24.20.0):**
  - `node --test repo/host/core/test/clock.test.ts`: **7/7 pass** (fake `Device.sh`; does not simulate `wrapRc`/`parseRc`).
  - Independent payload byte verification in `node` for `1797748215` at `+420`, `-300`, `+300` (from `+330` truncation), and `1600000000` / `1797411323` UTC dates: **matches `dclock_test.c:42-47`**.
- **NOT RUN (no Linux `cc` / no WSL distro on this host):**
  - `mods/analog/test/dclock_test.c` (`dclock.test.ts`) — **NOT RUN**.
  - `mods/analog/test/gfsk_test.c` (`gfsk.test.ts`) — **NOT RUN**.
  - `mods/analog/test/service_test.c` (`service.test.ts`) — **NOT RUN**.
  - `./tg dev build` (NDK r27c) — **NOT RUN** (developer reported exit 0, `analog_view` 245352 bytes).
  - `lang-overlay`, `tsc` — **NOT RUN** (developer reported pass/clean).
  - Anything on Goggles 3 hardware (including `dji_services` vs ADB `u:r:su:s0`, power-off retention, `persist.sys.timezone`/`tm_gmtoff`, `duss_shell` behavior) — **NOT RUN**.

---

## Findings Summary

| Severity | Count | Summary |
|---|---:|---|
| BLOCKER | 0 | — |
| MAJOR | 3 | No `flock` serialization; `SIGTERM`/`SIGALRM` ignores cleanup + `service.c:327` post-`stop_apps()` spawn; `unlink(date.pending)` race on rapid analog re-entry |
| MINOR | 9 | Stalls web ~25–30 s while analog is on; stale 2026 boot time clears `date.pending`; `exit 0` breaks `wrapRc()`; old `analog_view` gives misleading error; fd hygiene in `dclock_after_gfsk()`; config restore error/write/fsync gaps; README/UI wording & premature "Host-tested only"; `date.status` logs input epoch not sent second; `run()`/`alarm()`/`dclock_pending()` edge cases; no recording/flying guard |
| NOTE | 5 | Cause inference & power-off unverified; SELinux domains; payload/timing/bionic/API details; AGPL attribution polish & `mod.json` source URL; static C test audit |

---

## Detailed Findings

### MAJOR

1. **[MAJOR] No `flock` serialization across concurrent `analog_view set-date` calls — can permanently overwrite `/data/dji/duss_shell.conf`**
   - **Location:** `mods/analog/view/dclock.c:223-258`, `mods/analog/view/dclock.c:267-276`, `mods/analog/view/dclock.c:309` (compare `upstream_tinkerglass-mod-clock_src_clock.c:447-450`).
   - **Origin:** Port omission (upstream takes an exclusive `flock(LOCK_EX)` in `main()` before `sync_clock()`).
   - **Detail:** `dclock_after_gfsk()` runs detached for up to ~74 s, so two `dclock_set()` calls can overlap (e.g., leave analog → click **Set clock** / connect web; rapid leave → re-enter → leave; or `analog_view stock` overlapping a prior detached child). If process B stats and reads `duss_shell.conf` after process A ran `duss_shell config 0 0 0x0e03 test diag`, process B saves A's temporary config and **writes it back over DJI's original config** on exit (or, if `had == 0` for A, B sees `had == 1` and recreates the temporary config after A unlinked it). Concurrent `drop_new_flocks()` calls can unlink the other process's active flock file, and concurrent `store()` calls collide on the single `date.status.tmp` path (`dclock.c:270`).
   - **Fix:** Hold an exclusive `flock()` on a lock file in `TZ_DATE_DIR` (e.g. `date.lock`) across config snapshot, `send_date()`, config restore, flock cleanup, `store()`, and conditional `unlink(TZ_DATE_PENDING)` (matching upstream `src/clock.c:447-450`).

2. **[MAJOR] Detached `analog_view set-date --wait` ignores `SIGTERM` (and `SIGALRM` skips cleanup); hangs `tgd` stop by 3 s and can leave `duss_shell.conf` overwritten and `duss_shell` orphaned; `service.c:327` also spawns it after `stop_apps()` scans `/proc`**
   - **Location:** `mods/analog/view/dclock.c:96,127-146,175,244,341`, `mods/analog/view/view.c:64-65,1041-1047`, `mods/analog/view/service.c:327`, `device/runtime/tgd/session.c:274-319`, `device/runtime/tgd/install.c:307-320,661-679` (compare `upstream_tinkerglass-mod-clock_src_clock.c:37-41,111-169,430-441`).
   - **Origin:** Port omission + interaction with `service.c:327` and `tgd`'s `stop_apps()`.
   - **Detail:**
     - `view.c:1041-1042` installs `on_signal()` (setting `g_exit = 1`), which `dclock.c` never reads. `run()` (`dclock.c:132,142`), `wait_agent()` (`dclock.c:96`), `send_date()` (`dclock.c:175`), and `dclock_set()` (`dclock.c:244`) all retry or ignore `EINTR`.
     - `tgd`'s `stop_apps()` (`session.c:288-315`) matches `/proc/<pid>/exe` under `/vendor/tinkerglass/`, sends `SIGTERM`, stalls **3 s** (`t >= 3000`), logs `ignored SIGTERM; killing it`, and sends `SIGKILL`.
     - `alarm()` (`dclock.c:341`) leaves `SIGALRM` at `SIG_DFL` (immediate terminate). If either `SIGKILL` or `SIGALRM` hits during `send_date()`, `duss_shell.conf` is **not** restored, new `/tmp/dji_mb_ctrl_*.flock` files stay behind, and the `duss_shell` child in its own process group (`setpgid(0, 0)`, `dclock.c:116`) is orphaned.
     - Separately, `service.c:327` calls `gfsk_back()` on `*stop` shutdown *after* `stop_apps()` has already snapshotted `/proc` and signaled `analog_view serve`. So stopping `tgd` while in analog (after 60 s) spawns a **brand-new** detached `analog_view set-date --wait` outside `stop_apps()`'s PID list: on `tgd uninstall`, `busy()` (`install.c:315`, `F_SETLEASE`) can mark the version directory busy (`left=1`); on `tgd power-off`, it runs `duss_shell config` right as the goggles shut down.
   - **Fix:** Block and handle `SIGTERM`/`SIGINT`/`SIGHUP`/`SIGALRM` (via a `sig_atomic_t` flag and `ppoll()`, mirroring upstream `src/clock.c:111-169,430-441`) so `dclock_set()` kills `-pid`, restores `duss_shell.conf`, cleans new flocks, and exits promptly within `stop_apps()`'s 3 s window. In `service.c:327`, avoid spawning a detached `set-date --wait` during shutdown when `power.req` / uninstall is in progress (or provide a flag/check so `uninstall` and `power-off` don't launch it after `stop_apps()`).

3. **[MAJOR] Race between in-flight `dclock_cli()` unlinking `date.pending` and re-entering analog (`gfsk_quiet()` / `dclock_pending()`)**
   - **Location:** `mods/analog/view/dclock.c:232,243-246,310-314`, `mods/analog/view/gfsk.c:37-40`.
   - **Origin:** New code.
   - **Detail:**
     - `dclock_set()` never re-checks `agent_state()` or `service.lock` after `wait_agent()` returns. If the user re-enters analog during `TZ_DATE_SETTLE_MS` (1.5 s) or retries, the stale detached child keeps running `duss_shell config`/`msg_send` while `gfsk_quiet()` is stopping `dji_gfsk_agent` and holding `gpio56` low.
     - Worse: if `dclock_cli()` receives `ok=1` right *after* a new `gfsk_quiet()` runs `dclock_pending()` and resets the chip, `dclock_cli()` executes `unlink(p)` (`dclock.c:313`). The module's time is lost again **and `date.pending` is gone**, so leaving the second analog session will not restore the date.
   - **Fix:** Write a monotonic token/counter (or read `inode` + `mtime`) from `date.pending` before calling `dclock_set()`, and unlink it (under the lock from Finding 1) only if it still matches. Re-check `agent_state() == "running"` (and optionally non-blocking `service.lock`) before each `send_date()` attempt.

---

### MINOR

4. **[MINOR] Web `afterConnect()` / `install()` / `setClock()` stalls ~25–30 s while analog is on**
   - **Location:** `mods/analog/view/dclock.c:232,243-246`, `host/core/src/clock.ts:36-41,56,64`, `host/web/src/lib/app.svelte.ts:467,803,914`.
   - **Origin:** New code (differs from upstream, which checks `agent_stopped()` and fails after 1 call, 7.4 s).
   - **Detail:** When `wait == 0` (all web calls), `dclock_set()` skips checking `init.svc.dji_gfsk_agent` and executes `duss_shell config` + whole-second wait + `msg_send` up to 3 times (`TZ_DATE_TRIES = 3`, `TZ_DATE_RETRY_MS = 1500`). Upstream measured 7.4 s per failed call while analog is on (`upstream_tinkerglass-mod-clock_README.md:60`), so plugging into USB while in analog hangs `afterConnect()` (`stage = "reading"`), `install()`, and `setClock()` for ~25–28 s and rewrites `duss_shell.conf` 3 times.
   - **Fix:** When `!wait`, check `agent_state()` up front and return immediately if `"stopped"` (`"DJI's 2.4 GHz agent is stopped (leave analog first)"`), and stop retrying when `agent_state()` reports `"stopped"`.

5. **[MINOR] `dclock_after_gfsk()` can write a stale 2026 boot time to GFSK and clear `date.pending`**
   - **Location:** `mods/analog/view/dclock.c:69-75,292-299,310-314`, `mods/analog/view/dclock.h:32`.
   - **Origin:** New code (`TZ_DATE_YEAR_MIN = 2024`).
   - **Detail:** `TZ_DATE_YEAR_MIN = 2024` rejects epoch-0 / 2020 defaults, but the measured wrong boot time (~11 Dec 2026) and `tgd`'s stale `state/clock` floor after powering off while in analog are both `>= 2024`. Entering and leaving analog before connecting the web will write that stale 2026 time into GFSK and delete `date.pending` (web connect will still fix it if > 30 s off, so impact is limited to clearing the pending marker early and persisting the stale floor instead of the boot default).
   - **Fix:** Document this limitation in `dclock.h`/`README.md` (no reliable way to distinguish a stale 2026 clock from a real one without an external time source).

6. **[MINOR] `exit 0` in `host/core/src/clock.ts:37` breaks `wrapRc()` / `parseRc()` on the skip path**
   - **Location:** `host/core/src/clock.ts:36-40`, `host/core/src/device.ts:32-38`, `host/web/src/lib/webadb.ts:114`, `host/cli/src/adb.ts:48`, `host/core/test/clock.test.ts:14`.
   - **Origin:** New code.
   - **Detail:** `wrapRc()` appends `; echo "__tg_rc=$?"` to every command. When `analog_view` is missing or `date.pending` is absent, `{ echo skipped; exit 0; }` exits the shell before `__tg_rc=` prints, so `parseRc()` returns `{ out: "skipped\n", code: -1 }`. It works today only because line 39 ignores `r.code`. `clock.test.ts:14` does not emulate `wrapRc`/`parseRc`, so it did not catch this.
   - **Fix:** Use `if [ -x ${ANALOG_VIEW} ] && ${when}; then ${ANALOG_VIEW} set-date --epoch=${Math.round(now())} --offset=${offsetMin}; else echo skipped; fi` and cover `wrapRc`/`parseRc` in `clock.test.ts`.

7. **[MINOR] Older `analog_view` (< 0.3.7) yields a misleading `"leave analog first"` error**
   - **Location:** `host/core/src/clock.ts:37-40`, `host/web/src/lib/app.svelte.ts:908`, `host/web/src/lib/components/Overview.svelte:312`, `host/web/lang/en.json:541`.
   - **Origin:** New code.
   - **Detail:** On goggles still running analog 0.3.5, `analog_view` exists and is executable; when the clock is > 30 s off, `analog_view set-date ...` ignores unknown positional args (`view.c:1058`), prints usage, and exits 2. `keepDate()` returns `false`, and the UI tells the user to leave analog when the real cause is an analog version without `set-date`.
   - **Fix:** Distinguish exit 2 / missing `ok=` output from `ok=0` (e.g., return `undefined` or a distinct status for unsupported `analog_view`, or check `set-date` support).

8. **[MINOR] `dclock_after_gfsk()` does not close inherited fds `>= 3` and can leave `FD_CLOEXEC` on fd 0/1/2**
   - **Location:** `mods/analog/view/dclock.c:339-340` (compare `mods/analog/entry.c:346`).
   - **Origin:** New code.
   - **Detail:** `service.c:229` opens `service.lock` with `O_CLOEXEC` and `entry.c:346` closed fds 3..1023 for `service`, so `service`'s path is mostly safe, but `analog_view stock` or future callers could leak non-`O_CLOEXEC` fds into the detached child and `duss_shell`. Also, if stdin/stdout/stderr were closed beforehand, `open("/dev/null", O_RDWR | O_CLOEXEC)` returns 0/1/2 and `dup2(null, null)` keeps `FD_CLOEXEC`, closing that fd on `execl`. If `open("/dev/null")` fails, fds 0/1/2 remain on the caller's log/pipe.
   - **Fix:** Open `/dev/null` without `O_CLOEXEC` (closing `null` only if `null > 2`), handle `open()` failure, and close fds 3..1023 before `execl` (as `entry.c:346` does).

9. **[MINOR] `dclock_set()` config restore error/write/fsync/ownership gaps**
   - **Location:** `mods/analog/view/dclock.c:233-255` (compare `upstream_tinkerglass-mod-clock_src_clock.c:256-268`).
   - **Origin:** Ported from upstream.
   - **Detail:**
     - `if (!ok && rc == 0)` (`dclock.c:254`) silently drops a config-restore failure when `send_date()` also failed.
     - `write()` (`dclock.c:252`) is not looped for short writes/`EINTR`, and `O_TRUNC` without `fsync` leaves a window where an error/power cut empties `duss_shell.conf`. (Reading `saved` at line 237 likewise does not loop on `EINTR`/short read.)
     - If `duss_shell config` unlinks and recreates `duss_shell.conf` rather than truncating it, `uid`/`gid` and `security.selinux` are not explicitly restored (upstream measured byte-for-byte + mode `0600` on fw 01.00.1600 from the mod; not verified from ADB `u:r:su:s0`).
   - **Fix:** Loop `read()`/`write()` handling `EINTR`, append restore errors even when `rc != 0`, and `fsync()` before `close()`. (Check `uid`/`gid`/xattr on hardware.)

10. **[MINOR] README / UI wording overstates testing and certainty, and omits failure modes**
    - **Location:** `mods/analog/README.md:313,317,320`, `host/web/src/lib/components/Overview.svelte:310-312`, `host/web/lang/en.json:539-541`.
    - **Origin:** New code.
    - **Detail:**
      - `README.md:320` claims `"Host-tested only; not yet tested on the goggles."`, but `dclock_test.c` and `gfsk_test.c` were **NOT RUN** (only mocked `clock.test.ts` ran).
      - `README.md:313` and `Overview.svelte:310` / `en.json:539` state as fact that holding the module in reset lost the time and that leaving analog restores it; upstream tested `tg reboot` without analog (not power-off or `gpio56` reset losing/restoring boot UTC).
      - `README.md:320` mentions only a power cut leaving `duss_shell.conf` overwritten; currently `tgd stop` / `uninstall` / `SIGALRM` / concurrent runs can too (Findings 1–2).
      - `Overview.svelte:310` / `en.json:539` says `"at every install"` (actually every ADB connection *and* install, `app.svelte.ts:467,803`, preexisting wording) and omits whole-hours-only truncation (e.g. UTC+5:30 → UTC+5; minor for UTC+7, relevant for English UI).
      - `Overview.svelte:312` / `en.json:541` hardcodes `"leave analog and set the clock again"` for all `kept === false` cases (including analog < 0.3.7, `dji_sys` refusals, year < 2024).
    - **Fix:** Qualify the cause as inferred until measured on goggles, correct `"Host-tested only"` until Linux C tests run, mention whole hours (and `"on every connection and install"`), and soften/broaden the `kept === false` hint.

11. **[MINOR] `dclock_cli()` logs input `epoch_ms / 1000` instead of the sent second, and does not verify `wall_ms()`**
    - **Location:** `mods/analog/view/dclock.c:231,306` (compare `upstream_tinkerglass-mod-clock_src_clock.c:199,281-291,455`).
    - **Origin:** Port simplification.
    - **Detail:** After `wait_agent()` + settle + retries, the sent second `(at + wait) / 1000` can be 2–17+ s ahead of `epoch_ms / 1000`, so `date.status` logs a stale `epoch=`. Also `dclock_set()` does not read back `wall_ms()` to verify `dji_sys` applied the time (upstream waits/checks within 2 s).
    - **Fix:** Output `*sent` from `dclock_set()` to `date.status`; for hardware testing, verify the goggles' `date`, `dji_sys` log, and post-reboot/power-off time directly.

12. **[MINOR] `run()`, `alarm()`, `send_date()`, `dclock_pending()`, and `gfsk.c` edge cases**
    - **Location:** `mods/analog/view/dclock.c:127-145,168-171,321-322,341`, `mods/analog/view/gfsk.c:38-43`.
    - **Origin:** Ported / new code.
    - **Detail:**
      - `run()` line 135 treats `read() == -1` with `errno == EINTR` as EOF (same as upstream).
      - `run()` lines 127,140: if output fills `out[4095]` (`used == n - 1`), `eof` remains 0, so it sends `SIGKILL` and reports `"timed out"` (same as upstream).
      - `alarm()` (`dclock.c:341`) evaluates to `(15000 + 1500 + 3 * (2 * 8000 + 1500)) / 1000 + 5 = 74 s`, omitting the up-to-`999 ms` whole-second wait per try (`3 * 1 s`). Worst non-timeout case (`config` 7.9 s + wait 1 s + `msg_send` 7.9 s, ×3 + 2×1.5 s retry + 16.5 s wait) is ~69.9 s, leaving ~4.1 s margin for polling/fork/exec jitter.
      - `send_date()` lines 168–171 does not retry if `duss_shell config` returns `Connection refused` (probably only writes the file; verify on hardware).
      - `dclock_pending()` lines 321–322 silently ignores `open()` failure without logging to `stderr`.
      - `gfsk.c:39-42`: if `dclock_pending()` runs and `pin(TG_GFSK_RESET, "0")` fails, `gfsk_back()` spawns `set-date --wait` needlessly even though reset was not pulled low (low risk, extra `duss_shell` call).
      - `host/web/src/lib/app.svelte.ts:467,803` / `host/core/src/clock.ts:59-65`: no recording/flying guard before `set-date` (upstream README line 26 warns not to sync while recording or flying; low risk on WebADB, possible on bench recording or armed O4 test over USB). Note: `host/core/src/clock.ts:37` already runs `TZ=UTC0 date` unconditionally when > 30 s off (preexisting).
    - **Fix:** Retry `read()` on `EINTR`; widen `alarm()` by e.g. `+15 s` (and handle `SIGALRM` via Finding 2); log `dclock_pending()` error; consider checking `flying` / recording before auto-syncing.

---

### NOTE

13. **[NOTE] Root-cause assessment (Check 1): consistent with public measurements, still inferred until measured on goggles**
    - `upstream_tinkerglass-mod-clock_README.md:6-8,46-47,59-64` confirms on Goggles 3 fw `01.00.1600` that `dji_sys` logs `TIME_SYNC: sync time to GFSK success` and `recover utc from GFSK success`, that time survives `tg reboot` (without analog), and that Analog FPV stops `init.svc.dji_gfsk_agent` (channel back within 0.9 s of leaving analog). Upstream explicitly notes **power-off was not tested** (only reboots).
    - In this repo, nothing else alters the system clock: `device/runtime/tgd/clock.c:24-56` only moves the kernel clock *up* to `state/clock` once at session start (`device/runtime/tgd/session.c:681`) and saves `state/clock` every 60 s (`session.c:717,732`). The web's `TZ=UTC0 date` (`host/core/src/clock.ts:61`) only sets Linux wall time and never writes GFSK. Grep of `device/` and `mods/analog/` found no other `settimeofday`/`clock_settime` calls.
    - That `gfsk_quiet()` pulling `gpio56` low wipes the nRF52810's time (causing ~11 Dec 2026 boots on 2026-12-16) and that `sys_event_set_date` restores it across power-offs are well-supported hypotheses, **not yet directly measured**.

14. **[NOTE] SELinux domains (`u:r:su:s0` vs `u:r:dji_services:s0`)**
    - On fw `01.00.1600`, both `tgd boot` (`device/runtime/tgd/session.c:664`) and ADB `connected()` (`host/core/src/selinux.ts:42-44`, `host/web/src/lib/webadb.ts:109`) switch SELinux to permissive, and both contexts are uid 0. Running `duss_shell` from `u:r:su:s0` under permissive SELinux is **not yet tested on hardware**.
    - If SELinux stays enforcing (unknown firmware), `afterConnect()` (`app.svelte.ts:467`) calls `keepClock(dev)` without `requirePermissive(dev)`; `keepClock` catches errors cleanly.

15. **[NOTE] Payload, timing, `zone`, `_GNU_SOURCE`, bionic, and `__system_property_get` verification (Checks 2 & 4)**
    - `dclock_payload()` (`dclock.c:69-87`): LE16 local year, month (1–12), day (1–31), hour, min, sec, LE16 offset minutes east of UTC. `(unsigned short)(short)offset_min` avoids signed right shift (cleaner than upstream `src/clock.c:93-94`). Whole-hour truncation toward zero (`offset_min / 60 * 60` in `dclock_set()`, `dclock.c:230`) matches upstream `whole_hours()`.
    - Timing (`dclock.c:173-176,224`): `since_ms = mono_ms()` is taken *before* `wait_agent()`, so `mono_ms() - since_ms` properly accounts for agent wait, settle delay, `duss_shell config`, and retries. `wait = (1000 - at % 1000) % 1000` sends `TZ_DATE_LEAD_MS` (200 ms) before the whole second `(at + wait) / 1000`.
    - `host/core/src/clock.ts:48`: `-new Date().getTimezoneOffset()` returns minutes east of UTC (e.g., UTC+7 → `+420`, UTC-5 → `-300`, UTC+0 → `-0` which formats as `"0"`). Quoting of constant paths and integer args is safe.
    - `_GNU_SOURCE` is defined before all includes (`dclock.c:4-6`). `__system_property_get` is included via `<sys/system_properties.h>` under `__ANDROID__` (`dclock.c:21-23`) and declared under `DCLOCK_HOST_TEST` (`dclock.c:30-33`); deprecated in API 26+ but exported in bionic `libc` and already used in `gfsk.c:29` and `load.c:257`. Developer confirmed `./tg dev build` exit 0 (NDK r27c).
    - **Check on hardware:** when `analog_view set-date --wait` runs without `--offset`, it uses `localtime_r()`'s `tm.tm_gmtoff` (`dclock.c:296-298`). Verify on hardware whether setting the zone via `sys_event_set_date` also updates `persist.sys.timezone` / `tm.tm_gmtoff`; otherwise leaving analog could revert the GFSK zone to UTC or the firmware default.

16. **[NOTE] Licence and attribution (Check 5)**
    - Both sides are `AGPL-3.0-or-later` (`upstream_tinkerglass-mod-clock_src_clock.c:1`, `repo/LICENSE`, `mods/analog/mod.json:15`, `mods/analog/view/dclock.c:1`, `mods/analog/view/dclock.h:1`).
    - Credit and upstream link are present in `dclock.h:11-13`, `dclock.c:2-3`, and `mods/analog/README.md:417`.
    - Minor polish: add the year/date (2026) in `dclock.c`/`dclock.h`'s modification notice per AGPL-3.0 §5(a). Before any live release, ensure `mods/analog/mod.json:16`'s source link (`tangzlol/main`) includes this code.

17. **[NOTE] Static audit of Linux C tests (Check 6 — NOT RUN)**
    - `mods/analog/test/dclock_test.c` (with `-O1 -Wall -Wextra -std=gnu11 -D_GNU_SOURCE -I device/sdk`): all headers, macros (`TZ_DATE_*` guarded by `#ifndef`), prototypes (`__system_property_get`), buffer sizes (`key[sizeof e->d_name + 2]` = 258; `t[310]` for `p[300]` + `".tmp"`), signedness, and fake `/bin/sh` script checks look clean. Expected runtime ~11–13 s (14 `send_date()` calls sleeping ~0.78 s each to align to the whole second), well under the 60 s timeout in `dclock.test.ts:26`. Likely to compile cleanly and pass on Linux.
    - `mods/analog/test/gfsk_test.c` (with `-O1 -Wall -Wextra -std=gnu11 -D_GNU_SOURCE`): includes `../view/gfsk.c` (which includes `dclock.h`), stubs `dclock_pending`/`dclock_after_gfsk`, forward-declares `at()`, resets counters in `fresh()`, and checks `g_resets_at_pending == '1'` before reset and `g_pending == 0` when agent stays. Likely to compile cleanly and pass on Linux.
    - **Coverage gaps in C tests:** `dclock_after_gfsk()` (`DCLOCK_NO_SPAWN 1`), concurrency, `SIGTERM`/`SIGALRM`, `config` failure, `msg_send` timeout, `wait_agent()` stopped→running transition, `wait=0` with stopped agent, no-arg `dclock_cli()` (`wall_ms`/`localtime_r`), and `dclock.c`+`gfsk.c` integration (`gfsk_test.c` stubs `dclock_*`; `service_test.c` stubs `gfsk_*`).

---

## Check 7: Should anything stop a test page (not the live site) for hardware testing now?

Nothing here should brick the goggles or permanently block a **single-owner, controlled test page** to verify the hardware hypothesis (whether `gpio56` reset loses GFSK time, whether `dclock.c` restores it across reboot and power-off from both `dji_services` and ADB `u:r:su:s0`, and whether `tm.tm_gmtoff` matches the configured zone). However, Findings 1–3 are **real data-loss/race bugs on `/data/dji/duss_shell.conf` and `date.pending`** and must be fixed (and the C tests run on Linux) before any live release or unattended use.

For the controlled test-page hardware run now:
1. Back up `/data/dji/duss_shell.conf` (and note its permissions/owner/SELinux label) and list `/tmp/dji_mb_ctrl_*.flock` before testing.
2. Install analog **0.3.7** (not 0.3.5) and wait ~20 s (or until `date.status` updates) after leaving analog before re-entering analog, clicking **Set clock**, stopping `tgd`, uninstalling, or powering off.
3. Verify `dji_sys` logs (`sync time to GFSK` / `recover utc from GFSK`), `date.status` (including `offset_minutes=`), `duss_shell.conf` byte-for-byte restoration, no leftover `.flock` files, both **reboot** and **power-off**, and both `dji_services` and ADB `u:r:su:s0` paths.
4. Fix Findings 1–4, 6–7, and 10, and run `dclock_test.c` + `gfsk_test.c` on Linux before promoting to the live site.

CONDITIONAL PASS
