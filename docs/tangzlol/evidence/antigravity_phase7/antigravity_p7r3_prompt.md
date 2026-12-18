# Antigravity review, round 3 — Tangzlol-FPV Mod analog, port of upstream analog 0.6.0

Read-only, careful, independent. Do not modify the repository, install anything, run adb, touch USB devices or deploy.
You may build and run tests in a scratch folder outside the repo.

- Repository: `repo/`, detached at `34873d49`. Upstream snapshot: `upstream/v0.6.0` (11d6449).
- Your round 2 report (CONDITIONAL PASS on `513e6763`): `docs/tangzlol/evidence/antigravity_phase7/antigravity_p7r2_report.md`.
- The fix: `34873d49`, diff of mods/ and device/ in `changes_513e6763_34873d49.diff`. It follows the fix you proposed in 2(b)
  for the format-change race in `pace_now()` (`G.gen`, and no setting with `h1`/`v1` of 0), and shortens Thai "Sweep error".

Check:
1. Does the `pace_now()` change close both windows you described (A: zero timing given to `screen_stop`; B: `pace_set` keeping
   a zero or stale timing as `set`)? Walk every path: same `gen` and ok / not ok; `gen` changed by `camera_rate()` (set=0) and by
   `field_end()` at `GONE_AFTER` (set may stay 1); the early return when `due` is 0 or `h1`/`v1` are 0 (does the pacer loop then
   spin, block, or wait properly?). Anything left inconsistent: `G.on`, `G.p.h`/`v`/`vsync`, `G.p.due`, `trim`/`clock`,
   `G.set_*` for radio.log, `trim_set(0)`.
2. Does it change behaviour when nothing switches (the normal flight) in any way, for `lock=0` and `lock=1`?
3. Is the Thai "ผิดพลาด" for "Sweep error" right and does it fit; any other use of that English key?
4. Any new problem. Re-run `pace_test.c` and the other C tests you can.

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line, origin and a fix. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p7r3-ag\antigravity_p7r3_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
