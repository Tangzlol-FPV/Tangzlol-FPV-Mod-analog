# Antigravity Review — Phase 15 Round 2: Tangzlol-FPV Mod (analog 0.3.7, Goggles date after analog)

- **Scope:** Read-only independent review of round-1 fixes `c170c870..fe1aef23` (`changes_round1_fixes_c170c870_to_fe1aef23.diff`) and full context at `fe1aef23` (`repo/`, `changes_whole_f11e624c_to_fe1aef23.diff`, `upstream_tinkerglass-mod-clock_*`).
- **Target:** Test page (not the live site) for hardware testing.
- **Repository modifications:** None. No installs, no `adb`, no USB access, no push/deploy.

## Test Execution Status

- **RUN (this host, Windows, Node v24.20.0):**
  - `node --test repo/host/core/test/clock.test.ts`: **8/8 pass** (fake `Device.sh`; does not run `wrapRc`/`parseRc`).
  - `node --test repo/host/web/test/lang-overlay.test.ts`: **3/3 pass**.
- **NOT RUN (no Linux `cc` / no WSL distro installed on this host):**
  - `mods/analog/test/dclock_test.c` (`dclock.test.ts`) — **NOT RUN**.
  - `mods/analog/test/gfsk_test.c` (`gfsk.test.ts`) — **NOT RUN**.
  - `mods/analog/test/service_test.c` (`service.test.ts`) — **NOT RUN**.
  - `./tg dev build` (NDK r27c) — **NOT RUN** (developer reported exit 0, `analog_view` 248936 bytes).
  - `tsc` — **NOT RUN** (developer reported clean).
  - Anything on Goggles 3 hardware — **NOT RUN**.

---

## Findings Summary

