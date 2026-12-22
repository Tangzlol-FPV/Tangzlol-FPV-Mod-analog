# Antigravity review, phase 21 round 1 — Tangzlol-FPV Mod 0.3.9-b5: candidate for the live site

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb, touch USB devices, push or
deploy. You may build and run tests in a scratch folder outside the repo (C compiler: `C:\Users\thani\tools\w64devkit\bin`, no Linux headers).

`4355df0f` is meant to become the live version after 0.3.8 (`924b47df`), once the Owner has flown it and says so. Its parts were reviewed one by one in phases 17 to 20 (reports in
`repo/docs/tangzlol/evidence/`): signal alarm and finder (b1), picture settings (b2), faster quick bar (b3), waiting for DJI's UI at a start (b4). Linux CI passed for b1, b2 and
b3; it runs on this commit next. The Owner tried b1, b2 and b4 on the goggles on the bench: "works" each time; the dead buttons of b3 did not come back with b4 so far.
Nothing has been flown.

## Files (this folder)
- `repo/` at `4355df0f`; `changes_0ff1b40b_to_4355df0f.diff`: new since phase 20 round 2; `changes_live_to_4355df0f.diff`: everything against the live version.

## What the developer says (verify, don't trust)
- Phase 20 round 2's MINOR 1 and 2 and NOTE 1 and 2 are done (`entry.c`, `ui_settled`, `o4`, `chosen`; `stock_ui_unknown` once the wait is over).
- The site's four entries for b1 to b4 are one entry now (Thai, English, "Version history" and the bullet); the README keeps the builds' history.
- Windows: tsc exit 0; 438 tests, 195 pass, 197 skipped, the same 46 fail as on the live base; NDK build ok.

## Check
1. The new changes: every way out of the wait, the three log lines, `g_coming` 0, `chosen` and `service_resume`, `stock_ui_unknown` before `stock_ui_start` has run.
2. The whole difference to the live version, as one: do the parts work together (the HUD's thread now does the HUD, the alarm, the finder's numbers and the picture's socket; the quick bar's pages;
   the UI process has the beeper's thread)? Anything that only shows when seen together: start-up, channel change, leaving analog, recording, sleep, uninstall, an update from
   0.3.8 (old files, settings kept), going back to 0.3.8 (`picture.conf`, `signal_alarm` left behind)?
3. `mod.json`: capabilities and help texts true and complete for what the mod does now.
4. Site entry: true, complete, Thai = English, nothing claimed that is not known; every key in `en.json` used.
5. What must be shown before the live site, and what may stay open and be told on it?

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line and a fix. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p21r1-ag\antigravity_p21r1_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
