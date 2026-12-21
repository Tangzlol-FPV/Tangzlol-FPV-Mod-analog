# Antigravity Review — Phase 15 Round 3: Tangzlol-FPV Mod (analog 0.3.7, Goggles date after analog)

- **Scope:** Read-only independent review of round-2 fixes `fe1aef23..847b90f6` (`changes_round2_fixes_fe1aef23_to_847b90f6.diff`) and surrounding context at `847b90f6` (`repo/`, `upstream_tinkerglass-mod-clock_*`).
- **Target:** Test page (not the live site) for hardware testing.
- **Repository modifications:** None. No installs, no `adb`, no USB access, no push/deploy.

## Test Execution Status

- **RUN (this host, Windows, Node):**
  - `node --test repo/host/core/test/clock.test.ts repo/host/web/test/lang-overlay.test.ts`: **12/12 pass** (9 `clock.test.ts` + 3 `lang-overlay.test.ts`; fake `Device.sh`, does not run `wrapRc`/`parseRc`).
- **NOT RUN (no Linux `cc` / no WSL distro installed on this host):**
  - `mods/analog/test/dclock_test.c` (`dclock.test.ts`) — **NOT RUN**.
  - `mods/analog/test/gfsk_test.c` (`gfsk.test.ts`) — **NOT RUN**.
  - `mods/analog/test/service_test.c` (`service.test.ts`) — **NOT RUN**.
  - `./tg dev build` (NDK) — **NOT RUN** (developer reported exit 0, no compiler warnings, `analog_view` 249808 bytes; existing code-size budget warning 3215317 > 3145728).
  - `tsc` — **NOT RUN** (developer reported clean).
  - Anything on Goggles 3 hardware — **NOT RUN**.

---

## Findings Summary

| Severity | Count | Summary |
|---|---:|---|
| BLOCKER | 0 | — |
| MAJOR | 0 | Round-2 MAJOR 1 (`sigprocmask` + `ppoll` + `LOCK_NB` + child reset) is fixed. |
| MINOR | 6 | `pending_token()` read-error handling + residual `date.pending` TOCTOU / unchecked `close` / dir `fsync`; inherited mask in `dclock_after_gfsk()` and `run()` child restoring `g_old` instead of `g_open`; `clock.ts` `"error="` edge on `ok=1` + non-zero exit, missing `2>&1` for CLI `adb`, and missing `wrapRc`/`parseRc` test; `dclock_set()` `touched` set before `send_date()`'s `g_stop` check / `drop_new_flocks` when `!touched` / `run()` `memmove` line split; `date.lock` wait without `alarm()` on web `set-date`; unchanged hardware-pending items (round-2 MINOR 10). |
| NOTE | 4 | Specific round-2 fix checks (`goto out`, `ppoll`/API 28, `LOCK_NB`, 4× `dclock_cli()`); static C test audit (**NOT RUN**) and coverage gaps; `mod.json:16` source link; `Overview.svelte`/`en.json` pointer to Logs. |

---

## 1. Round-2 Findings Status

