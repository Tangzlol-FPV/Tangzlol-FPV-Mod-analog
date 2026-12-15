# Review request — Phase 5 round 7 (latency figures in radio.log; NOT on the goggles, NOT pushed)

You are the independent reviewer. Read-only: do not modify, commit or push anything in `C:\Users\thani\tzmod-review\p5r7\repo`
(detached at `bc3c039`). Do not install anything, do not run adb, do not touch any USB device, do not deploy or call any Cloudflare
or GitHub API. You may run read-only git commands, and you may compile C on this PC into a folder of your own outside the repo
(w64devkit gcc is at `C:\Users\thani\tools\w64devkit\bin`). Anything you cannot run is NOT RUN.
Write your report to `C:\Users\thani\tzmod-review\p5r7\antigravity_p5r7_report.md` and nothing else.

Context: Phase 5 of the Tangzlol-FPV Mod analog fork (tinkerglass fork, AGPL-3.0-or-later) is about analog reception, and the
Owner put latency first: a measured baseline before any change to the reception code, and no latency traded for heavier
filtering. The viewer (`mods/analog/view/view.c`) already measures, per row while the panel follows the camera (`view/pace.h`,
"chasing the beam"), the time from the row being complete on the air to the panel showing it (`G.sum`, `G.max`, `G.n`, `G.tears`
under `G.mu`), and prints it in `report()`, which runs only when the viewer is started by hand without the service (`!g_status`).
On the goggles the service runs it with `g_status` set, and only `flight_report()` writes `radio.log` every 10 s.

The change is `git diff 191dd24..bc3c039` (one commit):
- `mods/analog/view/view.c`: `flight_report()` reads and resets `G.n/G.sum/G.max/G.tears` under `G.mu` and appends
  ` | panel X ms (max Y), ahead Z ms, missed W%` (and `, whole fields` when `G.p.off`) to its 10 s line; when there were no such
  rows, ` | field X ms` from `g_out.lat_sum/g_out.shown` (the non-following path) since the last line. `flight_log`'s line buffer
  grows from 512 to 768 bytes. Nothing else in the viewer changes.
- `mods/analog/README.md`: what the new figures mean and what they do not include.
- `docs/tangzlol/evidence/phase5/LATENCY.md` (Thai): the two measurements (camera-to-eye filmed at 240 fps by the Owner, and the
  internal figure), procedure, caveats.
Developer-reported: `./tg dev build --only=analog` (Android NDK r27c, Windows) compiles with no warning, with and without cache;
`mods/analog/test/*.test.ts` on Windows: 2 pass, 56 skipped (they need Linux), 0 fail. NOT RUN: anything on the goggles; the
viewer on a PC (it does not build on Windows); Linux.

Please check:
1. Correctness and safety of the `view.c` change: threads and locks (which thread runs `flight_report`, which ones write `G.*` and
   `g_out.*`, lock order with `C.mu` taken just before, any chance of blocking the picture's threads or the 10 s writer), reading
   `g_out.shown`/`g_out.lat_sum` that another thread writes without a lock (the existing `report()` does the same), the reset of
   `G.*` (is anyone else relying on them accumulating when `g_status` is set?), formats and argument order, the buffer size and
   truncation (`vsnprintf` into `line + n`, the `\n` written after), integer overflow, division by zero.
2. Does `panel` really mean what README.md and LATENCY.md say (read `pace_rows`, the `all = t + w - (sent - ...)` expression,
   `V.sent`, `P.sent`, "but for the radio's constant delay"), in both NTSC and PAL, and when the panel gives up (`G.p.off`)?
   Is anything in the wording misleading (e.g. implying it is camera-to-eye)?
3. Does the change alter latency, timing or CPU of the picture path at all?
4. LATENCY.md: is the 240 fps method sound (resolution, number of events, light source, position in the picture with a
   beam-chasing panel, rolling shutter of the phone, comparing with upstream's figure), anything missing or wrong?
5. Anything that should stop the Owner from putting this build on the goggles (RAM install) to read the figures.

For each finding give: severity (BLOCKER / MAJOR / MINOR / NOTE), file:line, what is wrong, and a concrete suggested fix. Say plainly
what you did not check or could not run. End with one line: PASS, CONDITIONAL PASS, or HOLD.
