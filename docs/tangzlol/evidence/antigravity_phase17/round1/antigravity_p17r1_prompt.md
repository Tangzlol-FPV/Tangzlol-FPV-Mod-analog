# Antigravity review, phase 17 round 1 — Tangzlol-FPV Mod 0.3.9-b1: signal alarm and lost-drone finder

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices, push or deploy. You may build and run tests in a scratch folder outside the repo.

The project is a fork of tinkerglass (AGPL-3.0-or-later): a mod that shows analog FPV video on the DJI Goggles 3. The base,
`924b47df`, is live (analog 0.3.8). `9adcd948` adds two things. It is meant for a TEST page only, not the live site.

## Files (this folder, `C:\Users\thani\tzmod-review\p17r1-ag`)
- `repo/` — at `9adcd948`. `changes_924b47df_to_9adcd948.diff` — the whole change.
- `finder_card_host_render.png` — the finder's card drawn on the PC by the project's own draw code (English, then Thai).

## What the developer says (verify, don't trust)
1. **Alarm** (`mods/analog/view/alarm.h`, called from the reception HUD's thread in `view/hud.c`, 5 times a second, normal priority):
   beeps when the picture is weak, torn or gone; armed by 3 s of good picture; setting `signal_alarm` Off/Soft/Loud, default Soft.
2. **Finder** (`finder.c`, `finder.h`, `finder_draw.h`): a popup opened from the quick bar; the viewer sends it numbers by a Unix
   datagram; it beeps faster with a stronger signal. While it is open the alarm is silent.
3. **Player** (`beeper.c`, `beep.h`): a thread in DJI's UI process (`dji_glasses`, preloaded) that receives datagrams, validates
   them and plays them with DJI's `BuzzerManager::playBack`, found by dlsym, as `mods/sounds/sounds.c` already does.
4. No change to the radio (`hook/`), `view/load.c`, the decoder or the pacing. The picture's real-time threads are not touched
   (`view.c` only adds a count to the 10 s log line).
5. Tests on Windows: `tsc --noEmit` exit 0; mods + ui + web tests 436: 194 pass, 196 skipped, 46 fail; the same 46 fail on
   `924b47df` (they need Linux). The NDK device build of analog succeeded. `beeper_test.c` and `hud_test.c` (Linux) were only
   type-checked with the NDK: **NOT RUN**. Nothing was tried on goggles.

## Check
1. Safety of DJI's UI process: can anything that arrives on the socket, or a missing symbol, a restart of the UI, a full or dead
   socket, a thread failure, hang or crash `dji_glasses`, hold its buzzer mutex for long, or leak descriptors into its children?
2. The viewer: can the new code in the HUD thread delay or block the picture, or the exit of the viewer (the service kills it
   after 0.9 s)? Data races? Does `flight_report`'s line still fit and match its format arguments?
3. Alarm logic: false alarms (Wi-Fi bursts, channel change, landing and switching the VTX off, weak from the start), missed alarms,
   endless beeping. Is `quality`/`cvbs_ok` used as `hud_params` really defines them? Are the README's times and thresholds right?
4. Finder logic: thresholds against an empty channel (-83 to -92 dB in our logs), integer and float edges, `best == 0` as "none yet",
   the ring in `finder_trend`, stale numbers, a second instance, the popup lock race with the quick bar, closing.
5. Quick bar with six tiles: indices, focus, fit on the 1920 px screen, `menu` entry numbers in `mod.json`.
6. Texts: do README, `mod.json` help, the site's Thai (`+page.svelte`, `about/+page.svelte`, `mod-th.ts`), `en.json` and `th.txt` say the
   same, and nothing more than is known (no claim that it was flown, none about reception or range)?
7. License headers, version in `mod.json` = `TZ_FORK_VERSION`, anything that would break a test page built from this commit.

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line and a fix. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p17r1-ag\antigravity_p17r1_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
