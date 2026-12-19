# Antigravity review, phase 13 round 2 — Tangzlol-FPV Mod analog 0.3.6-1.native: antenna presets (test build)

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices, push or deploy. You may build and run tests in a scratch folder outside the repo.

Your round 1 (`antigravity_p13r1_report.md` here) was CONDITIONAL PASS on `8edbd14f`: 0 BLOCKER, 0 MAJOR, 4 MINOR, 10 NOTE.
`2165b502` (detached in `repo/`) fixes some of them. Diff: `changes_8edbd14f_to_2165b502.diff`.

Done:
- MINOR 1, 2 and NOTE 2: `mods/analog/README.md` now says the HUD keeps all four rows with only the preset's lit, that the
  level and the gain still come from all four receivers (compare presets by the picture), and that the new choices are
  English on the live site. No code change for MINOR 1 in this test build.
- NOTE 3: comments on `IQP_F_HEADBAND` (`view/iq_pack.h`) and `g_hb.fixed` (`hook/hook.c`) say IQP_FMT_IQ8X4 / not CP.
- NOTE 6: `hb_fixed()` inside `#ifndef HOOK_RAW_TEST`.
- NOTE 8: the `mrc4_test.c` label.
Left as they are: MINOR 3 (old fork, site UI), NOTE 1, 4, 5, 7, 9, 10. MINOR 4 and NOTE 1 go into the install notes the Owner
gives the co-developers with the ZIP (attach only the ZIP, do not tick analog in the list; attach it again when using the site
later, or the site puts 0.3.5 back).

Developer ran (Windows, w64devkit gcc): mrc4_test ok (checksum 34bd85cb unchanged); `tg dev build --no-cache` ok,
radio_hook.bin 23884, analog_view 237888 (same as 8edbd14f).

## Check
1. Each fix is right and complete, and the diff changes nothing else (the hook's code path is unchanged apart from the
   `#ifndef`).
2. Whether anything left as it is should still stop giving this build to co-developers.
3. Re-run what you can.

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line, origin and a fix. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p13r2-ag\antigravity_p13r2_report.md` and end it with one line: PASS,
CONDITIONAL PASS or HOLD.
