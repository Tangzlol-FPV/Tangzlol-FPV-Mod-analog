# Antigravity review, phase 16 round 4 — Tangzlol-FPV Mod: the goggles' rail shows the fork's version

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices, push or deploy. You may build and run tests in a scratch folder outside the repo.

Round 3 was CONDITIONAL PASS on `288209ca` (0 BLOCKER, 0 MAJOR). Since then: `de44997b` (only review evidence under
docs/) and this change, `988be8fc`: the Owner asked that the goggles' menu rail show our version.

## Files (this folder, `C:\Users\thani\tzmod-review\p16r4-ag`)
- `repo/` — at `988be8fc`.
- `changes_de44997b_to_988be8fc.diff` — the change (device/lib/ui/draw.c and a new test).
- `pane_038_rail.png` — the developer's host render of the pane's top left (thai_driver `pane`).

## What the developer says changed (verify, don't trust)
- `device/lib/ui/draw.c`: `#define TZ_FORK_VERSION "0.3.8"`; the brand's second line was the fixed
  "mod Tangzlol_FPV thai" and is now "mod Tangzlol_FPV " TZ_FORK_VERSION when that is at most `rail.w - 20` (280) px
  wide in TG_FONT_SMALL, else "Tangzlol_FPV " TZ_FORK_VERSION; drawn centred with `text_fit` as before.
  Measured on the host: 274 px for 0.3.8.
- `device/lib/ui/test/fork_version.test.ts`: TZ_FORK_VERSION equals `mods/analog/mod.json`'s version.
- Developer ran (Windows): device/lib/ui tests 23 pass; `./tg dev build` exit 0 (only the code-size budget warning);
  `tsc --noEmit` exit 0. NOT RUN: Linux, goggles.

## Check
1. The change: correctness (the two static strings, the pointer named FORK, widths, centring, text_fit), any place that
   still expects the old text (tests, translation table `lang_th.h` / `th.txt`, docs, the web), and whether the
   translation layer in draw.c could alter or mis-shape this string.
2. Credit: "TinkerGlass" stays above as before; nothing else of the brand block changed.
3. Whether anything stops redeploying the 0.3.8 test page with this commit.

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line and a fix. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p16r4-ag\antigravity_p16r4_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