| R2 # | Severity | Topic | Status | Verification (`847b90f6`) |
|---|---|---|---|---|
| 1 | MAJOR | Unblocked signals + check-then-sleep race in `dclock.c` | **FIXED** (minor note: MINOR 2) | `dclock_cli()` (`mods/analog/view/dclock.c:389-400`) resets `g_stop = 0`, blocks `SIGTERM`/`SIGINT`/`SIGHUP`/`SIGALRM` via `sigprocmask(SIG_BLOCK, &stops, &g_old)`, builds `g_open` by deleting those four from `g_old`, sets `g_masked = 1`, and installs `on_stop` (no `SA_RESTART`) saving `old_sa[4]`. `sleep_ms()` (`dclock.c:76`) and `run()` (`dclock.c:156`) use `ppoll(..., open_mask())` (`open_mask()` returns `NULL` for direct `dclock_set()` calls). `run()`'s child resets all four handlers to `SIG_DFL` and restores mask before `execv()` (`dclock.c:136-140`). `flock` uses `LOCK_EX \| LOCK_NB` + `sleep_ms(100)` (`dclock.c:411-416`). |
| 2 | MINOR | `date.pending` TOCTOU, non-atomic write / 0-byte mark, token uniqueness | **PARTLY FIXED** (MINOR 1) | `dclock_pending()` (`dclock.c:453-472`) adds 32-bit `/dev/urandom` hex (`"%lld %d %08x\n"`), writes `%s.%d.tmp`, calls `fsync(fd)`, and `rename()`s (unlinking temp on failure). `pending_token()` (`dclock.c:364-372`) + `had_mark` (`dclock.c:426,438-443`) clear an existing empty mark that stays empty after a successful set. Narrow TOCTOU between lines 438-439 and `unlink()` at line 442 remains open (no shared lock with `gfsk_quiet()`, disclosed by developer). |
| 3 | MINOR | `clock.ts` maps 0.3.7 pre-stdout failures to `undefined`; missing `wrapRc`/`parseRc` test | **PARTLY FIXED** (MINOR 3) | `host/core/src/clock.ts:47-52` returns `undefined` only when `r.out.trim() === "skipped"` or `(!ok && r.code === 2)`. Exit 1 / crash without `ok=` returns `{ kept: false, keepError }`. `clock.test.ts` still does not exercise `wrapRc`/`parseRc`. |
| 4 | MINOR | `verify()` stop message, `sent` init on out-of-range offset, scope | **FIXED** | `dclock.c:282` reports `"stopped by signal %d after the set"` if `sleep_ms()` aborts during readback. `dclock.c:297` (`dclock_set`) and `dclock.c:425` (`dclock_cli`) initialize `sent = epoch_ms / 1000` before range checks. (`verify()` still checks clock agreement, not GFSK chip persistence, as commented at `dclock.c:275`.) |
| 5 | MINOR | `lock_fd` leak on early returns; `date.lock` wait without `alarm()` on web | **PARTLY FIXED** (MINOR 5) | `out:` (`dclock.c:445-450`) closes `lock_fd` if `>= 0` on every early return (`dclock.c:409,414,422`) and normal exit. Web `set-date` still waits without `alarm()` for a concurrent detached `set-date --wait` (acceptable tradeoff). |
| 6 | MINOR | `run()` busy-loops on non-`EINTR` `poll` error; `memmove` line split | **PARTLY FIXED** (MINOR 4) | `dclock.c:157` breaks on `r < 0 && errno != EINTR` (treated as timeout). `dclock.c:160` `memmove` still drops the older half verbatim if output exceeds 4095 bytes (low priority). |
| 7 | MINOR | `dclock_set()` rewrites `conf` when `config` never ran; `close()` before `strerror()` | **FIXED** (tiny edge: MINOR 4) | `touched` (`dclock.c:313,318,323`) skips restore when `!agent_running(v)` aborts before `send_date()`. `why = errno;` (`dclock.c:326,331`) is saved before `close(fd)`, and `dclock.c:332` checks `close(fd) < 0 && restored` without clobbering an earlier error's `why`. |
| 8 | MINOR | `dclock_cli()` never restores signal handlers or resets `g_stop` | **FIXED** | `g_stop = 0` (`dclock.c:395`), `old_sa[4]` restored at `dclock.c:447`, `g_masked = 0` at `dclock.c:448`, `sigprocmask(SIG_SETMASK, &g_old, NULL)` at `dclock.c:449` (restoring `old_sa` before unblocking is the right order). |
| 9 | MINOR | Web Log omits `error=`; `dclock.h`/`mod.json` state inferred cause unconditionally | **FIXED** | `host/web/src/lib/app.svelte.ts:908` logs `r.keepError ?? "no reason given"` (keeping `DATE_STATUS`). `mods/analog/view/dclock.h:7` says `(inferred, not yet measured)` and `dclock.h:11` adds `December 2026`. `mods/analog/mod.json:23` says `(most likely)`. |
| 10 | MINOR | Hardware-pending items (`uid`/`gid`/SELinux, `config` retry, `gfsk.c:39`, recording/flying guard) | **NOT CHANGED** (MINOR 6) | Deferred pending Goggles 3 hardware measurements, as stated. |

---

## 2. Detailed Findings (`847b90f6`)

### MINOR

