# Antigravity review, phase 22 round 2 — Tangzlol-FPV Mod analog 0.4.0-b1: another transmitter on the channel is nulled

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb, touch USB devices, push or
deploy. You may build and run tests in a scratch folder outside the repo (C compiler: `C:\Users\thani\tools\w64devkit\bin`, no Linux headers).

Round 1 (`b2152be2`) was HOLD: your report is in `repo/docs/tangzlol/evidence/antigravity_phase22/round1/`. `6b542543` answers it. It is a test build for a page of its own, not for the live site.
Nothing here ran on goggles.

## Files (this folder)
- `repo/` at `6b542543`; `changes_b2152be2_to_6b542543.diff`: new since round 1 (without the evidence folder); `changes_534c1901_to_6b542543.diff`: the whole change against 0.3.9-b5.
- The recording: `C:\Users\thani\tzmod-iq\good_R8_60s.iqp` (read only). `docs/tangzlol/evidence/null4/nullsim.c`'s head says how to build and run the simulation, `cases.py` has the kinds of flight.

## What the developer says (verify, don't trust)
- F1: reproduced (50 to 70 % of the fields with your options, now 98 to 99 %). Bursts more often than every 20 ms kept ours' name "heard" for ever, so its silence never grew. Now ours counts as
  there only while its lines are seen (they are looked at with ours alone as well); what comes without them has to stay 8 ms (`AGAIN_LONG`); who is heard alone for 20 ms and is not known to be
  another one is ours (`stays`, `other`: known after 8 ms beside ours, or by its lines). `null4_test` has bursts, an absence and a new start; `results_alone` has your case and harder ones.
- F2, F4, F6, F7: done as you said (a trial is limited in samples now); `null4_test` fails on `b2152be2` for F1, F2, F4 and F6. F5: `begin` drops what was told before.
- F3: two parts. The measure counted a pure delay as loss: judged with any delay within a sample, 30 ns cost 2.2 dB (median), not 4.3. And where what stands out beside ours is no transmitter or
  has our lines, the sum by strength is taken when it is about as clear: no loss at 10 ns, 0.4 dB at 20, 1.3 at 30 ns. The README's step 2 looks for it on the goggles.
- F8: `share` is 232 bytes and the words are shorter; `later.h`'s 640 is as it was (the settings at the line's end are cut when everything is in it at once).
- F9: `null4_gap()` for view.c and iqreplay; `beside()` clamps; `replay()` counts its rounds. F10: help text, site and README say less; the README's table has the weak rows and the worst runs.
- F12: the simulation has the 20 MHz bias (`-dc 3`) and `mrc4.c` as "by strength" now; what it leaves out is listed in the evidence README. The README's steps for the goggles follow yours.
- The tables: seeds 10001 to 10016, looked at for the first time, code unchanged since. All criteria met.
- Windows: tsc exit 0; 441 tests, 198 pass, 197 skipped, the same 46 fail as on the base; NDK build ok.

## Check
1. Is each finding really answered? Run your own cases of round 1 again (F1, F3, the edge tests), with other seeds.
2. What the new rules can break: a pilot alone whose lines are not told (`sync_flywheel` off, a picture too weak to decode, PAL), one who flies for minutes, one whose drone is gone for 0.1 s to
   20 s with and without bursts; two pilots, ours gone and back, with and without bursts. States that cannot be left.
3. `null4.c` again for numbers that can go bad and for reads beyond a piece, now that lines are looked at with ours alone too.
4. `view.c`, `iqreplay.c`: the changes, and that with the setting off nothing changed.
5. The texts: true, no more promised than is known, Thai = English.
6. Is it good enough for a test page that says "simulated only, try it on the bench first, do not fly with it yet"?

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line and a fix. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p22r2-ag\antigravity_p22r2_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
