# Antigravity review, phase 15 round 3 — Tangzlol-FPV Mod: the goggles' date after analog (analog 0.3.7)

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices, push or deploy. You may build and run tests in a scratch folder outside the repo.

Round 2 (your report: `antigravity_p15r2_report.md` here) was CONDITIONAL PASS on `fe1aef23`: 0 BLOCKER, 1 MAJOR, 9 MINOR.
The developer's fixes are one commit, `847b90f6` (branch `tz/gfsk-clock`, pushed).

## Files (this folder)
- `repo/` — at `847b90f6`.
- `changes_round2_fixes_fe1aef23_to_847b90f6.diff` — only the round-2 fixes.
- `upstream_tinkerglass-mod-clock_*` — as before.

## What the developer says changed (verify, don't trust)
- MAJOR 1: `dclock_cli()` blocks TERM/INT/HUP/ALRM with `sigprocmask`, installs `on_stop` (no SA_RESTART), and lets them
  in only inside `ppoll(..., &g_open)` in `sleep_ms()` and `run()`; the lock is taken with `LOCK_NB` + `sleep_ms(100)`;
  the forked child resets the four handlers to SIG_DFL and the mask to the old one before `execv`; on return the CLI
  restores the handlers and the mask and `g_stop` starts at 0. `dclock_set()` called directly (host test) uses
  `ppoll(..., NULL)` (current mask).
- MINOR 2: `dclock_pending()` writes `"<ms> <pid> <8 hex from /dev/urandom>"` to a temp file, fsync, rename; an empty
  existing mark that is still empty after the set is cleared. The remaining window between the final agent check and
  `unlink()` is not closed (no shared lock with `gfsk_quiet()`).
- MINOR 3/9: `clock.ts` `keepDate()` returns `undefined` only for "skipped" or exit 2 without `ok=`; otherwise
  `{kept:false, keepError}` from the `error=` line or the last output line; the web log shows it.
- MINOR 4: a stop during read-back reports the stop; `sent` set before the zone check. MINOR 5: one `out:` path closes the
  lock. MINOR 6: a non-EINTR `ppoll` error ends `run()`'s wait. MINOR 7: the config is rewritten only once a try started
  (`touched`), errno saved before `close`. MINOR 8: see MAJOR 1. `dclock.h`/`mod.json`: cause marked inferred; dclock.h
  carries the December 2026 change notice.
- Not changed: MINOR 10 items (uid/gid/SELinux label of `duss_shell.conf`, `config` retry, mark before the reset pin,
  recording/flying guard) wait for the hardware test.

Developer ran (Windows): `host/core/test/clock.test.ts` + `lang-overlay` 12 pass; `tsc` clean; `./tg dev build` exit 0,
no compiler warnings (`analog_view` 249808 bytes; the existing code-size budget warning 3215317 > 3145728). NOT RUN: C tests
(need Linux), anything on goggles.

## Check
1. Each round-2 finding: fixed, partly, or not; anything the fixes broke (e.g. `goto out` over declarations, `ppoll` on
   bionic/API level used by the build, the mask in the detached child spawned from `dclock_after_gfsk()` — it inherits
   the service's mask, the `LOCK_NB` loop, the test calling `dclock_cli()` four times).
2. New problems in the changed lines.
3. Would the C tests still compile and pass on Linux (read; run if you can)?
4. Whether anything stops a test page (not the live site) for a hardware test now.

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line, origin and a fix. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p15r3-ag\antigravity_p15r3_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
