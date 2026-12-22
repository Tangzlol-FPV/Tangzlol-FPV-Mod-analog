# Antigravity review, phase 17 round 2 — Tangzlol-FPV Mod 0.3.9-b1: signal alarm and lost-drone finder

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices, push or deploy. You may build and run tests in a scratch folder outside the repo. A C compiler for this PC is
at `C:\Users\thani\tools\w64devkit\bin` (add it to PATH for your own commands only).

Round 1 was CONDITIONAL PASS on `9adcd948` (0 BLOCKER, 1 MAJOR, 11 MINOR; the report is in
`repo/docs/tangzlol/evidence/antigravity_phase17/round1/`). `23478f0a` answers it. It is meant for a TEST page only.

## Files (this folder)
- `repo/` at `23478f0a`; `changes_9adcd948_to_23478f0a.diff` (the fixes); `changes_all.diff` (the whole feature against the live `924b47df`).

## What the developer says (verify, don't trust)
- Fixed: #1 (no radio frame yet: `FINDER_NO_DB`, no beep, no best, the finder still counts as live), #2, #3 (`found` flag), #4 (`FIND_PAST` 13), #5
  (`finder_side`), #6 (channel placed after the level), #8, #9, #10 (`mod.json`), #11 (retry limited to 2 s, unlink on a thread failure), #12.
- Not changed: #7 (the 640-byte line, only with TZ_NO_HEADBAND=0), #11's flood of invalid datagrams (needs a local root process).
- Windows: tsc exit 0; 436 tests, 194 pass, 196 skipped, the same 46 fail as on `924b47df`; NDK build ok. `beeper_test.c` and `hud_test.c` NOT RUN
  (Linux), type-checked only. Nothing tried on goggles.

## Check
1. Is each fix right and complete, and does it bring anything new that is wrong? Run `finder_test.c` if you can.
2. Do Thai and English on the site still match line by line (`en.json`), and do the texts say no more than is known?
3. Does anything speak against a test page built from this commit?

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line and a fix. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p17r2-ag\antigravity_p17r2_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
