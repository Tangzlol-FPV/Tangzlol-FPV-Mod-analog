# Antigravity review, phase 20 round 2 (short) — Tangzlol-FPV Mod 0.3.9-b4: dead menu buttons after a power cycle

You are the only reviewer. Read-only: do not modify the repository, install anything, run adb, touch USB devices, push or deploy. You may build
and run tests in a scratch folder outside the repo (C compiler: `C:\Users\thani\tools\w64devkit\bin`, no Linux headers).

Round 1 was CONDITIONAL PASS on `c870347b` (0 BLOCKER, 0 MAJOR, 4 MINOR; report and logs in `repo/docs/tangzlol/evidence/antigravity_phase20/round1/`).
`0ff1b40b` answers it; `changes_c870347b_to_0ff1b40b.diff` is all of it.

The developer says: MINOR 1 (`stock_ui_unknown`), 2 (the wait ends for an armed aircraft or one chosen meanwhile; `leave_step` before `service_resume`), 3 (five looks in a
row; one log line after the loop), 4 (texts) and NOTE 1 (the focus is followed, not latched) are done; `watch_ready` looks every 100 ms. Windows: tsc exit 0; 438 tests,
195 pass, 197 skipped, the same 46 fail as on the live base; NDK build ok. Linux tests NOT RUN for b4. Nothing tried on goggles.

Check only: are these changes right, do they bring anything new that is wrong (the loop's exits, `g_coming`, `leave_step` early with a service that already runs, the 30 s
fallback), and may a TEST page be built from `0ff1b40b`? The live site stays at 0.3.8.

Label findings BLOCKER / MAJOR / MINOR / NOTE with file:line. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p20r2-ag\antigravity_p20r2_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
