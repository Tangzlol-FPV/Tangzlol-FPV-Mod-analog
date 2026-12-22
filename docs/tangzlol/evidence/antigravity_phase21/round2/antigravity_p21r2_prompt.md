# Antigravity review, phase 21 round 2 (short) — Tangzlol-FPV Mod 0.3.9-b5: candidate for the live site

You are the only reviewer. Read-only: do not modify the repository, install anything, run adb, touch USB devices, push or deploy. You may build and run
tests in a scratch folder outside the repo (C compiler: `C:\Users\thani\tools\w64devkit\bin`, no Linux headers).

Round 1 was CONDITIONAL PASS on `4355df0f` (0 BLOCKER, 0 MAJOR, 5 MINOR; report in `repo/docs/tangzlol/evidence/antigravity_phase21/round1/`).
`c6a4d876` answers it; `changes_4355df0f_to_c6a4d876.diff` is all of it.

The developer says: MINOR 1 (compare-and-swap in `stock_ui_start`, and also in `watch_ready`, where the UI's thread could have overwritten the end of the wait), 2 and 3
(`mod.json`, `mod-th.ts`, `en.json`), 4 (the claim about the menu bar's speed is gone from the site) and 5 (texts), NOTE 1 (the log tells "cannot be watched"), 2 (`leave_step`
returns whether it consumed the marker) and 5 (four antennas) are done. NOTE 3 and 4 are left as they are. Windows: tsc exit 0; 438 tests, 195 pass, 197 skipped, the same 46 fail as on
the live base; NDK build ok. Linux tests NOT RUN since b3. b5 itself has not been on goggles; the Owner reports b4 "works" there.

Check only: are these changes right, do they bring anything new that is wrong, are the Thai and English texts true and equal, and may a TEST page be built from `c6a4d876`? Say again what is still
needed before the live site. The live site stays at 0.3.8.

Label findings BLOCKER / MAJOR / MINOR / NOTE with file:line. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p21r2-ag\antigravity_p21r2_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
