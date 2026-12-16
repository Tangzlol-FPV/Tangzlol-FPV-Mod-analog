# Review request — Phase 5 round 10 (answer to your round 9; going on the goggles in RAM for a flight test)

You are the independent reviewer. Read-only: do not modify, commit or push anything in `C:\Users\thani\tzmod-review\p5r10\repo`
(detached at `1960803`). Do not install anything, do not run adb, do not touch any USB device, do not deploy or call any Cloudflare
or GitHub API. You may run read-only git commands and compile and run C on this PC into a folder of your own outside the repo
(w64devkit gcc at `C:\Users\thani\tools\w64devkit\bin`). Anything you cannot run is NOT RUN.
Write your report to `C:\Users\thani\tzmod-review\p5r10\antigravity_p5r10_report.md` and nothing else.

Your round 9 report (`docs/tangzlol/evidence/antigravity_phase5/antigravity_p5r9_report.md`) was CONDITIONAL PASS on `b6b2fbc`
with MAJOR-1 and MINOR-2..4, NOTE-5. The answer is `git diff b6b2fbc..1960803`:
- MAJOR-1: `pace_fit` only on good looks; a jump of more than PACE_TRIM_JUMP (600 us) between good looks clears the fit;
  PACE_TRIM_RMS 400 -> 200 us.
- MINOR-2: `pace_set` clears `p->trim`; the giving-up path sets it to 0; `pace_now` reads `trimmed` with h, v, at, warm.
- MINOR-3: your option (b) plus (a): `pace_again(missed, tries, first)` uses PACE_LATER_FIRST 600 us only for the picture's first
  setting (`G.p.sets == 0` read with the rest in `pace_now`); later settings keep PACE_LATER 900 as upstream.
- MINOR-4: `, failed` in the radio.log `panel set` part.
- NOTE-5: the 40-minute test also runs PAL (bounds set from a comparison with upstream: PAL settings 3/3/4/5 -> 3/3/3.5/3.75 for
  -2..+6 ppm... see LATENCY.md; mean lead at PAL +4/+6 ppm 0.10/0.04 ms worse, nothing late). Jump rejection is not unit-tested.
Developer-reported: pace_test prints `ok`; `./tg dev build --only=analog --no-cache` no warning. NOT RUN: goggles, Linux.

Please check each fix does what it says and broke nothing; in particular re-run your step-jump scenario (+1400 us at 90 s) and
your slow-warming-camera scenario against the new code, and check the worst-case radio.log line length again.
For each finding give: severity (BLOCKER / MAJOR / MINOR / NOTE), file:line, what is wrong, and a concrete suggested fix.
Say plainly what you did not check or could not run. End with one line: PASS, CONDITIONAL PASS, or HOLD.
