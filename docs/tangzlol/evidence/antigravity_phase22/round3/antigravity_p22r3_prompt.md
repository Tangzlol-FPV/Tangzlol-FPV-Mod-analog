# Antigravity review, phase 22 round 3 — Tangzlol-FPV Mod analog 0.4.0-b1: another transmitter on the channel is nulled

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb, touch USB devices, push or
deploy. You may build and run tests in a scratch folder outside the repo (C compiler: `C:\Users\thani\tools\w64devkit\bin`, no Linux headers).

Round 2 (`6b542543`) was CONDITIONAL PASS; your report is in `repo/docs/tangzlol/evidence/antigravity_phase22/round2/`. `17443357` answers it. This round is about the difference only. It is a
test build for a page of its own that says "simulated only, bench first, do not fly with it yet", not for the live site. Nothing here ran on goggles.

## Files (this folder)
- `repo/` at `17443357` (a git checkout, `6b542543` and `b2152be2` are in it); `changes_6b542543_to_17443357.diff`: new since round 2, without the evidence folder.
- The recording: `C:\Users\thani\tzmod-iq\good_R8_60s.iqp` (read only); `docs/tangzlol/evidence/null4/nullsim.c`, `cases.py`.

## What the developer says (verify, don't trust)
- N1: `null4_gap()` clears `again`, `stays`, `came` after 3 ms and `doubt`, `trying`, `other` after 0.2 s; without known lines "ours is there" needs 20 ms in a row in ours' name; who stays alone does so
  whatever comes in ours' name now and then. `null4_test`: "back after 11 s" (seed 1 fails on `6b542543`).
- N2: a change-over clears `other` and `stays`. N3: `tried` goes with the one that was tried. N4: `NOW` and `THEIRS` expire before `anew`. N5: guarded; `null4_test` passes with
  `-fsanitize=undefined,float-divide-by-zero` in trap mode.
- N6: `later.h`'s text and the line are 800. N7: the clamp in iqreplay; `nullsim` counts a field as ours only when it is more like ours than like the other one's, and does not write past its fields.
- N8: texts. `sync_flywheel` off: `null_set()` is 0 then, so the sum by strength (and the radio's second core) is used; help text and README say so.
- New, from your table of two pilots with bursts: the weak cases came from "who stays alone is ours" (`stays`), which gave the other pilot ours' name when a burst had cleared `other`. It needs now
  that no other one was known in the last ten seconds (`since_other`), and an echo of ours is not "another one" (`run`). `2TX equal, gone 5 s anew + bursts`: 12 of 12 runs right instead of 5;
  gone 12 s (a battery's change), anew, with bursts: 10 of 10.
- The `results_*.txt` and the numbers in the READMEs are still those of `6b542543` and are being made again with this code; do not review the numbers.
- Windows: tsc exit 0; 441 tests, 198 pass, 197 skipped, the same 46 fail as on the base; NDK build ok.

## Check
1. Is each of N1 to N8 answered? Your own cases again, above all the solo lock-out (R5, R5c) and the two-pilot absences.
2. What `since_other` can break: a solo pilot who had another pilot around some seconds ago (the other one left), then a gap or an absence with bursts; two pilots who swap places; a state that
   cannot be left within a second or so while only one transmitter is on the air.
3. `null_set()`/`cp_set()` with `sync_flywheel` switched while it runs; nothing changed with the setting off.
4. Is it good enough for the test page?

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line and a fix. Anything you did not run is NOT RUN. Keep it to what is new.
Write the report only to `C:\Users\thani\tzmod-review\p22r3-ag\antigravity_p22r3_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
