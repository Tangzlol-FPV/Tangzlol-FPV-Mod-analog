# Antigravity review, phase 22 round 4 — Tangzlol-FPV Mod analog 0.4.0-b1: another transmitter on the channel is nulled

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb, touch USB devices, push or
deploy. You may build and run tests in a scratch folder outside the repo (C compiler: `C:\Users\thani\tools\w64devkit\bin`, no Linux headers).

Round 3 (`17443357`) was CONDITIONAL PASS; your report is in `repo/docs/tangzlol/evidence/antigravity_phase22/round3/`. `322937d9` answers it. Only the difference. It is a test build for a page of its own
that says "simulated only, bench first, do not fly with it yet", not for the live site. Nothing here ran on goggles.

## Files (this folder)
- `repo/` at `322937d9` (a git checkout); `changes_17443357_to_322937d9.diff`: new since round 3, without the evidence folder.
- The recording: `C:\Users\thani\tzmod-iq\good_R8_60s.iqp` (read only); `docs/tangzlol/evidence/null4/nullsim.c`, `cases.py`.

## What the developer says (verify, don't trust)
- R3-1: `since_other` is gone. `null4_lines` learns `THEIRS` only while `other` is set, and `other` is set only by having been there beside ours (8 ms, with ours' lines seen, or 100 ms without lines), by a
  change-over that ours' own lines made, or by `THEIRS`, so nobody is known by their own lines alone. `other` stays over bursts: its place is kept (`seat`), and it is given up after 8 ms of somebody elsewhere
  (`moved`), 20 ms of silence, a change-over or a gap. An echo of ours (our lines through a whole field) is not another one. `shown` no longer drops for a burst.
- Found with a test for your case: after a new start, another camera's lines run past where ours used to be, two lines in a row were enough to exchange the names, and `THEIRS` then made that lasting. Lines of
  `OURS` that were not seen for `LOST` have to fit through a whole field now (`whole` in `lines_say`).
- R3-2: lengths are in samples; without lines ours has to be heard for 100 ms in a row. R3-3: `tried` in `null4_gap()`. R3-4: the site's texts name the sync flywheel; iqreplay takes the sum by strength with a
  message when `-y 0`. R3-5: seen here as well: when a burst hides the moment in which ours goes, and both places are alike, the other one takes ours' name; the page tells what to do then. Left as it is.
- `null4_test` has "the other pilot left" (fails on `17443357`), and passes with `-fsanitize=undefined,float-divide-by-zero` in trap mode.
- The `results_*.txt` and the numbers in the READMEs are still those of `6b542543` and are being made again with this code; do not review the numbers.
- Windows: tsc exit 0; 441 tests, 198 pass, 197 skipped, the same 46 fail as on the base; NDK build ok.

## Check
1. R3-1 to R3-4: your own cases again (C, D, E, S1e, the 20.5 ms burst), the solo pilots with bursts, two pilots with absences.
2. What `seat`, `moved`, `whole` and the learning of `THEIRS` can break. A state in which a pilot who is alone does not see the own picture for more than a second or so.
3. Nothing changed with the setting off.
4. Is it good enough for the test page?

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line and a fix. Anything you did not run is NOT RUN. Keep it to what is new.
Write the report only to `C:\Users\thani\tzmod-review\p22r4-ag\antigravity_p22r4_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
