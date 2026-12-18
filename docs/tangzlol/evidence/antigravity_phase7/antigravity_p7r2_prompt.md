# Antigravity review, round 2 — Tangzlol-FPV Mod analog, port of upstream analog 0.6.0

You are the only reviewer for this round. Be careful and independent; read-only. Do not modify the repository, install
anything, run adb, touch USB devices or deploy. You may build and run tests in a scratch folder outside the repo.

- Repository: `repo/`, detached at `513e6763`. Upstream snapshots: `upstream/b2267d5` (merge base), `upstream/v0.6.0` (11d6449).
- Earlier reports, in the repo: `docs/tangzlol/evidence/codex_phase7/codex_p7r1_report.md` (Codex, HOLD on `887eb125`) and
  `docs/tangzlol/evidence/antigravity_phase7/antigravity_p7r1_report.md` (your round 1, CONDITIONAL PASS on `bfeccf41`).
  What was fixed and what was deferred is listed in each folder's `README.md`.
- Fixes since the port: `bfeccf41` (Codex round 1) and `513e6763` (your round 1). Diff of mods/ and device/:
  `changes_887eb125_513e6763.diff`.

Check:
1. Every finding of BOTH round 1 reports: fixed, deferred, or still open. Is each fix right and complete?
2. Codex's deferred MAJORs, which the developer left as upstream v0.6.0 has them until a test flight:
   (a) with `lock=0`, rows keep being written into the shown buffer in noise (`view/view.c` ~230/257/285/409);
   (b) a format change clearing `due` / zeroing `h1` between the pacer's check and its snapshot (`view/view.c` ~97/120/133/318,
   `view/pace.h` ~174). For each: is it real, is it the same in upstream v0.6.0, could it harm a flight (frozen or torn
   picture, crash, wrong timing kept), and is deferring it acceptable for a beta release? If not, propose the smallest fix.
3. Do the fixes add any new problem? `channels.c` "Live" chip (width in English and Thai fonts, any other place that matches
   on "live"), the new Thai entries and the generated `lang_th.h`, the three files now equal to upstream v0.6.0
   (`entry.c`, `test/entry_test.c`, `test/channels.test.ts`) against fork code such as `aircraft_switch.c`, README and
   mod.json wording against what the build does.
4. No PLL/clock write reachable in the default build (`view/trim.c`, `TZ_CLOCK_FOLLOW`).
5. Re-run the C tests you can (w64devkit gcc is on this machine), including `pace_test.c`.

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line, origin (this port / upstream / old fork) and a fix.
Anything you did not run is NOT RUN. Write the report only to `C:\Users\thani\tzmod-review\p7r2-ag\antigravity_p7r2_report.md`
and end it with one line: PASS, CONDITIONAL PASS or HOLD.
