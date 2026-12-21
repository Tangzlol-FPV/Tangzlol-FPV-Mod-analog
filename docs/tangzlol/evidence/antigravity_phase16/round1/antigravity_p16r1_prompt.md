# Antigravity review, phase 16 round 1 — Tangzlol-FPV Mod: analog 0.3.8 (upstream v0.7.0 ported onto 0.3.7)

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices, push or deploy. You may build and run tests in a scratch folder outside the repo.

This is a release candidate for the **live** install site, so judge it as one.

## Files (this folder, `C:\Users\thani\tzmod-review\p16r1-ag`)
- `repo/` — the fork at `ea0cfb0f` (branch `tz/port-0.7.0`, local only). Its parent `8eb5e32f` is analog 0.3.7, which you
  passed in phase 15 round 3.
- `changes_8eb5e32f_to_ea0cfb0f.diff` — everything this commit changes (46 files).
- `upstream_analog_v0.6.0_to_v0.7.0.diff` — what upstream (tinkerglass-org/tinkerglass-mod-analog, by MacieGx and
  contributors) changed between the release our 0.3.7 was based on and v0.7.0. Paths there are relative to `mods/analog/`.
- `upstream_v0.7.0/` — upstream's v0.7.0 tree (equals `repo/mods/analog/` before our changes).

## What the developer says was done (verify, don't trust)
The upstream diff was applied with `git apply -3 --directory=mods/analog`. Most files applied clean. Hand-resolved:
- `mod.json`: version 0.3.8; cflags keep `-DTZ_HOLD_NOISY_LINES=1 -DTZ_CLOCK_FOLLOW=1 -DTZ_NO_HEADBAND=1` beside
  upstream's; upstream's new `weak_picture` setting kept; the date capability line now says the date is set only when the
  2.4 GHz module could not be put to sleep and was held in reset.
- `view/gfsk.c`, `view/gfsk.h`: upstream's sleep-instead-of-reset logic (PR #26) taken; our `dclock_pending()` is called
  only before the reset fallback; `gfsk_back(int set_date)` keeps our signature and calls `dclock_after_gfsk()` only when
  `set_date`.
- `view/pace.h`, `test/pace_test.c`: upstream v0.7.0 as is. Our drift fit and first-start retry are dropped (they ran only
  with lock 0; we build with `TZ_CLOCK_FOLLOW=1`).
- `view/view.c`: six conflicts. Kept both sides' struct fields; `pace_set` + upstream's `pace_started`/`pace_bound` with
  our `gen` guard; our I/Q recorder (`rec_begin`/`rec_asked`/`rec_end`) kept, now fed with
  `iqrec_parts(&r->u.h, r->body, iqrec_payload(&r->u.h))` because upstream's `radio_direct` leaves a frame's samples at
  `r->body` (inside the USB transfer) instead of `r->u.bytes`; references to our dropped `pace_drift`/`trim_px` removed;
  `radio.log` fields ordered `share, lat, late, set`.
- `view/iqrec.h`: new `iqrec_parts(hdr, body, have)`; `iqrec_frame()` delegates to it.
- `test/gfsk_test.c`: upstream's sleep tests plus our `g_pending`/`g_after`/`g_resets_at_pending` checks.
- `README.md`: 0.3.5–0.3.8 described. Thai for the new/changed settings: `host/web/src/lib/mod-th.ts`,
  `host/web/lang/en.json`, `device/lib/ui/lang/th.txt` + regenerated `lang_th.h`.

Developer ran (Windows): `./tg dev build` exit 0 (13 modules, 65 files; the existing code-size budget warning
3281027 > 3145728); TS tests for `host/web`, `host/core`, `mods/analog`: 273 tests, 191 pass, 81 skipped, 1 fail
("build discovery and bundle reader reject schema-invalid manifests") — the same single failure on the parent `8eb5e32f`
(267 tests, 191 pass, 75 skipped, 1 fail). NOT RUN: C tests (need Linux), `tsc`, anything on goggles. The 0.3.7 date set
has never been run on goggles either.

## Check
1. Merge correctness: compare `repo/mods/analog/` with `upstream_v0.7.0/` file by file. Every difference must be one of
   ours on purpose (the three TZ_ flags' code, iqrec, dclock, latency log fields, Thai/README). Flag any upstream v0.7.0
   line lost, doubled or mis-merged — especially in `view/view.c`, `view/gfsk.c`, `view/radio.c`, `view/pace.h`,
   `view/iq_pack.h`, `hook/`.
2. `view/view.c`: lifetime and bounds of `r->body` where the recorder reads it (is the transfer memory still valid and
   `iqrec_payload()` never past what was received, for both the small-piece and the old frame format?); the `gen` guard
   with `pace_started`/`pace_bound`; real-time priority threads together with our recorder and `TZ_CLOCK_FOLLOW` code in
   `view/trim.c` (which upstream did not touch — does it still fit upstream's new pacer and line-period logic of PR #27?).
3. `TZ_HOLD_NOISY_LINES` in `view/fm_cvbs_demod.c` against upstream's PR #14 (weak picture) and PR #29 (NTSC black) in
   the same file: do they still do what each intends, any double handling?
4. `view/gfsk.c` + `view/dclock.c`: with sleep as the normal path, is every path right — sleep ok (no mark, no date set),
   sleep fails then reset (mark, date set after), wake fails, viewer killed in between, a stale `date.pending` from 0.3.7?
5. IQP_PROTO 3 / new sample constants: anything of ours (iqrec file format, `test/iqreplay.c`, host tools) that still
   assumes the old layout.
6. Would the C tests compile and pass on Linux (read; run if you can)? Does `tsc` pass (run if you can)?
7. Web/Thai strings: keys in `mod-th.ts` / `en.json` / `th.txt` match the English in `mod.json` and the goggles UI exactly.
8. Licence/credit: AGPL notices and change notices on files we changed; credit to upstream kept.
9. Say plainly whether anything stops (a) a test page for a hardware test, (b) the live site.

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line, origin (upstream / fork / merge) and a fix. Anything you
did not run is NOT RUN. Write the report only to
`C:\Users\thani\tzmod-review\p16r1-ag\antigravity_p16r1_report.md` and end it with one line: PASS, CONDITIONAL PASS or HOLD.
