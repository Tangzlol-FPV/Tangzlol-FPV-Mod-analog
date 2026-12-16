# Review request — Phase 5 round 9 (panel pacing change for latency; going on the goggles in RAM for a flight test)

You are the independent reviewer. Read-only: do not modify, commit or push anything in `C:\Users\thani\tzmod-review\p5r9\repo`
(detached at `b6b2fbc`). Do not install anything, do not run adb, do not touch any USB device, do not deploy or call any Cloudflare
or GitHub API. You may run read-only git commands and compile and run C on this PC into a folder of your own outside the repo
(w64devkit gcc at `C:\Users\thani\tools\w64devkit\bin`). Anything you cannot run is NOT RUN.
Write your report to `C:\Users\thani\tzmod-review\p5r9\antigravity_p5r9_report.md` and nothing else.

Context: `docs/tangzlol/evidence/phase5/LATENCY.md` has the first internal measurement on the goggles (R8, NTSC, 2026-12-16):
the rows' lead (`ahead`) started at 1.9 ms for an aim of 1.0 ms, grew linearly by about 6.7 ppm (not PACE_SLOWER's 2) to 6.0 ms
in 10.8 minutes, then the panel was set again (ahead 0.9 ms, `panel` 8.1 -> 2.8 ms); `panel - ahead` stayed near 2.1 ms.
Every change of the panel's timing stops it for ~10 ms (a visible blink), per the comment in `view/pace.h`.
The Owner wants to fly-test a latency improvement from the goggles (RAM install, reverts at reboot).

The change is `git diff 60edfd0..b6b2fbc` (one commit, plus the docs):
1. `view/pace.h`: `PACE_LATER` 900 -> 400 us: a first panel start more than 0.4 ms late is done once more (pace_again; at most one
   more for a lateness under PACE_LATEST). Not covered by the simulation (pace_test does not model start retries).
2. `view/pace.h`: a least-squares fit of `ahead` against the panel's time (`p->vsync`) since the last setting (`pace_fit`,
   `pace_drift`, with a residual check); when the panel is set again anyway (the existing bad-lead path in `pace_end`),
   `pace_trim` predicts, from the measured drift, the drift of the timing `pace_timing` would pick from the camera's rate and
   of the one it would pick for a target of `h*v*(1+PACE_SLOWER)/(1+d)`, and keeps the latter (`p->trim`) only if it is
   non-negative and smaller. `pace_timing` uses `p->trim` when set. No setting is added.
3. `test/pace_test.c`: `pace_again` check updated; new 40-minute simulated flights with the camera's rate measured -2..+6 ppm off.
4. `view/view.c`: `radio.log`'s 10 s line gets `, drift X ppm` and, after a setting, `| panel set HxV from the rate|drift,
   N tries, off X ms, warm X ppm` (values copied under `G.mu` in `pace_now` and in `flight_report`, formatted after unlock).
Developer-reported: pace_test (w64devkit gcc) prints `ok`; `./tg dev build --only=analog --no-cache` (NDK r27c) no warning.
Developer's simulation comparison (not in the repo): 40 min, rate +2/+4/+6 ppm off: settings 3/4/6.75 -> 2/2/2.5, mean lead
-0.06..-0.24 ms; -2 and 0 ppm identical to upstream; 10 min: only +6 ppm differs.

Please check, with emphasis on flight safety of the picture (no tearing, no giving up to whole fields, no extra blinks in flight):
1. Correctness of pace_fit/pace_drift/pace_trim (units: x in s, y in us so the slope in us/s is ppm; sign: a growing lead means
   the panel is slower; the prediction `(1+d)*h*v/now - 1`), numeric precision, what happens with a fit contaminated by a jump
   (camera off/on without pace_new, a fade, the `moved` case, PAL/NTSC switch), PACE_TRIM_SEEN/MAX/RMS choices.
2. pace_trim is called inside pace_end with the panel's current h,v: is `pace_timing` safe to call there (state it reads, `p->trim`
   left 0 except the return), and is the trim cleared/kept correctly (`pace_new`, `pace_set`, later settings, the `off` path)?
3. PACE_LATER 400: the effect on `pace_now`'s start loop (`tries`, `fast`, STARTS), worst-case number of starts/blinks at the
   beginning, interaction with `pace_again(missed, tries)` for tries >= 2, and whether 400 is too tight given the start jitter.
4. view.c: threads/locks, the new G fields, the line length (must stay under later.h's 512 bytes with the newline in the worst
   case: all parts present), formats.
5. Anything that should stop the Owner from RAM-installing this for a flight test.

For each finding give: severity (BLOCKER / MAJOR / MINOR / NOTE), file:line, what is wrong, and a concrete suggested fix.
Say plainly what you did not check or could not run. End with one line: PASS, CONDITIONAL PASS, or HOLD.