| Severity | Count | Summary |
|---|---:|---|
| BLOCKER | 0 | — |
| MAJOR | 1 | `dclock.c` handles `SIGTERM`/`SIGALRM` without `sigprocmask` + `ppoll`: a signal arriving before `poll()` / `nanosleep()` / `flock()` is missed for up to 8 s (exceeding `tgd`'s 3 s `SIGKILL` window) |
| MINOR | 9 | Residual `date.pending` TOCTOU & un-synced 0-byte permanent mark; `clock.ts` maps 0.3.7 pre-stdout errors to "not tried"; `verify()` limits & `g_stop`/out-of-range `sent` quirks; `date.lock` wait latency & leaked `lock_fd` on early return; `run()` `poll` error busy-loop & `memmove` line truncation; `dclock_set()` rewrites `conf` when `config` never ran & `close()` before `strerror()`; `dclock_cli()` signal handlers never restored / `g_stop` never reset (host test hazard); `Overview.svelte`/Log error text & minor `dclock.h`/`mod.json` wording; unchanged hardware-pending items (`uid`/`gid`/xattr, `config` retry, `gfsk.c:39`, recording/flying guard) |
| NOTE | 4 | `gfsk_back(0)` paths verified; `dclock_after_gfsk()` detached child & `alarm(100)` verified; static C test audit (`dclock_test.c`, `gfsk_test.c`, `service_test.c` — NOT RUN); licence/attribution & `mod.json` source link |

---

## 1. Round-1 Findings Status

| R1 # | Severity | Topic | Status | Evidence (`fe1aef23`) |
|---|---|---|---|---|
| 1 | MAJOR | No `flock` serialization | **FIXED** (caveat: MINOR 5) | `dclock.c:379-391,418` holds `flock(LOCK_EX)` on `date.lock` (`dclock.h:49`) from before `pending_token()` / `dclock_set()` through `store()` and conditional `unlink()`. `store()` (`dclock.c:339`) also includes `getpid()` in the temp filename. |
| 2 | MAJOR | `SIGTERM`/`SIGALRM` skip cleanup; `service.c:327` post-`stop_apps()` spawn | **PARTLY FIXED** (residual race: MAJOR 1) | `service.c:327` now calls `gfsk_back(!*stop)` (`gfsk.h:12`, `gfsk.c:49-51`); stopping sessions spawn nothing and leave `date.pending`. `dclock_cli()` (`dclock.c:371-376`) installs `on_stop` without `SA_RESTART` for `SIGTERM`/`SIGINT`/`SIGHUP`/`SIGALRM`, and `sleep_ms()`/`wait_agent()`/`run()`/retries check `g_stop`. However, signals are **not** blocked with `sigprocmask` + `ppoll`, leaving a check-then-sleep race (see MAJOR 1). |
| 3 | MAJOR | `unlink(date.pending)` race on rapid analog re-entry | **FIXED** (narrow residual TOCTOU & 0-byte edge: MINOR 2) | `dclock_pending()` (`dclock.c:425`) writes `"<wall_ms> <pid>\n"`. `dclock_set()` checks `agent_running(v)` before each try (`dclock.c:305`). `dclock_cli()` compares `token` vs `now_token` and checks `agent_running(v)` before `unlink()` (`dclock.c:400,411,413-417`). |
| 4 | MINOR | Web stalls ~25–30 s while analog is on | **FIXED** | `dclock.c:290-291` checks `!wait && !agent_running(v)` up front and returns immediately with nothing sent (`dclock_test.c:105-107`). |
| 5 | MINOR | Stale 2026 boot time clears `date.pending` | **FIXED** (documented) | Documented in `dclock.h:59-60` and `mods/analog/README.md:322-324`. |
| 6 | MINOR | `exit 0` breaks `wrapRc()` / `parseRc()` | **FIXED** (minor test gap) | `host/core/src/clock.ts:38` uses `if ...; then ...; else echo skipped; fi`. `clock.test.ts:60` checks `doesNotMatch(cmds[2], /exit/)` (still does not run `wrapRc`/`parseRc` directly in the fake). |
| 7 | MINOR | Analog < 0.3.7 yields misleading error | **FIXED** (minor side effect: MINOR 3) | `host/core/src/clock.ts:41` returns `undefined` when `ok=[01]` is absent (`clock.test.ts:74-77`). |
| 8 | MINOR | Inherited fds `>= 3` & `FD_CLOEXEC` on 0–2 | **FIXED** | `dclock.c:446-449` opens `/dev/null` without `O_CLOEXEC`, `_exit(127)` on failure, `dup2`s 0–2 skipping `null`, and closes fds 3..1023. |
| 9 | MINOR | Config restore error/write/fsync/ownership | **MOSTLY FIXED** (MINOR 7, 10) | `read_all()`/`write_all()` (`dclock.c:241-261`), `fsync()` (`dclock.c:315`), and appending restore error even when `rc != 0` (`dclock.c:318-322`) are done. `uid`/`gid`/xattr deferred pending hardware check. |
| 10 | MINOR | README / UI wording | **FIXED** (tiny polish: MINOR 9) | `mods/analog/README.md:310-326`, `Overview.svelte:310-312`, `en.json:539-541`, and `app.svelte.ts:908` updated appropriately. |
| 11 | MINOR | `date.status` logs input epoch; no `verify()` | **FIXED** (nuances: MINOR 4) | `*sent` passed from `send_date()` (`dclock.c:193,277,402,406`); `verify()` (`dclock.c:264-275`) polls `5 × 500 ms` with `±2 s` tolerance. |
| 12 | MINOR | `run()`, `alarm()`, `send_date()`, `dclock_pending()`, `gfsk.c`, recording/flying | **PARTLY FIXED** (MINOR 6, 10) | Fixed: `run()` `EINTR` (`dclock.c:150`), full-buffer `memmove` (`dclock.c:148`), `TZ_DATE_ALARM_S = 100` (`dclock.h:48`, `dclock.c:450-451`), `dclock_pending()` error log (`dclock.c:427-428`). Unchanged: `config` retry on `Connection refused`, `gfsk.c:39` mark before reset pin write, recording/flying guard. |
| 13–15 | NOTE | Root cause, SELinux, payload/timing/APIs | Unchanged | Still pending hardware measurement on Goggles 3. |
| 16 | NOTE | Licence & attribution | **FIXED** (tiny polish: NOTE 14) | `dclock.c:3` adds `"December 2026"` per AGPL-3.0 §5(a). |
| 17 | NOTE | Static C test audit | Updated (NOTE 13) | Still **NOT RUN** (no Linux `cc` / WSL distro). |

---

## 2. Detailed Findings (Current Code at `fe1aef23`)

### MAJOR

1. **[MAJOR] Unblocked signals + `poll()`/`nanosleep()`/`flock()` leave a check-then-sleep race — `SIGTERM` can stall 8 s and trigger `tgd`'s 3 s `SIGKILL`, leaving `duss_shell.conf` overwritten**
   - **Location:** `mods/analog/view/dclock.c:67-75`, `mods/analog/view/dclock.c:122-146`, `mods/analog/view/dclock.c:371-376`, `mods/analog/view/dclock.c:386-391` (compare `upstream_tinkerglass-mod-clock_src_clock.c:122-143,160-169,432-441`); `device/runtime/tgd/session.c:309-313`.
   - **Origin:** Round-1 fix for MAJOR 2 omitted upstream's `sigprocmask(SIG_BLOCK, ...)` + `ppoll(..., &none)`.
   - **Detail:**
     - `dclock_cli()` installs `on_stop` without blocking `SIGTERM`/`SIGINT`/`SIGHUP`/`SIGALRM`.
     - If `SIGTERM` (or `SIGALRM`) arrives after `if (g_stop)` (`dclock.c:122`) or `!g_stop` (`dclock.c:142`) and before entering the `poll()` syscall (`dclock.c:146`) — for example during `fork()`, `setpgid()`, or `close()` — `on_stop()` sets `g_stop` and returns, and `poll()` blocks for the full `TZ_DATE_RUN_MS` (8 s). `tgd`'s `stop_apps()` sends `SIGKILL` after 3 s (`session.c:309-313`), preventing `duss_shell.conf` restoration and orphaning `duss_shell` in its own process group.
     - The same check-then-sleep race exists in `sleep_ms()` (`dclock.c:68-72`, sleeping up to 1.5 s in `TZ_DATE_SETTLE_MS`/`TZ_DATE_RETRY_MS`, 0.999 s in `send_date()`, 0.5 s in `verify()`) and before `flock(lock_fd, LOCK_EX)` (`dclock.c:386`, blocking until the lock holder exits or `SIGKILL`/`SIGALRM`).
     - In `run()`'s forked child (`dclock.c:130-136`), `on_stop` handlers are inherited until `execv()`, so a `SIGTERM` hitting the child before `execv()` won't terminate it (parent still kills `-pid`, minor).
   - **Fix:** Block `SIGTERM`/`SIGINT`/`SIGHUP`/`SIGALRM` with `sigprocmask(SIG_BLOCK, &stops, NULL)` right before installing `sigaction()` (mirroring `upstream_tinkerglass-mod-clock_src_clock.c:432-441`). In `run()`, use `ppoll(&p, 1, &ts, &none)` and reset the child's signal mask and handlers (`SIG_DFL`) before `execv()`. In `sleep_ms()`, use `ppoll(NULL, 0, &ts, &none)`. Check `if (g_stop)` before calling `flock()` (or wait with `LOCK_NB` + `sleep_ms()`).

### MINOR

2. **[MINOR] Residual TOCTOU around `date.pending` unlink, non-atomic write (0-byte permanent mark on power cut), and weak token uniqueness**
   - **Location:** `mods/analog/view/dclock.c:400,411-417,422-430`.
   - **Origin:** Round-1 fix for MAJOR 3.
   - **Detail:**
     - **TOCTOU:** `dclock_cli()` reads `now_token` and checks `agent_running(v)` (`dclock.c:411-413`), then calls `unlink(p)` (`dclock.c:416`). If `dclock_cli()` is preempted between lines 413 and 416 while `gfsk_quiet()` stops the agent, runs `dclock_pending()`, and pulls `gpio56` low, `unlink(p)` removes the new mark. (Very narrow window, since `agent_gone()` runs first, but real because `dclock_pending()` shares no lock with the unlink check.)
     - **0-byte permanent mark:** `dclock_pending()` uses `open(..., O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644)` without temp-file + `fsync` + `rename`. If a power cut leaves a 0-byte `date.pending` (or `touch` created one), `dclock_after_gfsk()` (`access(F_OK)`) and `clock.ts` (`[ -e ]`) keep firing on every exit/connection, while `dclock_cli()` never clears it because `token[0]` is `0` (`dclock.c:413`).
     - **Token uniqueness:** `"<wall_ms> <pid>\n"` could collide if a clock-less reboot jumped back to the exact same ms with the same `service` PID (extremely unlikely; `/proc/sys/kernel/random/boot_id` or random bytes removes the possibility).
   - **Fix:** Write `date.pending` atomically via temp file + `fsync()` + `rename()` (and consider a short-lived `date.pending.lock` held only for the microsecond read/write/unlink, never during `duss_shell`, or including random/boot_id bytes in the token). If a 0-byte `date.pending` is seen before and after a successful set, allow clearing it only if `st_size == 0` before and after (or atomic write prevents it from arising).

3. **[MINOR] `host/core/src/clock.ts:41` turns genuine analog 0.3.7 pre-stdout failures into `undefined` ("not tried")**
   - **Location:** `host/core/src/clock.ts:37-42`, `mods/analog/view/dclock.c:382-391,397`.
   - **Origin:** Round-1 fix for MINOR 7.
   - **Detail:** `if (r.out.trim() === "skipped" || !/(^|\n)ok=[01](\n|$)/.test(r.out)) return undefined;` correctly catches analog < 0.3.7 (usage, exit 2). However, if analog 0.3.7 fails before `fputs(text, stdout)` — e.g., `lock_fd < 0` (`dclock.c:384`, exit 1), `flock()` error/stop (`dclock.c:389`, exit 1), or a crash (exit 128+) — there is no `ok=` line either, so `keepDate()` silently reports `undefined` instead of `false`. Also `clock.test.ts:14` still does not emulate `wrapRc`/`parseRc` (round-1 MINOR 6 test gap).
   - **Fix:** Return `undefined` only when `r.out.trim() === "skipped"` or `r.code === 2` (usage on analog < 0.3.7 / bad args) without an `ok=` line; otherwise return `false` when `r.code !== 0` or `ok=0`. Add a `wrapRc`/`parseRc` test in `clock.test.ts`.

4. **[MINOR] `verify()` edge cases: mostly a no-op in real flows, misleading message on `g_stop`, and `epoch=0` on out-of-range offset**
   - **Location:** `mods/analog/view/dclock.c:264-275,324,358,401-406`, `host/core/src/clock.ts:62-66`.
   - **Origin:** Round-1 fix for MINOR 11.
   - **Detail:**
     - **Real-world effectiveness:** In `--wait`, `dclock_cli()` sets `epoch_ms = wall_ms()` (`dclock.c:393`); in the web flow, `clock.ts:62-66` already ran `TZ=UTC0 date` before calling `analog_view set-date`. Thus `wall_ms()` already matches `epoch_ms` before `duss_shell` runs, so `verify()` normally returns `0` immediately on `i = 0` even if `dji_sys` silently ignored the call (it only catches `dji_sys` moving the clock to a wrong time or manual `--epoch=` calls). If `dji_sys` applies a manual `--epoch=` call more than 2.0 s late, `verify()` returns `-1` and keeps `date.pending` (fail-safe).
     - **Stop during `verify()`:** If `g_stop` arrives during `sleep_ms(TZ_DATE_READBACK_MS)` (`dclock.c:270`), the loop breaks and fails with `"the date service accepted the time, but the clock is %lld ms off"` instead of reporting the stop signal (`date.pending` stays — safe, misleading text).
     - **Out-of-range offset:** If `offset` fails `dclock.c:401`, `dclock_set()` is skipped and `sent` stays `0` (`dclock.c:358`), so `date.status` logs `epoch=0`.
   - **Fix:** Check `if (g_stop) return fail(err, n, "stopped by signal %d", (int)g_stop);` after `dclock.c:270`. Initialize `sent = epoch_ms / 1000` before `dclock.c:401`. Document `verify()`'s scope (checks clock agreement, not GFSK chip persistence).

5. **[MINOR] Holding `date.lock` across `wait_agent()` can block an impatient web `set-date` with no `alarm()`, and `lock_fd` leaks on two early returns**
   - **Location:** `mods/analog/view/dclock.c:386-398,451`.
   - **Origin:** Round-1 fix for MAJOR 1.
   - **Detail:**
     - Holding `date.lock` from before `dclock_set()` to after `unlink()` safely serializes `duss_shell.conf`, flock cleanup, `date.status`, and `date.pending`. Tradeoff: if the user connects the web or clicks **Set clock** right after leaving analog while the detached `set-date --wait` is still running (normally ~1–3 s, worst case ~73 s), the web's `analog_view set-date` has no `alarm()` and blocks in `flock()` until the detached child exits. (If the user re-entered analog during `wait_agent()`, the web waits up to ~16 s — or ~55 s if `send_date()` was already underway — before getting `"agent is stopped"`.)
     - `dclock.c:389` and `dclock.c:397` return `1` without `close(lock_fd)` (harmless in a one-shot CLI process; leaks an fd if `dclock_cli()` is called repeatedly in-process).
   - **Fix:** Close `lock_fd` on the two early returns (or use a `goto out`). Optionally mention in logs/UI that a set right after leaving analog waits for the background restore (or pass a bounded wait / `alarm()` on the web call).

6. **[MINOR] `run()` busy-loops on non-`EINTR` `poll()` error, and `memmove()` can cut lines/early errors when output exceeds 4095 bytes**
   - **Location:** `mods/analog/view/dclock.c:146-152,188,204,208`.
   - **Origin:** Round-1 fix for MINOR 12.
   - **Detail:**
     - `if (poll(&p, 1, (int)left) <= 0) continue;` (`dclock.c:146`): if `poll()` returns `-1` with `errno != EINTR`, the loop spins until `end` (up to 8 s) instead of breaking.
     - `memmove(out, out + used / 2, used - used / 2)` (`dclock.c:148`) prevents the old spurious timeout and is memory-safe for `n = 4096` (`used = 4095`, `used / 2 = 2047`, moves `2048` bytes, `out[used] = 0` stays in bounds). However, if `duss_shell` ever emits > 4095 bytes with `"Connection refused"` / `"host no response"` (or the first error line printed by lines 188/208) in the dropped half or split across byte 2047, `no_answer()` misses it or the error message starts mid-line.
   - **Fix:** Break on `r < 0 && errno != EINTR` (and `if (r == 0) continue;` -> exits via `left <= 0`). Low priority for `memmove` (normal `duss_shell` output is tiny); keeping the first 256–512 bytes or advancing to the next `\n` avoids mid-line splits.

7. **[MINOR] `dclock_set()` rewrites `duss_shell.conf` even when `duss_shell config` never ran, and `close(fd)` runs before `strerror(errno)`**
   - **Location:** `mods/analog/view/dclock.c:302-322`.
   - **Origin:** Ported / round-1 fix for MINOR 9.
   - **Detail:**
     - If try 0 aborts at `dclock.c:305` (`!agent_running(v)`), or `g_stop` arrives before `run(config, ...)` executes, `dclock.c:310-317` still truncates and rewrites `duss_shell.conf` (or unlinks it if `!had`) needlessly — updating mtime and adding an unnecessary `O_TRUNC` power-cut window.
     - `dclock.c:316` calls `close(fd)` before `dclock.c:320` reads `strerror(errno)`, which can clobber `errno` if `fsync()`/`write_all()`/`fchmod()` failed (or `close()` itself failed).
   - **Fix:** Track `int touched = 0;` (set immediately before `run(config, ...)`) and skip restore when `!touched`. Save `const int saved_errno = errno;` before `close(fd)` (and check `close(fd)` error too).

8. **[MINOR] `dclock_cli()` overwrites process signal handlers without restoring them and never resets `g_stop = 0`**
   - **Location:** `mods/analog/view/dclock.c:42,371-376`, `mods/analog/test/dclock_test.c:137,140,150,154`, `mods/analog/test/dclock.test.ts:26`.
   - **Origin:** Round-1 fix for MAJOR 2.
   - **Detail:** `dclock_cli()` runs in-process four times in `dclock_test.c`. After line 137, `SIGTERM`/`SIGINT`/`SIGHUP`/`SIGALRM` remain bound to `on_stop` for the rest of the test binary. If a later step hung (e.g., inside `system("rm -rf ...")`), `dclock.test.ts`'s 60 s `spawnSync` timeout sends `SIGTERM`, which `on_stop` catches instead of exiting. Also, if a future test triggers a signal in one `dclock_cli()` call, `g_stop` stays non-zero for subsequent calls.
   - **Fix:** Reset `g_stop = 0` at `dclock_cli()` entry and restore previous `sigaction` structs on return (or run signal tests in a `fork()`ed child).

9. **[MINOR] Web Log doesn't print the actual `error=` text from `analog_view`, and `dclock.h`/`mod.json` still state the inferred cause unconditionally**
   - **Location:** `host/web/src/lib/app.svelte.ts:908`, `host/web/src/lib/components/Overview.svelte:312`, `host/web/lang/en.json:541`, `mods/analog/view/dclock.h:6-8`, `mods/analog/mod.json:23`.
   - **Origin:** Round-1 MINOR 10 polish.
   - **Detail:** `Overview.svelte:312` / `en.json:541` tell the user `"the reason is in Logs"`, whereas `app.svelte.ts:908` logs only the path `DATE_STATUS` on the goggles (discarding the `error=...` line already returned in `r.out`). `dclock.h:6-8` and `mod.json:23` still assert that holding the module in reset loses the time (without "inferred / not yet measured").
   - **Fix:** Surface `error=` from `r.out` in `app.svelte.ts:908` (keeping `DATE_STATUS` as fallback). Qualify `dclock.h:6-8` and `mod.json:23` once hardware verification is complete (or beforehand).

10. **[MINOR] Unchanged round-1 items (expected / deferred pending hardware measurement)**
    - **Location:** `mods/analog/view/dclock.c:186-188,313-315`, `mods/analog/view/gfsk.c:39-40`, `host/web/src/lib/app.svelte.ts:467,803`.
    - **Detail:**
      - `duss_shell.conf` `uid`/`gid` and `security.selinux` are not explicitly restored (measure on goggles during test-page run).
      - `send_date()` does not retry `duss_shell config` on `Connection refused` (measure on goggles).
      - `gfsk.c:39-40` marks `date.pending` before `pin(TG_GFSK_RESET, "0")` fails (low risk; extra `set-date --wait` call).
      - No recording/flying guard on web `setClock`/`keepClock` (preexisting `TZ=UTC0 date` already ran unconditionally; avoid syncing while armed/recording).

---

## 3. Verification of Specific Check Points & C Tests

### NOTE

11. **[NOTE] `gfsk_back(0)` paths verified**
    - All `gfsk_back()` call sites: `gfsk.c:42` (`gfsk_back(1)` on `gfsk_quiet()` failure), `service.c:327` (`gfsk_back(!*stop)`), `view.c:1046` (`analog_view stock` calls `gfsk_back(1)`).
    - Every exit from `service()`'s `while (!*stop)` loop (`service.c:240-326`):
      - Normal exit (`set-mode digital` line 243, flying gate line 261, `ours() < 0` line 263, `radio_load` max fails line 272, `spawn` fail line 278, child max fails line 307): `*stop == 0` → `gfsk_back(1)`.
      - Stop signal (`*stop != 0`, including `tgd stop`, `uninstall`, `switch`, `reload`, `power-off`, `reboot`, crash loop, not-healthy, or `radio_load` abort at line 271): `gfsk_back(0)` — restarts agent, spawns no detached process, keeps `date.pending`.
    - Consequence: if the user runs `tgd stop`, `tgd reload`, `tgd switch`, or `tgd uninstall` while in analog and then reboots without leaving analog or connecting the web, the GFSK date remains lost until the next exit from analog or web connect (documented in `mods/analog/README.md:320-322`).

12. **[NOTE] `dclock_after_gfsk()` detached child & `alarm(100)` verified**
    - `dclock.c:446-452`: `open("/dev/null", O_RDWR)` without `O_CLOEXEC`, `_exit(127)` on failure, `dup2(null, fd)` for `fd` in `0..2` skipping `fd == null`, `close(fd)` for `3..1023`, `signal(SIGALRM, SIG_DFL)`, `alarm(TZ_DATE_ALARM_S)`, `execl(...)`. Clean across `null == 0`, `1`, `2`, and `>= 3`.
    - Worst-case uncontended runtime of `dclock_set()`: `15 s` (`wait_agent`) + `1.5 s` (settle) + `3 × (8 s + 1 s + 8 s)` (tries + whole-second wait) + `2 × 1.5 s` (retries) + `2 s` (`verify`: `4 × 500 ms`) = **72.5 s** (plus negligible `fork`/`fsync` overhead). `TZ_DATE_ALARM_S = 100` (`dclock.h:48`) leaves ~27 s headroom.
    - If a second detached child queues behind the first on `date.lock`, its 100 s `SIGALRM` terminates it cleanly (once MAJOR 1's `sigprocmask`/`ppoll` fix lands), leaving `date.pending` intact.

13. **[NOTE] Static audit of Linux C tests (Check 3 — NOT RUN)**
    - `mods/analog/test/dclock_test.c` (`-O1 -Wall -Wextra -std=gnu11 -D_GNU_SOURCE -I device/sdk`):
      - Headers (`<sys/file.h>` via `dclock.c:18`), prototypes (`dclock_set` `NULL` for `sent` at lines 58, 77, 84, 90, 96, 98, 102, 105, 114, 126, 127), fake shell `fprintf` format args (`5` `%s` specifiers = `g_log, g_conf, g_tmp, g_log, g_dir`), buffer sizes (`g_dir[64]`, `p[160]`, `shell[160]`, `c[200]`), `struct sigaction` designated init (no `-Wmissing-field-initializers`), and `char *argv[]` (valid C11) all check out.
      - `reads_the_clock_back()` (`dclock_test.c:119-129`) and `a_new_mark_meanwhile_stays()` (`dclock_test.c:131-141`) logic is sound (`ok_repend` writes `"new\n"`, differing from `"<wall_ms> <pid>\n"`).
      - Expected runtime: 18 `send_date()` calls + 2.0 s readback ≈ **11–18 s** (well under the 60 s timeout in `dclock.test.ts:26`). Likely compiles cleanly and passes on Linux.
      - **Coverage gaps:** signal abort (`SIGTERM`/`SIGALRM` restoring `duss_shell.conf` and killing `-pid`), `flock` contention/serialization, `dclock_after_gfsk()`, `config` failure, `msg_send` timeout, `wait_agent()` stopped→running transition, no-arg `dclock_cli()`, and checking `epoch=` in `cli_files()` (`dclock_test.c:159` checks only `ok=1` and `offset_minutes=420`). See also MINOR 8 on `on_stop` remaining installed.
    - `mods/analog/test/gfsk_test.c`: updated cleanly for `gfsk_back(1)` / `gfsk_back(0)` (`gfsk_test.c:66-72`). Likely compiles cleanly and passes on Linux.
    - `mods/analog/test/service_test.c`: `static _Atomic int g_dated = -1;`, `gfsk_back(int set_date)`, assertions `g_dated == 1` (`service_test.c:460`) and `g_dated == 0` (`service_test.c:464`) match `service.c:327`. Likely compiles cleanly and passes on Linux.

14. **[NOTE] Licence, attribution, and source link**
    - `dclock.c:3` now includes the modification date (`"December 2026"`) per AGPL-3.0 §5(a). (`dclock.h` still lacks a date — trivial polish.)
    - Before any live release, ensure `mods/analog/mod.json:16` (`links.source`) points to a branch/commit containing these changes.

---

## 4. Test Page vs Live Site

Nothing in `fe1aef23` blocks a **single-owner, controlled test page** for hardware testing now. Round 2 substantially reduced the round-1 risks (`flock`, `gfsk_back(!*stop)`, token check, `!wait` fast refusal, `wrapRc` fix, fd hygiene, `fsync`/`write_all`, `alarm(100)`).

For the test-page hardware run now:
1. Back up `/data/dji/duss_shell.conf` (and record mode, `uid`/`gid`, and `security.selinux` label) and list `/tmp/dji_mb_ctrl_*.flock` beforehand.
2. Test analog **0.3.7** (and optionally verify 0.3.5 graceful skip on the web). Avoid syncing while armed or recording.
3. Verify on Goggles 3: `dji_sys` logs (`sync time to GFSK` / `recover utc from GFSK`), `date.status` (`ok=1`, `epoch=`, `offset_minutes=`), `duss_shell.conf` byte-for-byte + mode + `uid`/`gid` + SELinux context, no leftover `.flock` files, **reboot and power-off** retention, `tm.tm_gmtoff` / zone behavior, both `dji_services` and ADB `u:r:su:s0` paths, and whether `duss_shell config` ever returns `Connection refused`.

**Before promoting to the live site:**
1. Fix **MAJOR 1** (`sigprocmask(SIG_BLOCK, ...)` + `ppoll()` in `dclock.c`, plus child mask/handler reset and `g_stop` check before `flock()`).
2. Fix **MINOR 2** (atomic `date.pending` write with `fsync` + `rename`, plus fast lock or 0-byte handling) and **MINOR 3** (`clock.ts` distinguishing exit 2 usage from 0.3.7 pre-stdout errors, plus `wrapRc`/`parseRc` test).
3. Fix **MINOR 4** (stop check inside `verify()`, `sent` init), **MINOR 5** (close `lock_fd` on early returns), **MINOR 6** (`poll()` non-`EINTR` break), **MINOR 7** (`touched` flag + save `errno` before `close()`), and **MINOR 8** (restore signal handlers / reset `g_stop` in `dclock_cli()`).
4. **Compile and run** `dclock_test.c`, `gfsk_test.c`, and `service_test.c` on Linux (ideally adding tests for `SIGTERM`/`SIGALRM` cleanup and `flock` serialization).
5. Complete the Goggles 3 hardware measurements above and update `mods/analog/mod.json:16`, `mods/analog/README.md`, and `dclock.h` / `mod.json:23` with measured results.

CONDITIONAL PASS
