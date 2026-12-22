# Antigravity review, phase 20 round 1 — Tangzlol-FPV Mod 0.3.9-b4: dead menu buttons after a power cycle

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices, push or deploy. You may build and run tests in a scratch folder outside the repo (C compiler:
`C:\Users\thani\tools\w64devkit\bin`, no Linux headers).

The Owner, on 0.3.9-b3 (`3efb47f1`, which you reviewed in phase 19; Linux CI passed), reported: no menu button does anything, only pushing the
joystick up opens our quick bar. The goggles had been switched off and on with analog on. The state was read over adb while it lasted.

## Files (this folder)
- `repo/` at `c870347b`; `changes_4d987182_to_c870347b.diff`.
- `goggles_logs_excerpt.txt` (unedited lines) and `all_starts_lines.txt` (the lines the table of 42 starts is made from).

## What the developer says (verify, don't trust)
1. No process held a grab or popup.lock; the UI got the keys, and DJI's trace says "handled in group DuGlobalDialogs::GlobalDialogLayer" from the first
   popup's end on, and before that (23:25:23) "in group ZV902::Application" with a focus path without DuOSD::View. So the focus was wrong before any popup of
   ours in that start: 0.3.9-b3's new closing order is not the cause.
2. The bad start never logged "OSDLayer changed ... true, true" nor "updateFocus 35: focus on osd layer". Its UI was up at +6.1 s, analog's service started at +5.0 s. In
   39 of 42 logged starts with analog on last the UI came first. Two more had analog first (2026-12-11, 2026-12-21); how their buttons were is not known.
3. So: probably analog taking the radio while DJI's UI still comes up. Likely, not proven.
4. The fix: `stock_ui_ready` (`stock_ui.c`): the root's Focus is the DuOSDView, looked at on the UI's thread; `resume_now` (`entry.c`): 5 s at least, 1 s after that, 30 s at
   most, with a warning in the log. Only for analog that was on last. This race is upstream's too and in our live 0.3.8.
5. Phase 19 round 2's MINOR 1 and NOTE 1 (`keys_grab`) are done.
6. Windows: tsc exit 0; 438 tests, 195 pass, 197 skipped, the same 46 fail as on the live base; NDK build ok; `entry_test.c` (Linux) type-checked only: NOT RUN. Nothing tried
   on goggles.

## Check
1. Claims 1 to 3 against the logs. Is another cause more likely (0.3.9-b3's changes, the tutorial line, core.display, the install)? What would tell them apart?
2. `watch_ready`: threads, the offset 0x98 (core.display uses it), a UI without the symbols, `install()` failing so that `stock_ui_start` never runs, a DJI dialog or menu
   open from the start, a UI restart while analog's service already runs.
3. `entry.c`: `g_coming` (what the UI shows meanwhile), an aircraft that arms during the wait, a press on ANALOG or an aircraft chosen during it, the service's own restart, the time
   until a pilot has the picture back after a power cycle.
4. `keys_grab`: the clock and the log line; two devices.
5. Texts: README, site Thai/English: is likely told as likely? Versions.
6. Does anything speak against a test page built from this commit? What must be shown on the goggles before the live site?

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line and a fix. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p20r1-ag\antigravity_p20r1_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