1. **`pending_token()` treats `read_all() < 0` as an empty mark; residual `date.pending` TOCTOU; unchecked `close()` / no parent-dir `fsync()`**
   - **Location:** `mods/analog/view/dclock.c:364-372`, `mods/analog/view/dclock.c:438-443`, `mods/analog/view/dclock.c:453-472`.
   - **Origin:** New tiny edge in round-2 fix for MINOR 2 (`pending_token()`), plus disclosed residual items.
   - **Detail:**
     - `pending_token()` (`dclock.c:368-371`) sets `out[k > 0 ? k : 0] = 0;` and returns `fd >= 0 ? 0 : -1;`. If `open()` succeeds and `read_all()` fails (`k < 0`, e.g. `EIO`), it returns `0` with `out = ""`, masquerading a read error as an empty mark. Two such errors (or an empty mark followed by a read error) would unlink `date.pending`.
     - Residual TOCTOU: `dclock_cli()` checks `pending_token(now_token)` + `agent_running(v)` (`dclock.c:438-439`) and then calls `unlink(p)` (`dclock.c:442`) with no shared lock against `gfsk_quiet()` calling `dclock_pending()`. Very narrow window (requires `agent_gone()` + `dclock_pending()` between lines 439 and 442), real but unlikely.
     - `dclock_pending()` (`dclock.c:464-467`) does not check `close(fd)` error (unlike `dclock_set()` at line 332) and does not `fsync()` the parent directory after `rename(t, p)` (so on first creation, a power cut before metadata commit could drop the new mark).
   - **Fix:** Change `dclock.c:371` to `return fd >= 0 && k >= 0 ? 0 : -1;`. In `dclock_pending()`, check `if (fd >= 0 && close(fd) < 0 && ok) ok = 0, why = errno;` and optionally `fsync()` the parent dir after `rename()`. For the TOCTOU, consider a short-lived lock file held only during `dclock_pending()` and lines 438-442 (never across `duss_shell`).

2. **`dclock_after_gfsk()` inherits `service`'s signal mask, and `run()`'s child restores `g_old` instead of `g_open`**
   - **Location:** `mods/analog/view/dclock.c:140`, `mods/analog/view/dclock.c:397-398`, `mods/analog/view/dclock.c:485-496`, `mods/analog/entry.c:338-348`.
   - **Origin:** Round-2 fix for MAJOR 1 (and preexisting `dclock_after_gfsk()` / `service_start()`).
   - **Detail:**
     - `entry.c:338-348` (`service_start()`) does not reset the signal mask before `execve(g_view, "serve", ...)`, and `dclock_after_gfsk()` (`dclock.c:485-496`) does not unblock `SIGTERM`/`SIGINT`/`SIGHUP`/`SIGALRM` before `execl(..., "set-date", "--wait")`.
     - Inside `dclock_cli()`'s waits, this is **safe**: `g_open` explicitly deletes all four signals from `g_old` (`dclock.c:397-398`), so `ppoll(..., &g_open)` still delivers them even if `dji_services` had them blocked.
     - However, (a) `alarm(TZ_DATE_ALARM_S)` cannot fire before `dclock_cli()` reaches `ppoll()` (e.g. if `view.c:1039` `settings_read()` hung), and (b) `run()`'s child (`duss_shell`, `dclock.c:140`) calls `sigprocmask(SIG_SETMASK, &g_old, NULL)`, so `duss_shell` inherits any blocked stop/alarm signals from `service` (parent still kills `-pid` with `SIGKILL` on timeout/stop).
   - **Fix:** In `dclock_after_gfsk()` before `execl()`, unblock `SIGTERM`/`SIGINT`/`SIGHUP`/`SIGALRM` with `sigprocmask`. In `run()` line 140, restore `&g_open` instead of `&g_old` so the four signals are always unblocked in `duss_shell`.

3. **`clock.ts` minor edge cases (`keepError: "error="`, CLI `adb` stderr separation) and missing `wrapRc`/`parseRc` test**
   - **Location:** `host/core/src/clock.ts:44-53`, `host/core/test/clock.test.ts:14`, `host/cli/src/adb.ts:48`, `host/web/src/lib/webadb.ts:114`.
   - **Origin:** Round-2 fix for MINOR 3.
   - **Detail:**
     - If `analog_view` prints `ok=1\nepoch=...\noffset_minutes=420\nerror=\n` (flushed at `dclock.c:435`) and then exits non-zero (e.g. killed by a pending signal at `dclock.c:449`), `why` is `""`, and `r.out.trim().split("\n").pop()` (`clock.ts:52`) yields `"error="` instead of `"exit <code>"`.
     - `clock.ts:45` does not redirect stderr (`2>&1`). WebUSB (`webadb.ts:114`, `noneProtocol`) merges stdout and stderr, so it sees `"set-date: ..."`; CLI `adb` (`adb.ts:48`) passes no `-T`/`2>&1`, so under `shell_v2` stderr goes to `r.err` instead of `r.out`, reducing pre-stdout errors to `"exit 1"`.
     - `clock.test.ts:14` still fakes `Device.sh` directly without running `wrapRc`/`parseRc`.
   - **Fix:** At `clock.ts:52`, skip a trailing `error=` line (e.g. `const last = r.out.trim().split("\n").filter((l) => l && !/^error=\s*$/.test(l)).pop();` or return `exit ${r.code}` when `ok?.[2] === "1"`). Append `2>&1` to the `analog_view set-date` command in `clock.ts:45`. Add a test passing output through `wrapRc`/`parseRc`.

