# Antigravity review, phase 12 round 1 — Tangzlol-FPV Mod analog 0.3.5: public release

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices, push or deploy. You may build and run tests in a scratch folder outside the repo.

## What
`0.3.5` (`9fd66a39`, branch `tz/release-0.3.5`, detached in `repo/`) is the release of `0.3.4-nohb` (your phase 11 PASS
on `27b6a605`): the same code (flags `TZ_HOLD_NOISY_LINES=1`, `TZ_CLOCK_FOLLOW=1`, `TZ_NO_HEADBAND=1`) with your phase 11
release items done. If you PASS it, the Owner has ordered it pushed to the public repo (branch `tangzlol/main`, now
`171803a9` on the remote) and the website deployed (https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/ and `/en/`), where
users install it permanently.

Diffs: `changes_nohb_27b6a605_to_9fd66a39.diff` (everything but docs since phase 11). `stat_live_171803a9_to_9fd66a39.txt`:
all files changed since what is on the public repo now (includes the whole upstream 0.6.0 port, reviewed in phases 6–11).

Done for release (please verify each):
- `mods/analog/mod.json`: version `0.3.5`; "(this test build only)" removed from the /dev/mem clock capability; the three
  headband clauses removed from the help of `antennas`, `sync_flywheel`, `cp_offload` (they now match the existing Thai keys).
- `mods/analog/README.md`: antennas row; the four test-build bullets collapsed into one 0.3.5 bullet; credits line.
- `host/web/src/lib/mod-th.ts`: Thai for the new `description` and `search_on_open.help`; `host/web/lang/en.json` lines.
- Web: a new "อัปเดตล่าสุด" card on the home page and a new top entry in "ประวัติเวอร์ชัน" on about, Thai + English (en.json);
  about's list line. Please check the claims against the evidence: flights of 2026-12-18 (0.3.4, 0.3.4-hold,
  0.3.4-holdclock; logs in `repo/docs/tangzlol/evidence/antigravity_phase9..11` and your reports). The 0.3.3 figure 3.8–8 ms
  is from the 0.3.3 release notes; holdclock's panel was flat 3.1–3.2 ms. No flight was made with the headband off.
- Developer ran (Windows): `npx tsx --test` on `host/web/**` and `mods/analog/**`: 131 tests, 76 pass, 0 fail, 55 skipped;
  C tests headband/pace/video/picture ok; `./tg dev build` ok (analog 0.3.5); `host/web/build-tangzlol.sh` ok (both
  editions; not deployed).

## Check
1. Each release item above is right and complete; nothing in mod.json, README, web or catalog still calls 0.3.5 a test
   build wrongly or mentions the headband as used. Anything the web installer / catalog / update check rejects or mishandles
   for an upgrade from 0.3.3 (installed now on users' goggles) to 0.3.5 (settings kept? new settings defaults?).
2. The web texts (Thai and English): accurate, no overclaim, figures in context, honest about what is not known. Suggest
   exact wording fixes if needed.
3. Anything in the whole upstream 0.6.0 port that should block a public release now that it goes to every user (settings
   migration from 0.3.3, the goggles' Thai UI table for changed English strings, safety of new capabilities).
4. Re-run what tests you can.

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line, origin (this change / upstream / old fork) and a fix. A
BLOCKER or MAJOR is anything that should stop the public release. Anything you did not run is NOT RUN. Write the report only to
`C:\Users\thani\tzmod-review\p12r1-ag\antigravity_p12r1_report.md` and end it with one line: PASS, CONDITIONAL PASS or HOLD.
