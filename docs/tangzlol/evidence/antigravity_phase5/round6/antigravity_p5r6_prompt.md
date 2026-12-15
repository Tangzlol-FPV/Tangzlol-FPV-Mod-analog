# Review request — Phase 5 round 6 (PC replay harness `mods/analog/test/iqreplay.c`)

You are the independent reviewer. Read-only: do not modify, commit or push anything in `C:\Users\thani\tzmod-review\p5r6\repo`
(detached at `060b4fd`). You may compile and run in a temporary folder outside the repo. Write your report to
`C:\Users\thani\tzmod-review\p5r6\antigravity_p5r6_report.md` and nothing else.

New since round 5 (PASS on `958c376`): `git diff 958c376..060b4fd -- mods/` = `mods/analog/test/iqreplay.c` (new) and a README paragraph.
Purpose: an offline, single-thread replay of a recorded `.iqp` file through the viewer's reception code, to get repeatable numbers
(fields, clear fields, noise, lines on time, a hash of every field's luma, per-step CPU time on the PC) before any reception change is made.
Owner's priority is latency; this tool must not be mistaken for a latency measurement.

A real recording exists at `C:\Users\thani\tzmod-iq\good_R8_60s.iqp` (1.8 GB, 60 s, IQ8_MRC4, NTSC camera, good signal). You may read and replay it; do not modify or copy it elsewhere.
gcc is at `C:\Users\thani\tools\w64devkit\bin`. Developer's results are in `docs/tangzlol/evidence/phase5/README.md` (last section).

Please check:
1. Fidelity: compare iqreplay's frame-to-field steps with `view.c` (`clean()`, `block_done()`, `decode()`, `field_end()`, `replay()`, and how `main` sets up `D` and the settings). List every difference that could change the decoded picture or the counted statistics (for example order of calls, `lost` handling, `sure`/measure, offset_regain/epoch, the `n > IQLP_MAX` clamp, where noise is counted, the clear-field rule, per-second `on_time`). Say for each whether it matters for a recording with lost = 0.
2. Correctness and robustness of the C (bounds on a malformed file, option parsing, the hash, the PGM dump index, timing calls, 64-bit arithmetic, behaviour on Windows vs Linux).
3. Whether the statistics and the hash are a sound regression baseline, and what they would miss (for example chroma, line_noise, timing within a field).
4. Whether the printed CPU split is measured soundly (timer overhead per frame, what is and is not included) and whether the README/evidence wording about it and about latency is honest.
5. If you can, build it yourself and run it on the recording; report your numbers and whether the hash for default settings equals `6ababc5f23798054`.

Classify findings BLOCKER / MAJOR / MINOR / NOTE with file:line. State what you did not check or run. End with one verdict line: PASS, CONDITIONAL PASS or HOLD.
