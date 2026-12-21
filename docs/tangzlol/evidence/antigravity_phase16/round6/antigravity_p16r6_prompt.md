# Antigravity review, phase 16 round 6 — Tangzlol-FPV Mod 0.3.8: the Linux gate

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices, push or deploy. You may build and run tests in a scratch folder outside the repo.

Round 5 was CONDITIONAL PASS on `dfcda6a0`; the one gate left for the live site was the Linux C tests. Since then:
`238faa9b` (round 5 evidence, README line), then the Owner allowed running the repo's own CI workflow on GitHub's Linux
runners. The first run failed in one upstream test; `5175254e` changes that test (4 lines); the second run's build job
passed. `22fd9f48` adds the CI results as evidence.

## Files (this folder, `C:\Users\thani\tzmod-review\p16r6-ag`)
- `repo/` — at `22fd9f48`, the commit to deploy from (HEAD of `tz/port-0.7.0`).
- `changes_238faa9b_to_22fd9f48.diff` — the test change and the CI evidence file.
- In the repo: `docs/tangzlol/evidence/antigravity_phase16/round5/linux_ci_2026-12-21.md` (the developer's summary of both
  runs; the raw logs are on GitHub, runs 50812044395 and 50813488333 of hyiplistchecker-gif/Tangzlol-FPV-Mod-analog —
  you may read them over the web if you can, otherwise mark the numbers as REPORTED).

## What the developer says (verify, don't trust)
- `mods/analog/test/channels.test.ts`: the layout test looked for the exact text " · 5600 MHz (-100 dB)" in the
  "Cleanest" card. `mods/analog/channels.c:531-547` sizes the chip from the width of "Cleanest" (which this fork's UI
  draws in Thai, `device/lib/ui/lang_th.h`), and leaves "MHz" out when the detail no longer fits. The test now accepts
  either form and then runs its unchanged overlap and overflow checks on the text that was drawn.
- With that, on Linux: 1100 tests, 1089 pass, 11 skipped, 0 fail; device build, site build and built-site test passed.
- The container job still has one failure: `host/web/test/lang-overlay.test.ts` calls `git ls-files` and the container
  image has no git. The same test passes in the native job.

## Check
1. Is the developer's explanation of the first failure right (read channels.c, draw.c's translation, lang_th.h, the test and
   `mods/analog/test/draw_log.c`)? Is accepting the shorter form a fair change to the test, or does it hide a real layout
   problem on the goggles (Thai text in the chip, the detail beside it, both cases All and Common)?
2. Does the changed test still check everything it checked before for the form that is drawn?
3. Should the container-only failure block the live site?
4. With this, is your Linux gate for the live site lifted? Say plainly what, if anything, still blocks deploying 0.3.8 to
   the live site from this commit.

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line and a fix. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p16r6-ag\antigravity_p16r6_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
