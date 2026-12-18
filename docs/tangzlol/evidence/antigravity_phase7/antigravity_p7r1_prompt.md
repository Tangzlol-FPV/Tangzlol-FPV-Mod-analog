# Independent code review: Tangzlol-FPV Mod analog, port of upstream analog 0.6.0 (commits 887eb125 and bfeccf41)

You are an independent reviewer. Another reviewer may look at this change separately; do not look for or rely on its report.
Work read-only:
- The repository is `C:\Users\thani\tzmod-review\p7r1-ag\repo`, detached at `bfeccf41` (the port is `887eb125`; `0e3af9de`
  adds the plan `docs/tangzlol/DEV_PLAN_0.6.0.md`; `bfeccf41` fixes another reviewer's first round, see its message). Do not modify, commit or push it.
- Do not install anything, do not run adb or touch any USB device, do not deploy, do not call any API that writes.
- You may run read-only git commands, read public GitHub pages, and compile and run C into a folder of your own outside the
  repo (w64devkit gcc: `C:\Users\thani\tools\w64devkit\bin\gcc.exe`). Anything you cannot run, say NOT RUN; never write PASS
  for something not run.
- Write your report to `C:\Users\thani\tzmod-review\p7r1-ag\antigravity_p7r1_report.md` and nothing else.

## Background
A fork of tinkerglass (AGPL-3.0-or-later) for DJI Goggles 3. `mods/analog/` receives analog 5.8 GHz FPV video with the
goggles' own radio; `view/` is the viewer: FM demodulation, NTSC/PAL decoding, and writing rows into the picture on the panel
about 1 ms before the panel draws them. `view/pace.h` is the pacer that keeps the panel's refresh just behind the camera.
Latency comes first in this fork: nothing may add latency for a heavier filter.

The fork's analog was upstream `b2267d5` plus its own changes (version 0.3.3): in `pace.h`, a late first start is done again
above 0.4 ms (`PACE_LATER_FIRST`), and a re-set of the panel uses the measured drift of the lead (`pace_fit`/`pace_trim`,
`trim` in pixels); in `view.c`, latency figures and the panel's last setting in radio.log; a raw I/Q recorder (`view/iqrec.h`).

## The change
`git diff 64282ba5..bfeccf41` (saved as `changes_64282ba5_bfeccf41.diff`; port message in `commit_message.txt`,
fix message in `git log -1 bfeccf41`).
Upstream trees for comparison, line endings normalised: `upstream\b2267d5` (the merge base) and `upstream\v0.6.0`
(https://github.com/tinkerglass-org/tinkerglass-mod-analog tag v0.6.0 = 11d6449). Made as a file-level three-way merge:
- files the fork never changed: upstream's v0.6.0 as is, including `hook/` and `channels.c` (the fork's `channels.c` was
  upstream's older `a53b9805`, never changed by the fork); after `bfeccf41` also `entry.c`, `test/entry_test.c`,
  `test/channels.test.ts` (the fork's were older upstream copies too);
- conflicts resolved by hand in `view/pace.h`, `view/view.c`, `test/pace_test.c`, `mod.json`, `README.md`:
  - upstream's clock follow (`lock`, `trim` in ppm, `learnt`, `clock`, `pace_fit(p)`) is the main path;
  - the fork's two changes stay, only when `lock` is 0, renamed `trim_px`, `pace_drift_fit`, `pace_drift_clear`, `pace_trim_px`;
  - `pace_again(missed, tries, lock, first)` joins both conditions; `G.set_trim` is 2 when the clock follows;
  - `flight_log` returns int (the fork's recorder waits on it) with upstream's 640-byte line;
- `view/trim.c`: `TZ_CLOCK_FOLLOW` 0 by default: `trim_open` returns -1 before touching the device tree or /dev/mem, so in this
  build nothing writes the panel's PLL, and `trim_back` (service.c) writes nothing either. Plan step C would build with 1.
- `mod.json` version `0.6.0-tz.1` (provisional); Thai for the new channel page in `device/lib/ui/lang/th.txt` (+ generated
  `lang_th.h`).

## Developer-reported results (Windows 10, w64devkit gcc, not independent)
- Each `mods/analog/test/*_test.c` built alone (`gcc -O2 -std=gnu11 -w ... -lm`): exit 0 for antenna, burst_gain, colour,
  cp_mrc4, despike, fastgain, gain, headband, offset, pace, picture, sync, torn, video. iqrec_test exits 2 and settings_test 3,
  the same on the fork before the port. The others do not build on Windows (POSIX headers): NOT RUN.
- pace_test: with `pace_trim_px` forced to return 0, 16 FAILs (the fork's drift path is still tested with `lock` 0).
- `./tg dev build` passes, with a warning: code size 3201165 bytes exceeds the 3145728 byte budget.
- host and device `.test.ts`: 26 fail, 383 pass, the same 26 on the fork before the port (Windows). `lang.test.ts` 12 pass.
- NOT RUN: the goggles, Linux, the analog `.test.ts` that need Linux (incl. the Live Spectrum layout test).

## Please check
1. The pacer merge in `view/pace.h` and its use in `view/view.c`: with `lock` 0, is the behaviour the fork's 0.3.3 one (both
   changes intact, nothing of upstream's clock path active); with `lock` 1, is it upstream v0.6.0's, with nothing of the fork's
   drift path interfering (`trim_px`, `pace_drift_fit`, `pace_trim_px`, `pace_again`'s `first`). Look at every place `trim`,
   `trim_px`, `clock`, `learnt`, `lock` are read or written, and at `pace_new`, `pace_end`, `pace_set`, `pace_timing`.
2. That no clock write can happen in this build: every path to `/dev/mem` or the PLL (`trim_open`, `trim_set`, `trim_close`,
   `trim_back`, anything else in `view/` or `service.c`).
3. That files taken from upstream are byte for byte upstream's v0.6.0 (line endings aside), and that nothing of the fork's own
   code outside the five resolved files was lost (compare `64282ba5:mods/analog` with `upstream\b2267d5`).
4. `view/view.c` merge: `flight_log` callers, the radio.log line (buffer sizes, the `share` and `lat` strings), the recorder.
5. The Thai entries: format rules at the top of `th.txt` (`%d` count and order, `|`), and any English string that now
   matches an entry meant for another screen.
6. Licence and credit: AGPL-3.0-or-later; upstream authors and source credited; `THIRD-PARTY-NOTICES` (OpenDJI) still covers
   the radio code.
7. Re-run the C tests you can.

For each finding give: severity (BLOCKER / MAJOR / MINOR / NOTE), file:line, what is wrong, and a concrete suggested fix. Say
which findings are in upstream v0.6.0 as well (not caused by this merge). Say plainly what you did not check or could not run.
End with one line: PASS, CONDITIONAL PASS, or HOLD.
