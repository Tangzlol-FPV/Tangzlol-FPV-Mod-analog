# Antigravity review, phase 16 round 2 — Tangzlol-FPV Mod: analog 0.3.8 (upstream v0.7.0 ported onto 0.3.7)

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices, push or deploy. You may build and run tests in a scratch folder outside the repo.

Round 1 (your report: `antigravity_p16r1_report.md` here) was CONDITIONAL PASS on `ea0cfb0f`: 0 BLOCKER, 1 MAJOR, 7 MINOR.
The developer's fixes are one commit, `af70c807` (branch `tz/port-0.7.0`, local only).

## Files (this folder, `C:\Users\thani\tzmod-review\p16r2-ag`)
- `repo/` — at `af70c807`.
- `changes_round1_fixes_ea0cfb0f_to_af70c807.diff` — only the round-1 fixes and the release notes (12 files).

## What the developer says changed (verify, don't trust)
- MAJOR 1: `radio_frame_t` has a new field `have` (`view/radio.h`): the bytes that are there at `body`. `take_frame()`
  (`view/radio.c`, one added line; the rest of the file is still upstream's) sets it to `bytes - sizeof header`
  (`bytes` is `IQP_SMALL_BYTES` for small pieces). `view/view.c` `frame_in()` passes `r->have` to `iqrec_parts()` instead
  of `iqrec_payload()`; the file reader (`-r`) sets `have = 0` (it never records). Upstream's own check at
  `radio.c` (`h.n + sizeof h > bytes`, samples not bytes) and the formula of your NOTE 9 are NOT changed: they are
  upstream's code and the decoder's own bounds are upstream's; say if you think the decoder (not the recorder) can read
  past a piece because of it, as a finding with origin upstream.
- MINOR 2: `mod.json` says 250 millionths; `README.md` says 250, and 10 a refresh.
- MINOR 7: `test/iqrec_test.c` has a block with header and body apart, a header claiming 4080 samples in a 4096 byte
  piece, and `have` 0.
- MINOR 8: `view/dclock.c` names the fork; SPDX + copyright lines on `test/dclock_test.c`, `test/dclock.test.ts`.
- Not changed, left for the hardware test: MINOR 3, 4, 5, 6.
- New: the 0.3.8 entry on the site's home page and about page (`host/web/src/routes/+page.svelte`,
  `host/web/src/routes/about/+page.svelte`), with English in `host/web/lang/en.json`.

Developer ran (Windows) on `af70c807`: `./tg dev build` exit 0, no compiler warnings (only the code-size budget warning
3280883 > 3145728); `tsc --noEmit` exit 0; TS tests for `host/web`, `host/core`, `mods/analog`: 273 tests, 191 pass,
81 skipped, 1 fail (the same one as on 0.3.7); `host/web/test/lang-overlay.test.ts` 3 pass; `test/iqrec_test.c` built with
mingw gcc 64-bit (`-O2 -Wall -Wextra -std=gnu11 -pthread`) and run: prints `ok`, exit 0 — on Windows, not Linux.
NOT RUN: the other C tests (need Linux), anything on goggles.

## Check
1. Each round-1 finding: fixed, partly, or not; anything the fixes broke. For MAJOR 1: is `have` right on every path
   that reaches `frame_in()` (small pieces with and without the twin mapping, with and without `take`; whole frames via
   `radio_next()`; the 8th piece of a transfer), and is `body + have` always inside memory that is valid then?
2. New problems in the changed lines.
3. The release notes: is every statement in the Thai and English 0.3.8 entries true to the code and to what was and was
   not tested? They must not claim a reception or noise fix, must not give a bare in-goggles delay figure (only with
   the whole-system context and tinkerglass as the source), and must say what was not tested. Does the English match
   the Thai?
4. Say plainly whether anything stops (a) a test page for a hardware test, (b) the live site.

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line, origin and a fix. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p16r2-ag\antigravity_p16r2_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
