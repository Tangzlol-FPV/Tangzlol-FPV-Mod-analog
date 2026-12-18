# Antigravity review, phase 9 round 1 — Tangzlol-FPV Mod analog: test build 0.3.4-hold (noisy lines held as in 0.3.3)

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices or deploy. You may build and run tests in a scratch folder outside the repo.

## Why
The Owner flew 0.3.4 (`6ec4b66d`, upstream analog v0.6.0 + this fork) from RAM on 2026-12-18 and reported: latency a little
better, but **the picture flickers with noise more than 0.3.3**. The goggles' own recording of that flight (DJI_0535, 186 s)
shows the flicker as bands of noise speckle that last one field and go, mostly when the signal weakens. `radio_0.3.4_flight.log`
is the flight's radio.log (the last "picture starts" session; picture from t=280 to t=480).

The developer's leading hypothesis (INFERRED, not proven): upstream `8ba6565` ("take a line as torn only with noise in its
blanking", in 0.5.0) clamps a line's noise to `CLEAN_MOST` when its sync tip and back porch are clean, so picture.c's Hold lost
lines no longer replaces such lines with the frame before's, and noise in the picture area is now seen. Other upstream changes
since 0.3.3 that might add flicker: `7336da6` (rows over noise instead of whole fields), `8078aeb` (noise measure in video.h),
the headband antennas (`2b9ea75`; in the recording the headband side was in use ~24 % of the time, with a slightly higher noise
measure, weak evidence).

## What changed
`0.3.4-hold` (`46beb6ed`, branch `tz/port-0.6.0-hold`, detached in `repo/`) = 0.3.4 plus a build flag
`TZ_HOLD_NOISY_LINES` (default 0) in `view/fm_cvbs_demod.c`; `mod.json` sets `-DTZ_HOLD_NOISY_LINES=1` and version
`0.3.4-hold`; a README bullet. Diff: `changes_6ec4b66d_46beb6ed.diff`. Upstream: `upstream/v0.6.0/` and
`upstream/pre-8ba6565/` (the tree just before that commit). Developer's run of `test/torn_test.c` on Windows: flag 0 `ok`
(`torn_flag0.txt`); flag 1 fails as expected (`torn_flag1.txt`: e.g. at deviation x2.0 every line of a clean picture is torn).
For RAM install and a flight comparison only, like the earlier test build 0.3.4-clock (your phase 8 PASS).

## Check
1. **Same as before 8ba6565?** With the flag, is the line-noise path (`d->line_noise[y]`, its use for hsync at ~1226 and in
   picture.c) exactly as upstream before `8ba6565` and as Tangzlol-FPV Mod 0.3.3? Anything else from 8ba6565 or later that the
   flag leaves changed?
2. **Risk of the flag in flight.** With every noisy line torn: Hold lost lines holds at most `HOLD_MAX` frames — can the
   picture freeze, go stale, or strip more than in 0.3.3 (e.g. a transmitter that deviates x1.3–x2.0, a bright sky, a lamp; the
   torn_flag1 results)? Any interaction with upstream changes that 0.3.3 did not have (`7336da6` rows over noise, `8078aeb`,
   `6c98bf9`, the headband looks, the pacer's `P.clear`, burst/`BURST_LINES`, `lost_ok`) that could make it worse than 0.3.3?
   Is anything else (sync, pacer, HUD, recorder) fed by `line_noise`?
3. **Is the hypothesis right?** From the code (and the log, if it helps), which upstream change since 0.3.3 is most likely to
   show more one-field noise bands in a weak signal? If you think another one is more likely (or that the flag will not change
   what the pilot sees), say why and propose the smallest test build for it.
4. **Build and metadata.** The default build unchanged (flag 0)? `mod.json`/README text right? `0.3.4-hold` RAM-only (as in
   phase 8: pre-release SemVer).
5. Re-run the C tests you can (w64devkit gcc), including `torn_test.c` with and without `-DTZ_HOLD_NOISY_LINES=1`,
   `video_test.c`, `sync_test.c`, `pace_test.c`.

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line, origin (this change / upstream / old fork) and a fix. A
BLOCKER is anything that should stop a RAM test flight of 0.3.4-hold. Anything you did not run is NOT RUN. Write the report
only to `C:\Users\thani\tzmod-review\p9r1-ag\antigravity_p9r1_report.md` and end it with one line: PASS, CONDITIONAL PASS or
HOLD.
