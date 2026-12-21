# Antigravity review, phase 16 round 5 — Tangzlol-FPV Mod 0.3.8: before the live site

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices, push or deploy. You may build and run tests in a scratch folder outside the repo.

Round 4 was CONDITIONAL PASS on `988be8fc` (0 BLOCKER, 0 MAJOR, 0 MINOR). Your open gates for the LIVE site were: a flight
test of 0.3.8 on goggles, and the Linux C tests. Since then: `ef5d927a` (review evidence only), the Owner flew 0.3.8 from
the test page on 2026-12-21, and `dfcda6a0` rewrites the "not known yet" line of the 0.3.8 notes (Thai home, Thai about,
`host/web/lang/en.json`) to say what that flight showed. The Owner now asks to prepare the live site
(https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/, now on 0.3.5).

## Files (this folder, `C:\Users\thani\tzmod-review\p16r5-ag`)
- `repo/` — at `dfcda6a0`.
- `changes_ef5d927a_to_dfcda6a0.diff` — the wording change (3 files).
- `flight_2026-12-21_excerpts.txt` — unedited lines the developer copied read-only from the goggles after the flight.

## What the developer says (verify against the excerpts, don't trust)
- The goggles ran build `ef5d927a` (0.3.8). Recording DJI_0549: 17:33:08 to 17:36:41 local, 212.2 s, 12719 frames.
- radio.log in that span: synced 100%, noise 0.1%, decoder/ring loss 0, no pauses or restarts, "missed 0.0%", panel
  about 1.3 ms with single peaks to 18.0 ms, signal -38 to -76 dB.
- Clip creation date right; no "clock: was N s behind" line on either boot of 2026-12-21 (last one 2026-12-18).
- The service log of the later boot says "the 2.4 GHz module is quiet": the sleep path ran, so the held-reset + date-set
  path (dclock) has still never run on goggles. The service log of the flight's own boot was overwritten: not seen.
- One flight, one NTSC camera, one VTX. PAL untested. Linux C tests still NOT RUN (developer has Windows only).
- Developer ran after the change (Windows): `tsc --noEmit` exit 0; host/web tests 75 tests, 74 pass, 1 skipped, 0 fail.

## Check
1. The new wording (Thai and English): is every statement supported by the excerpts, no more and no less? Is anything
   overstated (in particular about reception, sync, delay, or the date fix)? Do the Thai and English say the same? Does
   every Thai string changed in the two .svelte files still have its exact key in `en.json`?
2. The excerpts themselves: anything in them that speaks against putting 0.3.8 on the live site (for example the panel
   peaks of 18.0 ms, the lines after the signal ends at 17:36:30, "weak=" counts)?
3. Is this evidence enough to lift your flight-test gate for the live site? Say plainly what still stands open and
   whether each open item should block the live site or be stated on it. The heading still says "(test version)".
4. Anything else in `repo/` at `dfcda6a0` that would make a live build from this commit wrong (`host/web/build-tangzlol.sh`,
   versions in `mods/analog/mod.json` and `device/lib/ui/draw.c`, NOTICE and credits).

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line and a fix. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p16r5-ag\antigravity_p16r5_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
