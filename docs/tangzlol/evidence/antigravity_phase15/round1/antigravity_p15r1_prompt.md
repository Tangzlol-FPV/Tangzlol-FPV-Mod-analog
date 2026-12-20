# Antigravity review, phase 15 round 1 — Tangzlol-FPV Mod: the goggles' date after analog (analog 0.3.7)

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices, push or deploy. You may build and run tests in a scratch folder outside the repo.

## The problem (Owner, 2026-12-20)
Before the mod, the DJI Goggles 3's date was always right. Since the mod, recordings get wrong dates and the clock does not
update, also after an O4 Air Unit Pro flight. The Owner states the mod is the cause.

Cause found (INFERRED from public measurements, not measured by us): the Goggles 3 have no RTC chip. `dji_sys` keeps the
time in DJI's 2.4 GHz module (nRF52810, `dji_gfsk_agent`): it logs `TIME_SYNC: sync time to GFSK success` at a set and
`recover utc from GFSK success` at boot (dmitrii-galantsev, tinkerglass-mod-clock, Goggles 3 fw 01.00.1600; his README and
`src/clock.c` are in this folder, and his comment on tinkerglass PR #273). The analog mod's `gfsk_quiet()`
(`mods/analog/view/gfsk.c`, from upstream commit 557e62b3) holds that module's reset pin low while analog is on, so the
time it keeps is lost; every later boot starts at a wrong date (we measured on 2026-12-16 that boots started at about
11 Dec 2026 18:47 UTC, with the mod installed). `tgd`'s clock floor (`device/runtime/tgd/clock.c`, unchanged here) only
keeps the clock from going back before its last saved minute.

## The change
- `repo/` — detached at `f46f3d22` (branch `tz/gfsk-clock`, pushed to the public source), base `f11e624c` = the live
  release (analog 0.3.5). `changes_f11e624c_to_f46f3d22.diff` is the whole change. The branch also carries the three
  test-page commits you passed in phase 14 round 1 (cherry-picked on top, not part of this diff).
- `mods/analog/view/dclock.c/.h` (new): DJI's set-date message (`sys_event_set_date` 00/4a) through `duss_shell` and the
  agent's channel 0x0e03, ported from tinkerglass-mod-clock; `duss_shell`'s shared config put back and its new flock
  files removed; retries while the route comes up; `analog_view set-date [--epoch=MS --offset=MIN] [--wait]`.
- `gfsk.c`: `gfsk_quiet()` writes `date.pending` (in `/data/tinkerglass/data/analog`) after the agent is gone and before
  the reset; `gfsk_back()` starts the detached set (double fork, setsid, alarm) when that mark is there.
- `host/core/src/clock.ts`: the web sets the shell clock as before, then the lasting clock through
  `analog_view set-date` with this computer's time and zone (always after a set; when in step, only if `date.pending`).
  `app.svelte.ts`, `Overview.svelte`, `lang/en.json`: logs and the card's text.
- `mods/analog/mod.json`: version 0.3.7, a capability line. `README.md`: Safety bullet and credit.

Developer ran (Windows): `host/core/test/clock.test.ts` 7 pass; `lang-overlay` passes; `tsc` clean; `./tg dev build` exit 0
(NDK r27c, `analog_view` 245352 bytes). NOT RUN: `mods/analog/test/dclock_test.c` and `gfsk_test.c` (they need Linux and
cc; skipped on Windows), anything on goggles.

## Check
1. Is the cause right as far as the code and the public measurements show? Anything else in the mod that could stop the
   date (tgd's session, `clock.c`, the web's `date`)?
2. `dclock.c`: payload (local time, LE16 year, LE16 zone, whole hours), timing (sent on a whole second, 200 ms early,
   the wait for the agent counted), the config save/restore (including a missing config and a failure), flock cleanup,
   retries, timeouts, the detached child (may it outlive or hang tgd's stop, the UI, uninstall, power-off; zombies; fds;
   `alarm`), `__system_property_get` use, `_GNU_SOURCE`, bionic. Compare with the upstream `src/clock.c`.
3. `gfsk.c`: the mark's place (before the reset; not when the agent stays), `gfsk_back()` calls from `service.c` and
   `view.c stock`; can a set run while analog is on again (agent stopped, the call refused) or race the next
   `gfsk_quiet()`?
4. The web: the shell command (quoting, `[ -x ]`, the skip path), the epoch passed, the zone (`getTimezoneOffset`), SELinux
   (`su` from ADB vs the session domain `dji_services`), when it runs (every ADB connection and install), harm if it
   sends a set while recording or flying.
5. Licence and credit for the port (AGPL-3.0-or-later both ways), and whether the README/UI texts are true.
6. Whether the C tests would pass on Linux as written (read them; build and run them if you can).
7. Whether anything should stop a test page (not the live site) for hardware testing now.

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line, origin and a fix. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p15r1-ag\antigravity_p15r1_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
