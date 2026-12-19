# Antigravity review, phase 13 round 1 — Tangzlol-FPV Mod analog 0.3.6-1.native: antenna presets (test build)

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices, push or deploy. You may build and run tests in a scratch folder outside the repo.

## What
`0.3.6-1.native` (`8edbd14f`, branch `tz/antenna-presets-0.3.6.1`, detached in `repo/`) is 0.3.5 (your phase 12 PASS on
`9fd66a39`; base here `5f03cf4d`, docs only after it) plus antenna presets. Diff: `changes_5f03cf4d_to_8edbd14f.diff`.

The Owner wants a test build for a few co-developers: they choose a fixed set of antennas while flying analog, to find out
later in flights which set reaches further or covers more directions. The names must say only which antennas are used (no
"longest range" / "most omni" until flown). If you PASS it, the developer will make a standalone mod ZIP of analog
(`tg dev pack`) and give the Owner a private download link; co-developers install it with the live site's "add mod from ZIP"
(developer mode, unverified mods). It is not put on the website or a public release page.

Change:
- `antennas` gets four options after Best one / Two combined / All four: `Fold-outs L+R` (receivers A2, A3 on their fold-out
  antennas), `Middle pair` (A0, A1, the crossed pair), `Headband L+R` (A2, A3 switched to the headband's), `Middle + headband`
  (all four, A2, A3 on the headband's). Settings: `view/settings.{h,c}` (`ANT_PRESET`, exact label match before the old prefix
  match).
- A preset streams all four receivers (`radio_start(RADIO_ALL, IQP_F_FOUR)`) without CP offload, and the goggles combine only
  its receivers: `mrc4_t.use` in `view/mrc4.{h,c}` zeroes the others' power and correlation each frame, so they get weight 0
  and never become the reference.
- New stream flag `IQP_F_HEADBAND` (0x400000, `view/iq_pack.h`). Hook (`hook/hook.c`): `g_hb.fixed` set per stream request for
  `IQP_FMT_IQ8X4` streams (1 + headband flag); `hb_fixed()` called every round of the stream loop after `hb_tick()` keeps both
  switches there (via `hb_switch`, only while the search is held); `hb_reset` clears it. Note this also applies to plain
  "All four" with CP offload off or unavailable (it keeps them on the fold-outs, as before).
- `view/view.c`: flags, `g_mrc4_use` / `g_preset_hb`, flight_log line, restart when the preset changes, HUD shows only the
  preset's antennas (and the headband marks).
- `mod.json`: version `0.3.6-1.native` (the Owner asked for "0.3.6.1 (native)"; the manifest needs SemVer), options, help.
  Thai: `device/lib/ui/lang/th.txt` + regenerated `lang_th.h`; web `host/web/src/lib/mod-th.ts` + `host/web/lang/en.json`.
  README bullet.
- Tests: `test/mrc4_test.c` (presets: two of four equal ~3 dB; left-out antennas have p = 0 and are not the reference; the
  checksum of the old runs is unchanged, 34bd85cb), `test/settings_test.c` (preset parsing).

Developer ran (Windows, w64devkit gcc 16.2): mrc4_test ok; settings_test ok (a copy with a Windows temp path; the repo's uses
/tmp); lang.test.ts + lang-overlay.test.ts 15/15; mods/analog TS tests 2 pass, 54 skipped (need Linux); `pnpm typecheck` ok;
`tg dev build --no-cache` ok: radio_hook.bin 23884 of 24576 bytes (0.3.5: 23858), analog_view 237888 (0.3.5: 236824), a
total code size warning (3204975 > 3145728) that is believed to be there in 0.3.5 too (not re-checked). Not run: Linux suite,
anything on the goggles; nothing has been flown.

## Check
1. Hook safety: `hb_fixed` on the radio's core (writes to pin register 0x5200c818 while the search is held; per round cost;
   interaction with receiver pauses, `pk_ring_stop`/`hb_reset`, CONTINUE/KEEP between chunks, restarts back to stock O4, the
   CP path and its looks; the band search / scan streams). Can it leave a switch on the headband after analog ends or for O4?
2. Correctness of the presets: mask vs lanes (A0..A3 = mask bits 0..3, headband.h's HB_LANE), the MRC reference logic with
   zeroed lanes (stable, no endless loop, no division trouble), the fast gain / clipping logic that still sees all four
   receivers' levels (the hook's gain follows the strongest receiver even if it is not in the preset: is that a problem?),
   HUD, restart paths, `-r` replay, `-F` fixed flags.
3. Settings: old values ("All four" etc.) and the new labels; nothing else parses `antennas` by prefix in a way a new label
   breaks (console, web, catalog, `tg config`); upgrade from 0.3.5 keeps the user's choice.
4. Distribution as a standalone mod ZIP installed over a site that carries 0.3.5 in its bundle: anything that blocks or
   misbehaves (version ordering 0.3.6-1.native vs 0.3.5, the site's own-mods logic, later updates back to the site's build).
   Thai for the new options shows only where core/site are updated: say if that matters.
5. Wording: labels and help (English, Thai) accurate, no overclaim.
6. Re-run what tests you can.

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line, origin (this change / upstream / old fork) and a fix. A
BLOCKER or MAJOR is anything that should stop giving this build to co-developers. Anything you did not run is NOT RUN. Write the
report only to `C:\Users\thani\tzmod-review\p13r1-ag\antigravity_p13r1_report.md` and end it with one line: PASS,
CONDITIONAL PASS or HOLD.
