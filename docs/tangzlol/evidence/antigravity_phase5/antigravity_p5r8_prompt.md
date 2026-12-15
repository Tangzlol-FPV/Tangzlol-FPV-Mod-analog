# Review request — Phase 5 round 8 (answer to your round 7; NOT on the goggles, NOT pushed)

You are the independent reviewer. Read-only: do not modify, commit or push anything in `C:\Users\thani\tzmod-review\p5r8\repo`
(detached at `567dd5b`). Do not install anything, do not run adb, do not touch any USB device, do not deploy or call any Cloudflare
or GitHub API. You may run read-only git commands and compile C on this PC into a folder of your own outside the repo
(w64devkit gcc at `C:\Users\thani\tools\w64devkit\bin`). Anything you cannot run is NOT RUN.
Write your report to `C:\Users\thani\tzmod-review\p5r8\antigravity_p5r8_report.md` and nothing else.

Your round 7 report (`docs/tangzlol/evidence/antigravity_phase5/antigravity_p5r7_report.md`) was CONDITIONAL PASS on `bc3c039`
with MINOR-1..4. The answer is `git diff bc3c039..567dd5b`:
- MINOR-1: `flight_log`'s line is back to 512 bytes (later.h unchanged) rather than growing later.h.
- MINOR-2: `, whole fields` on the `field` line too; README.md and LATENCY.md say `field` is not comparable with `panel`.
- MINOR-3: LATENCY.md formula, rolling shutter (same row, side by side), waiting ~10 s for the panel to follow and checking
  `panel` mode afterwards, light source (no PWM, no ramp), DVR off, picture shape, mean ± SD, VFR check, the 1-2 ms limit.
- MINOR-4: `G.*` copied to locals under `G.mu`, `snprintf` after unlocking.
- NOTE-6: read `panel` with `ahead`; hook/USB changes can move A without B.
Developer-reported: `./tg dev build --only=analog --no-cache` (NDK r27c, Windows) no warning. NOT RUN: goggles, Linux.

Please check each fix does what it says and broke nothing (in particular that the longest realistic 10 s line, with the latency
part and `whole fields`, fits in 512 bytes with its newline), list anything still open at BLOCKER or MAJOR, and anything new.
For each finding give: severity (BLOCKER / MAJOR / MINOR / NOTE), file:line, what is wrong, and a concrete suggested fix.
Say plainly what you did not check or could not run. End with one line: PASS, CONDITIONAL PASS, or HOLD.