4. **Small leftovers in `dclock_set()` and `run()`**
   - **Location:** `mods/analog/view/dclock.c:126`, `mods/analog/view/dclock.c:160`, `mods/analog/view/dclock.c:318`, `mods/analog/view/dclock.c:339`.
   - **Origin:** Round-2 fixes for MINOR 6 and MINOR 7.
   - **Detail:**
     - `touched = 1` (`dclock.c:318`) runs before `send_date()` calls `run(config, ...)` (which checks `if (g_stop)` at `dclock.c:126`). If `g_stop` arrived right before line 318 while `agent_running(v)` was still true, `duss_shell.conf` is needlessly rewritten even though `config` never ran (safe, just redundant).
     - `drop_new_flocks(tmp, before)` (`dclock.c:339`) still runs when `!touched`; guarding with `if (touched && listed)` avoids touching flocks created independently when we never ran `duss_shell`.
     - `run()`'s `memmove` (`dclock.c:160`) still drops the older half verbatim when output exceeds 4095 bytes (can split a line or drop an early error; very low priority).
   - **Fix:** Check `if (g_stop) { rc = fail(err, n, "stopped by signal %d", (int)g_stop); break; }` before `dclock.c:318`, and change line 339 to `if (touched && listed)`. Leave `memmove` unless large `duss_shell` output is seen in testing.

5. **`date.lock` contention still blocks web `set-date` with no `alarm()`**
   - **Location:** `mods/analog/view/dclock.c:411-416`, `mods/analog/view/dclock.c:493`.
   - **Origin:** Round-2 MINOR 5 (unchanged tradeoff).
   - **Detail:** If the user connects the web or clicks **Set clock** right after leaving analog while a detached `set-date --wait` holds `date.lock`, the web call polls `LOCK_NB` every 100 ms with no `alarm()` until the detached child exits (normally ~1–3 s, worst case ~73 s).
   - **Fix:** Acceptable as-is; optionally add a bounded wait or note in UI/logs if observed during testing.

6. **Unchanged round-1/2 items deferred pending hardware measurement**
   - **Location:** `mods/analog/view/dclock.c:198-200`, `mods/analog/view/dclock.c:328-332`, `mods/analog/view/gfsk.c:39-40`, `host/web/src/lib/app.svelte.ts:901-914`.
   - **Detail:** `duss_shell.conf` `uid`/`gid` and `security.selinux` label are not explicitly restored; `send_date()` does not retry `duss_shell config` on `Connection refused`; `gfsk.c:39` writes `date.pending` before `pin(TG_GFSK_RESET, "0")` succeeds; web `setClock`/`keepClock` has no recording/flying guard (preexisting `TZ=UTC0 date` behavior; avoid syncing while armed/recording).

---

## 3. Specific Checks & Static C Test Audit

### NOTE

7. **Changed C constructs verified statically**
   - **`goto out;` over declarations (`dclock.c:409,414,422`):** Jumps only over non-VLA scalar declarations (`const int had_mark` at line 426, `const int ok` at line 427), neither read after `out:`. Legal in C11 (§6.8.6.1) with no `-Wall -Wextra` warning. `rc` (line 404), `lock_fd` (line 406), `sigs`, `old_sa`, and `g_old` are all initialized before the first `goto out;`.
   - **`ppoll` on bionic / API level:** `host/cli/src/build.ts:17` sets `const API = 28;` (matching `device/sdk/tg.h:5`). `ppoll` has been in Android bionic since API 21, `_GNU_SOURCE` is defined at `dclock.c:6` before all headers, and `mods/screencast/bridge/screencast_bridge.c:1081` already uses `ppoll` in this repo.
   - **`LOCK_NB` loop (`dclock.c:411-416`):** Handles `EWOULDBLOCK` (equal to `EAGAIN` on Linux/Android) and `EINTR` with `sleep_ms(100)` (exits promptly on `g_stop` in `< 1 ms`, prints `"stopped while waiting for another set"`), and fails immediately on any other `errno` with `strerror(errno)`.
   - **Four in-process `dclock_cli()` calls (`dclock_test.c:137,140,150,154` + usage call at `161`):** Each call past arg parsing resets `g_stop = 0`, recomputes `g_old`/`g_open`, sets `g_masked = 1` then `0`, closes `lock_fd`, and restores `old_sa[4]` before `sigprocmask(SIG_SETMASK, &g_old, NULL)`. `dclock_test.c` exits with original signal handlers and mask intact, so `dclock.test.ts`'s 60 s timeout `SIGTERM` still works.
   - **`fflush(stdout)` (`dclock.c:435`):** Nice addition — ensures `ok=` reaches stdout before `store()`, `unlink()`, and restoring `g_old` (in case a pending signal hits `old_sa` at line 449).

