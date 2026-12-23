# Antigravity review, phase 22 round 1 — Tangzlol-FPV Mod analog 0.4.0-b1: another transmitter on the channel is nulled

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb, touch USB devices, push or
deploy. You may build and run tests in a scratch folder outside the repo (C compiler: `C:\Users\thani\tools\w64devkit\bin`, no Linux headers).

`b2152be2` is a test build for a page of its own, not for the live site. It is new signal processing on the path every picture takes when the setting is on, and it must change
nothing when it is off. Nothing here ran on goggles; the goggles were not connected.

## Files (this folder)
- `repo/` at `b2152be2`; `changes_534c1901_to_b2152be2.diff`: the change (base: 0.3.9-b5, reviewed in phase 21), without the evidence folder.
- In the repo: `mods/analog/view/null4.h` and `null4.c` (the method), `view/view.c` and `view/mrc4.c` (how it is called), `view/settings.c`, `mod.json`, `test/null4_test.c`,
  `test/iqreplay.c`; `mods/analog/README.md`, section "Another transmitter on the channel"; `docs/tangzlol/evidence/null4/` (criteria, simulation, tables).
- The recording the simulation needs is on this PC: `C:\Users\thani\tzmod-iq\good_R8_60s.iqp` (1.8 GB, read only).

## What the developer says (verify, don't trust)
- Setting off (default): the same samples, weights and picture as 0.3.9-b5. `mrc4.c` was only split into functions; `mrc4_test` and `iqlp_test` print the same checksums as before.
- Setting on: four weights a piece of 2048 samples from every 16th sample (least squares constant modulus, two transmitters followed), then `mrc4.c`'s own sum. The radio's hook
  and its loader are not touched; the viewer asks for the four antennas' own samples, as with `cp_offload` off.
- Which one is ours: place, then the camera's line syncs (a Kalman filter of line place and length; `misfit`, `lines_say`), for absences too (`anew`, `doubt`, `trying`, `strange`).
- Nobody else on the air: never worse than by strength in the simulation (tables `results_main`, `results_wild`: echoes and weak signals as well).
- Fresh seeds 7001 to 7016, code unchanged since: all criteria in `CRITERIA.md` met; the cost (E) is estimated, not measured.
- Windows: tsc exit 0; 441 tests, 198 pass, 197 skipped, the same 46 fail as on the base; NDK build ok; `null4_test` also with `-fsanitize=undefined` in trap mode.

## Check
1. `null4.c`: numbers that can go bad (division by nothing, square roots of negatives, NaN from silence or overdriven samples, int8/int16 limits of the weights and the sum, casts to int),
   reads beyond a piece (`step`, `misfit`: from `at - 34` to `at + 128`), the vector types on arm64 (alignment, aliasing), positions that wrap at 2^32, `null4_lines` with fields out of order
   or nonsense.
2. The logic of who is ours. Look for a way in which **a pilot who is alone on the channel** loses the picture because the setting is on: an echo, a weak signal, a fade, the camera
   restarted, a gap in the stream, a channel change, PAL, a camera with a sync unlike the one recorded. And for states it cannot leave.
3. `view.c`: threads and locks (`g_our_lines`, `g_nulled`, `g_null`), a new run, lost samples, switching the setting while it runs (does the picture start again exactly when it has to?),
   `antennas` and `cp_offload` together with it, the buffer of the log's line, a replay from a file, `channel_filter` off (`IQLP_LATE`).
4. Setting off: is it really the same path? Build `mrc4_test` and `iqlp_test` at `534c1901` and here and compare what they print, or show it from the code.
5. The simulation: does it test what it says? Is anything in it kinder than the goggles, and is that told? Run some cases yourself (`nullsim.c`'s head says how), with seeds of your own.
6. The texts (help text, README, evidence README, site in Thai and English): true, no more promised than is known, Thai = English, every key in `en.json` used, credit and licence lines kept.
7. What has to be shown on the goggles, in which order, before anybody flies with it? Is the order in the README ("Trying it out") safe and enough?

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line and a fix. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p22r1-ag\antigravity_p22r1_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
