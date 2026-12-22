# Antigravity review, phase 18 round 1 — Tangzlol-FPV Mod 0.3.9-b2: brightness, contrast and colour

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices, push or deploy. You may build and run tests in a scratch folder outside the repo. A C compiler for this PC is
at `C:\Users\thani\tools\w64devkit\bin` (add it to PATH for your own commands only).

The project is a fork of tinkerglass (AGPL-3.0-or-later): a mod that shows analog FPV video on the DJI Goggles 3. The base, `26c97200`,
is 0.3.9-b1 (signal alarm + finder; you passed it in phase 17, Linux CI passed, the Owner tried it on the bench). `a6592703` adds picture
controls. It is meant for a TEST page only.

## Files (this folder)
- `repo/` at `a6592703`; `changes_26c97200_to_a6592703.diff`; `adjust_bar_host_render.png` (the new bar drawn on the PC, English then Thai).

## What the developer says (verify, don't trust)
1. `mods/analog/tone.h`: settings, file `picture.conf`, the packed word, the arithmetic. `view/picture.c` `field_tone`: applied in the scaler
   thread (real-time, SCHED_FIFO) after `field_calm` and before `picture_across`, on the lines just decoded. One value for a whole field. All
   zero = returns at once, the picture bit for bit as before.
2. `tone_line`/`tone_colour` use the compiler's vector types in 16 bits; no overflow; the same as `tone_luma`/`tone_chroma` for every level.
3. `spark_line` now reads the line before's colour from `m->c[k][c][l - 1]` instead of `f->c[c][l - 1]`, claimed identical after `field_calm` in
   every branch (held, not mixed, mixed). A test fails if that is undone.
4. The OSD text thresholds (225, 80) move with the settings (`osd_white`, `osd_black`, set by `picture_begin`, then `field_tone`).
5. `view/hud.c`: the HUD's normal-priority thread listens on `analog/picture.sock` inside its 200 ms wait; the value is one relaxed atomic word.
   `view.c` reads `picture.conf` once at start. `adjust.c`: the bar; saves 1.5 s after the last change and on close.
6. Quick bar with seven tiles (1624 px wide).
7. Windows: tsc exit 0; 438 tests, 196 pass, 196 skipped, the same 46 fail as on the live base `924b47df` (they need Linux); `tone_test.c` passes;
   `picture_test.c` built and run by hand on Windows: ok with its old checksums. NDK build ok. `hud_test.c` (Linux) only type-checked: NOT RUN.
   Nothing tried on goggles; the time `field_tone` takes there is not measured.

## Check
1. The real-time path: is the new work bounded, on data the decoder's thread does not touch at the same time, done exactly once a line, also in the
   chase and whole-field paths, dropped fields, 4:3, 16:9 and Native 2x? Any alignment, aliasing or signed-shift trouble in the vector code on aarch64
   clang and on gcc? Odd widths?
2. Claim 3 and 4: right in all branches, including `g_calm` off, held lines, first field, PAL/NTSC switch?
3. HUD thread: does the changed wait keep the 200 ms cadence the alarm counts on, stop at once, never spin, and handle a failing socket? The order
   of closing, unlinking and releasing the overlay lock against a next viewer.
4. `adjust.c`: saving, crash between change and save, a viewer that restarts meanwhile, the popup race with the quick bar, idle closing, flash wear.
5. File parsing with hostile or cut text; ranges; `tone_pack` with negative values.
6. Quick bar: indices, focus, geometry, `analog.3` in `mod.json`.
7. Texts: README, safety.md, site Thai and `en.json`, `th.txt`: same meaning, nothing claimed that is not known. 0.3.9-b1's notes now say "tried on
   real goggles on the bench and worked, not flown", which is the Owner's own report of 2026-12-22.
8. License headers, version in `mod.json` = `TZ_FORK_VERSION`, anything that would break a test page built from this commit.

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line and a fix. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p18r1-ag\antigravity_p18r1_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
