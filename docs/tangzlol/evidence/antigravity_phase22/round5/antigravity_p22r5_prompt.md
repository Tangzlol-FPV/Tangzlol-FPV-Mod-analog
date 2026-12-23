# Antigravity review, phase 22 round 5 — Tangzlol-FPV Mod analog 0.4.0-b2: another transmitter on the channel is nulled

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb, touch USB devices, push or
deploy. You may build and run tests in a scratch folder outside the repo (C compiler: `C:\Users\thani\tools\w64devkit\bin`, no Linux headers).
The PC is also running long simulations at the same time: give your own runs time.

Round 4 (`322937d9`) was CONDITIONAL PASS; your report is in `repo/docs/tangzlol/evidence/antigravity_phase22/round4/`. 0.4.0-b1 is on a test page since. `7b462c28` answers it. Only the
difference. It is a test build for a page of its own that says "simulated only, bench first, do not fly with it yet", not for the live site. Nothing here ran on goggles.

## Files (this folder)
- `repo/` at `7b462c28` (a git checkout); `changes_322937d9_to_7b462c28.diff`: new since round 4, without the evidence folder.
- The recording: `C:\Users\thani\tzmod-iq\good_R8_60s.iqp` (read only); `docs/tangzlol/evidence/null4/nullsim.c`, `cases.py`.

## What the developer says (verify, don't trust)
- **What is new in kind**: `tips()` looks for the lowest level of each line-long stretch (16 samples in every 48) of what a slot's weights give, and counts how often it follows the last one a line later
  (+1, or -2). 24 are a camera: `here(m, q)`. FM noise does not get there however long it lasts; a camera does within 2 ms, 96 % of the time at 4.6 dB and 58 % at 3.1 dB (simulated).
  It replaces `AGAIN_LONG`, `THERE`, `seat`/`moved`: a burst never resets `silent[]` while ours is gone, is never tried (`doubt`), never makes `other`, never ends `shown` (`without`).
- R4-1: `not_known()` also forgets that `THEIRS` was seen; a field that is not the other one's ends `other` only when its lines were not seen for `LOST` (`null4_lines`).
- R4-2: a trial needs `here(m, 1)`; a turn with `known == 1` exchanges `silent[]`, `again[]`, `tips[]`.
- R4-3: `run` is reset, `whole` looks at every line. R4-4: `null4_gap`. R4-5: a place is no reason any more to forget that somebody is the other one.
- `sight` needs three more lines that fit than do not (`seen`). `whose()`: who has a camera and was heard a moment ago is not taken for the one who has been silent for 3 ms and eight times as long.
- One who is heard alone, has our lines eight times in a row and is not known as another one, is ours at once (an echo's place). `other` comes from eight lines that are not ours, or as before after 8 ms.
- Your r4_checks.c (all sections) and test_d_solo.c: no lost piece outside bursts but S1e's one second. `null4_test` has new tests; it passes with `-fsanitize=undefined,float-divide-by-zero` in trap mode
  (before the last small change).
- Known and left: our drone switched on anew within half a second while another one is on, both moving at 10 m/s among reflections: 1 of 16 runs stays with the other one (also in b1).
- The `results_*.txt` and the numbers in the READMEs are still b1's and are being made again; do not review the numbers.
- Windows: tsc exit 0; NDK build ok. The whole test suite runs after this.

## Check
1. R4-1 to R4-5: your own cases again.
2. What `tips()`/`here()` can break: a real camera that is not seen as one (PAL, weak syncs, OSD, noise, fades, short frames), a state in which a pilot who is alone does not see the own picture for more
   than a second or so, a pilot with a strong echo.
3. Nothing changed with the setting off.
4. The site's new sentence (Thai and English): is it true?
5. Is it good enough for the test page? What has to be done before a flight, as far as code review can say?

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line and a fix. Anything you did not run is NOT RUN. Keep it to what is new.
Write the report only to `C:\Users\thani\tzmod-review\p22r5-ag\antigravity_p22r5_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
