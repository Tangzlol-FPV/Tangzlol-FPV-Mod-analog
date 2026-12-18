# Antigravity review, phase 11 round 1 — Tangzlol-FPV Mod analog: test build 0.3.4-nohb

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices or deploy. You may build and run tests in a scratch folder outside the repo.

## Background
- Phase 10 (your PASS): `0.3.4-holdclock` (`9bc18fa8`; evidence commit `d59b3e6d`). The Owner flew it on 2026-12-18
  (`radio_0.3.4-holdclock_flight.log`, last "picture starts" session, 17:37 goggles' clock): latency felt better (log: panel
  flat 3.1–3.2 ms, ahead ~0.9 ms, clock -4…+47 ppm), picture better overall, but noise flashes still come in. Video DJI_0539
  (94 s): grain p50 5.15 / p99 8.61 (0.3.4: 6.04 / 11.69); one-frame noise spikes 7.0/min, in clusters (~23–30 s, 87 s).
- Your phase 9 suggestion: isolate upstream `2b9ea75` (headband antennas) with a flag.
- The Owner now wants: build without the headband; if it is truly better, it may be **released on the website** (as a normal
  version, not a pre-release), so please also judge release readiness of this whole combination.

## What changed
`0.3.4-nohb` (`27b6a605`, branch `tz/port-0.6.0-nohb`, detached in `repo/`) = 0.3.4-holdclock + `-DTZ_NO_HEADBAND=1`:
`view/view.c` `fields_tell()` always passes `HB_HOME` to `radio_fields()` (except `g_file`). `hook/` is untouched. Diff:
`changes_d59b3e6d_27b6a605.diff`. Developer ran on Windows: headband_test, pace_test, video_test ok; `./tg dev build` ok,
version `0.3.4-nohb`.

## Check
1. Does always sending `HB_HOME` really keep both switches on the fold-outs and stop every look, in all states (start, no
   picture, picture lost, `HB_FREE` paths, CP offload on/off, the `stale` handling in `hook/hook.c` ~1394, `hb_arm` ~953)?
   Does anything in the hook or view then misbehave (e.g. `hb_switch` called every arm, `fresh_from` set each time and
   dropping samples, radio.log headband fields, the HUD)? Is the cost of calling the HB_HOME branch every field acceptable?
2. Is it the same as 0.3.3 for antennas (0.3.3 had no headband code), and does the antenna combiner (best two / best one /
   all four) still behave as before?
3. The setting help texts in `mod.json` (antennas, CP offload, flywheel) say the headband antennas are used; in this build they
   are not. What should change for a release?
4. Release readiness of 0.3.4-nohb's combination (hold + clock follow + no headband) if the Owner releases it on the site:
   what must change (version number such as 0.3.5, `maturity`, capabilities wording for the /dev/mem clock, README, anything
   the web installer or catalog checks), and any risk you see in shipping clock follow and held noisy lines to everyone.
5. Re-run the C tests you can (w64devkit gcc).

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line, origin (this change / upstream / old fork) and a fix. A
BLOCKER is anything that should stop a RAM test flight of 0.3.4-nohb; mark separately what blocks a public release. Anything
you did not run is NOT RUN. Write the report only to
`C:\Users\thani\tzmod-review\p11r1-ag\antigravity_p11r1_report.md` and end it with one line: PASS, CONDITIONAL PASS or HOLD
(for the RAM test flight).
