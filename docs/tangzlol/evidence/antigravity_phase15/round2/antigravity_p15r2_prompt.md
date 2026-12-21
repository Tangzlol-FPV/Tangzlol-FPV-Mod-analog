# Antigravity review, phase 15 round 2 — Tangzlol-FPV Mod: the goggles' date after analog (analog 0.3.7)

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices, push or deploy. You may build and run tests in a scratch folder outside the repo.

Round 1 (your report: `antigravity_p15r1_report.md` in this folder) was CONDITIONAL PASS on `f46f3d22`: 0 BLOCKER, 3 MAJOR,
9 MINOR. The developer changed the code in one commit, `fe1aef23` (branch `tz/gfsk-clock`, pushed).

## Files (this folder)
- `repo/` — detached at `fe1aef23`.
- `changes_round1_fixes_c170c870_to_fe1aef23.diff` — only the round-1 fixes (`c170c870` = `f46f3d22` plus the three
  test-page commits you passed in phase 14, cherry-picked).
- `changes_whole_f11e624c_to_fe1aef23.diff` — everything since the live release in `mods/`, `host/core`, `host/web/src`,
  `host/web/lang` (it also shows the phase-14 test-page lines in `site.ts` and `+layout.svelte`).
- `upstream_tinkerglass-mod-clock_*` — as in round 1.

## What the developer says changed (verify, don't trust)
- MAJOR 1: `dclock_cli()` holds `flock(LOCK_EX)` on `date.lock` from before the config snapshot to after the mark.
- MAJOR 2: `dclock_cli()` sets SIGTERM/SIGINT/SIGHUP/SIGALRM handlers without SA_RESTART; `sleep_ms()`, `wait_agent()`,
  `run()` (kills `-pid`) and the retries end on them; the config is always put back. `gfsk_back(int set_date)`:
  `service.c` passes `!*stop`, so a stopping session (tgd stop, uninstall, power-off) starts no set; the mark waits.
- MAJOR 3: `dclock_pending()` writes a new token (`wall_ms pid`); the CLI clears the mark only if the token is unchanged
  after the set and the agent is still running; the agent is checked before every try.
- MINOR 4: with `wait == 0` a stopped agent is refused at once (nothing sent). 6: `if ...; then ...; else echo skipped; fi`.
  7: output without an `ok=` line (analog < 0.3.7) = not tried. 8: `/dev/null` without CLOEXEC on 0-2, fds 3-1023
  closed. 9: `read_all`/`write_all`, `fsync`, a restore failure appended to any error. 10: README, card, en.json wording.
  11: `date.status` has the sent second; `verify()` reads the clock back (5 × 500 ms, 2 s). 12: alarm 100 s
  (`TZ_DATE_ALARM_S`), a failed mark logged; recording/flying guard not added (see below). 5: documented in `dclock.h`.
- Not changed: no recording/flying guard for the web's set (the shell `date` already ran unconditionally before this
  change); `uid/gid/xattr` of `duss_shell.conf` not restored explicitly (unknown until measured on goggles).

Developer ran (Windows): `host/core/test/clock.test.ts` + `lang-overlay` 11 pass; `tsc` clean; `./tg dev build` exit 0
(`analog_view` 248936 bytes; the build prints "code size 3214445 bytes exceeds the 3145728 byte budget", a warning, also
printed for `f46f3d22` at 3210861). NOT RUN: the C tests (`dclock_test.c`, `gfsk_test.c`, `service_test.c` need Linux),
anything on goggles.

## Check
1. Each round-1 finding: fixed, partly fixed, or not; anything the fixes broke (signals vs the host test, the lock's
   placement, the token compare, `verify()` against a set the goggles apply late, `gfsk_back(0)` paths).
2. New problems in the changed code, especially `run()`'s buffer handling, `sleep_ms()`, the detached child, and the web
   command.
3. The C tests as written: would they compile and pass on Linux (read them; run them if you can)?
4. Whether anything should stop a test page (not the live site) for hardware testing now, and what must be true before the
   live site.

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line, origin and a fix. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p15r2-ag\antigravity_p15r2_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