8. **Static audit of Linux C tests (Check 3 — NOT RUN)**
   - `mods/analog/test/dclock_test.c` (compiled by `dclock.test.ts:18-21` with `-O1 -Wall -Wextra -std=gnu11 -D_GNU_SOURCE -I device/sdk`):
     - Headers, `_GNU_SOURCE` for `ppoll`/`pipe2`, `dclock.c` syntax (empty `if (!touched) {}`, comma expressions `restored = 0, why = errno;`, `old_sa[4]` initialized before `out:`), `token[64]` (max 43 bytes for `"%lld %d %08x\n"`), `t[320]` (vs `p[300]`, real path 42 bytes), `/dev/urandom` read into initialized `unsigned rnd = 0`, and `system(c) != 0` (`dclock_test.c:199`) all look clean.
     - Expected runtime stays ~11–18 s (under the 60 s timeout in `dclock.test.ts:26`). Likely compiles cleanly without warnings and passes on Linux.
     - **Coverage gaps (non-blocking for test page):** signal abort (`SIGTERM`/`SIGALRM` during `sleep_ms()`, `run()`, and `LOCK_NB` wait, verifying config restore, process-group kill, and mask/handler restore — run in a `fork()`ed child), `date.lock` contention/serialization, empty 0-byte `date.pending` clearing, `touched == 0` no-rewrite, `pending_token()` read error, `dclock_after_gfsk()`, `config` failure, `msg_send` timeout, `wait_agent()` transition, no-arg `dclock_cli()`, and checking `epoch=` in `cli_files()` (`dclock_test.c:159`).
   - `mods/analog/test/gfsk_test.c` and `mods/analog/test/service_test.c`: unchanged in `847b90f6`, and `dclock.h` signatures are unchanged; static assessment unchanged from round 2 (**NOT RUN**).

9. **UI log pointer (`Overview.svelte:312` / `en.json:541`)**
   - Both still say `"ดูเหตุผลใน Log"` / `"the reason is in Logs"`, which is now accurate because `app.svelte.ts:908` logs `r.keepError`. Showing `app.clock.keepError` inline is optional polish.

10. **Source link before live release**
    - Confirm `mods/analog/mod.json:16` (`links.source`) points to a branch/commit containing `847b90f6` (or the final reviewed commit) before promoting to the live site.

---

## 4. Test Page vs Live Site

Nothing in `847b90f6` stops deploying a **test page** (not the live site) for a Goggles 3 hardware test now. Round-2 MAJOR 1 is fixed, `clock.ts` and the web Log now surface pre-stdout and `error=` reasons, `dclock_pending()` writes atomically with random tokens, `lock_fd` and signal state are cleanly restored on every exit, and `dclock.h`/`mod.json` qualify the inferred cause.

For the test-page hardware run:
1. Back up `/data/dji/duss_shell.conf` (with mode, `uid`/`gid`, and `security.selinux` label) and list `/tmp/dji_mb_ctrl_*.flock` beforehand.
2. Test analog **0.3.7** (and optionally confirm 0.3.5 skips cleanly on the web). Avoid syncing while armed or recording.
3. Measure on Goggles 3: `dji_sys` logs (`sync time to GFSK` / `recover utc from GFSK`), `date.status` (`ok=1`, `epoch=`, `offset_minutes=`), `duss_shell.conf` bytes/mode/`uid`/`gid`/SELinux context, leftover `.flock` files, reboot and power-off retention, zone / `tm.tm_gmtoff` behavior, both `dji_services` and ADB paths, and whether `duss_shell config` ever returns `Connection refused`.

Before promoting to the live site:
1. Fix MINOR 1 (`pending_token()` `k >= 0`, `dclock_pending()` `close(fd)` check; decide on parent-dir `fsync` and narrow TOCTOU), MINOR 2 (unblock the four signals in `dclock_after_gfsk()` and restore `&g_open` in `run()` line 140), MINOR 3 (`clock.ts` `"error="` edge, `2>&1`, and `wrapRc`/`parseRc` test), and MINOR 4 (`g_stop` check before `touched = 1`, `if (touched && listed)`).
2. Compile and run `dclock_test.c`, `gfsk_test.c`, and `service_test.c` on Linux (ideally adding signal-abort, `LOCK_NB` contention, and empty-mark tests).
3. Fold Goggles 3 hardware findings (MINOR 6) and update `mods/analog/mod.json:16`, `dclock.h`, `mod.json:23`, and `README.md`.

CONDITIONAL PASS
