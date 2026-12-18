# Antigravity review, phase 10 round 1 — Tangzlol-FPV Mod analog: test build 0.3.4-holdclock

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices or deploy. You may build and run tests in a scratch folder outside the repo.

## Background
- Phase 8 (your PASS): `0.3.4-clock` (`5181eeca`) = 0.3.4 + `-DTZ_CLOCK_FOLLOW=1` (upstream's panel clock follow, PLL via /dev/mem).
- Phase 9 (your PASS): `0.3.4-hold` (`46beb6ed`) = 0.3.4 + `-DTZ_HOLD_NOISY_LINES=1` (noisy lines held as before upstream 8ba6565).
- The Owner flew 0.3.4-hold on 2026-12-18 (`radio_0.3.4-hold_flight.log`, the last "picture starts" session; goggles' clock is
  wrong, the session at 17:12): picture clearly better than 0.3.4 (video: grain p99 9.67 vs 11.69), latency felt worse, though
  the log's own `panel` figure was 3.4–4.0 ms against 4.4–6.1 ms (creeping) in the 0.3.4 flight; the flight had signal drops.
- Now `0.3.4-holdclock` (`9bc18fa8`, branch `tz/port-0.6.0-holdclock`, detached in `repo/`) = both flags together, for a RAM test
  flight, aiming at a flat latency with the better picture. Only `mod.json` (version, capabilities, cflags) and README change.
  Diffs: `changes_46beb6ed_9bc18fa8.diff` (from 0.3.4-hold; includes the phase 9 evidence docs) and
  `changes_clock_5181eeca_to_9bc18fa8.diff` (mods/ against 0.3.4-clock). Developer checked: pace_test ok; in the bundle
  `analog_view` has trim.c's PLL code and not the gate message; version `0.3.4-holdclock`.

## Check
1. Are the two flags really independent? Any interaction between held lines (`picture.c` `field_calm`, `HOLD_MAX`) and clock
   follow (`lock=1`, `pace_end`/`pace_follow`, `trim_set`, row chasing in `view.c` scaler)? E.g. does holding change what the
   pacer measures (`P.clear`, `least[]`, `ahead`) or the timing of rows reaching the panel?
2. Both flags reach `analog_view`'s compile (`mod.json` cflags, the build system: are cflags applied to every translation unit
   that needs them — `fm_cvbs_demod.c` for the hold flag, `trim.c` for the clock flag)?
3. Everything from phase 8 still holds for this build (PLL bounds, the clock put back on every way out)?
4. From `radio_0.3.4-hold_flight.log`: is there anything that explains "latency felt worse" in 0.3.4-hold (e.g. the drops at
   t=190–250, whole fields, `panel set` twice with `warm 0.0 ppm`, 3388x1170 vs 3228x1228 timings)? Could holding lines itself
   make a pilot feel more delay? Would clock follow change that?
5. Metadata: version, capabilities, README text right for this build.
6. Re-run the C tests you can (w64devkit gcc), including `pace_test.c`, `torn_test.c` with `-DTZ_HOLD_NOISY_LINES=1`.

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line, origin (this change / upstream / old fork) and a fix. A
BLOCKER is anything that should stop a RAM test flight of 0.3.4-holdclock. Anything you did not run is NOT RUN. Write the report
only to `C:\Users\thani\tzmod-review\p10r1-ag\antigravity_p10r1_report.md` and end it with one line: PASS, CONDITIONAL PASS
or HOLD.
