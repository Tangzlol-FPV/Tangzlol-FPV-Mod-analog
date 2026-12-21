# Antigravity review, phase 16 round 3 — Tangzlol-FPV Mod: analog 0.3.8 (upstream v0.7.0 ported onto 0.3.7)

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices, push or deploy. You may build and run tests in a scratch folder outside the repo.

Round 2 (your report: `antigravity_p16r2_report.md` here) was CONDITIONAL PASS on `af70c807`: 0 BLOCKER, 1 MAJOR (upstream's
decoder bounds), 2 MINOR, 3 NOTE. The developer's fix is one commit, `288209ca` (branch `tz/port-0.7.0`, local only).

## Files (this folder, `C:\Users\thani\tzmod-review\p16r3-ag`)
- `repo/` — at `288209ca`.
- `changes_round2_fixes_af70c807_to_288209ca.diff` — only this round's change (one file, 14 lines added).

## What the developer says changed (verify, don't trust)
- MAJOR 1: `view/radio.c` has a new `held()` (the bytes a frame holds after its header, by format: PH8X2 4 + 2n, IQ8X4 8n,
  IQ8_MRC4 16 + 2n, anything else n). `take_frame()`, right after upstream's unchanged check, returns -1 when
  `h.n > (R.small ? IQP_SMALL_N : 8192u)` or `held(&h) > f->have`. -1 is what a bad magic gives: the stream starts again.
  The developer's reasoning for healthy streams: small pieces carry IQ8_MRC4 with n = 2016 (16 + 4032 = 4048 <= 4080);
  whole frames carry IQ8X4 with n <= 3966 in 8N + 16 bytes, PH8X2 with n <= N in 2N + 4 + 16 bytes, PHASE8 with
  n <= 8176; the hook sends IQ8_MRC4 only in small pieces (`hook/hook.c`), so round-1 NOTE 9's formula stays upstream's.
  `clean()` in `view.c` is not changed.
- MINOR 2 (the 32 trailing bytes of a small piece in `have`): not changed in `have`; `n > IQP_SMALL_N` is now refused
  at the radio.
- NOTE 4: checked against upstream's v0.7.0 release notes on GitHub, which list PR #30 as "analog: cut about 2 ms
  between the antenna and the panel". The site's wording is kept.
- NOTE 5, NOTE 6, MINOR 3: not changed.

Developer ran (Windows) on `288209ca`: `./tg dev build` exit 0, no compiler warnings (only the code-size budget warning
3280995 > 3145728). NOT RUN on this commit: TS tests and `tsc` (last run on `af70c807`; this commit changes one C file),
C tests (need Linux), anything on goggles.

## Check
1. Is round-2 MAJOR 1 closed: with the new check, can any header that passes `take_frame()` still make `clean()`,
   `heard()`, `mrc4_phase()`, `mrc4_iq()`, `pair_phase()`, `iqlp_load8()` or `iqrec_parts()` read past `body + have` or
   write past a block of 8192 (`g_raw`, `OFFSET_BLOCK`, `IQLP_MAX`)? Consider a header whose `fmt` is changed too, and
   frames with IQP_FMT_PAUSE or n = 0.
2. Can the new check refuse a healthy frame in any mode the hook can send (small pieces; whole frames at 10 and 20 MHz;
   one, two or four antennas; IQP_FMT_ANT bits in `fmt`; a pause frame), which would leave the user without a picture?
   This matters more than anything else in this round.
3. New problems in the 14 lines.
4. Say plainly whether anything stops (a) a test page for a hardware test, (b) the live site — and for (b), list only
   what is left.

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line, origin and a fix. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p16r3-ag\antigravity_p16r3_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
