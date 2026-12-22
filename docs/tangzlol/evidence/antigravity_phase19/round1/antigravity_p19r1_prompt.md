# Antigravity review, phase 19 round 1 — Tangzlol-FPV Mod 0.3.9-b3: a faster quick bar

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices, push or deploy. You may build and run tests in a scratch folder outside the repo. A C compiler for this PC is
at `C:\Users\thani\tools\w64devkit\bin` (add it to PATH for your own commands only; it has no Linux headers).

The base `d1d722e6` is 0.3.9-b2 (you reviewed it in phase 18; Linux CI passed). The Owner tried it on the bench: it works, but "the menu feels
slow". `74580ae8` answers that. It is meant for a TEST page only.

## Files (this folder)
- `repo/` at `74580ae8`; `changes_d1d722e6_to_74580ae8.diff`; `quickbar_pages_host_render.png` (drawn on the PC); `goggles_log_2026-12-22_excerpt.txt`
  (unedited lines from the goggles with 0.3.9-b2: "quickbar: analog.3" / "adjust: camera" is a card's last key handled, "closed" its end).

## What the developer says (verify, don't trust)
1. The finder and the adjuster are functions in the quick bar's program (`mods/analog/pages.h`), drawn in one popup that has room for all three; what is not
   drawn on is transparent. Their hidden menu entries and programs are gone.
2. `device/lib/ui/ui.c` (shared by every popup of the toolkit, the settings console too): `popup_close` now unlinks the frame file, closes the lock, then
   unmaps and closes the rest, and runs before the sound socket and the grabbed keys are closed. `popup_present` finds the first and last changed row by
   comparing with a copy of the canvas and hands only those to the new `tg_popup_write_rows` (`device/sdk/tg_popup.h`).
3. `quickbar.c` and `adjust_draw.h` draw a tile again only when what it shows changed. `test/pages_test.c` compares that with drawing all, pixel for pixel, in both
   languages; run by hand on Windows with stub headers: ok. In the suite it is a Linux test: NOT RUN there yet.
4. `adjust.c`: a thread writes `picture.conf`; `adjust_finish` joins it or saves after the card is closed.
5. The quick bar runs at nice -10.
6. Windows: tsc exit 0; mods/ui/web tests 438: 195 pass, 197 skipped, the same 46 fail as on the live base; device tests: the same 19 fail as on `d1d722e6`. NDK
   build ok. Nothing timed on the goggles since the change.

## Check
1. `ui.c`: is the new closing order safe for every user of the toolkit: the race with the next popup (`popup_open` unlinks and creates the same name),
   core.display's `popup_poll`/`popup_remove`, keys that arrive between the lock's release and the grab's end (with the grab, and where it was refused), a
   crash in between, the full-screen path, `popup_open`'s failure paths? `popup_present`: the first frame, a failed malloc, fallback to full screen after a popup.
2. `tg_popup_write_rows`: seqlock and dirty rectangle still right; the other callers unchanged?
3. `adjust.c`: every path of save_begin/save_end/adjust_finish: changes while it writes, a failed save, closing during a save, no thread, idle; is W read or written
   from both threads at once anywhere? `errno` in the log line.
4. The quick bar after a page returns: it closes; is anything of the bar's state used after? `wipe`, transparent areas, core.display's slide, the HUD and "No video
   signal" under a popup that is larger than what is seen. Idle times.
5. The drawing signatures (`fresh`, `drawn`): is everything that changes the picture in them?
6. nice -10: any harm to the picture's threads (SCHED_FIFO) or DJI's?
7. Texts: README (is the timing told as measured and the cause as inferred?), site Thai/English, versions, licenses. `docs/` mentions of the removed entries?
8. Anything that would break a test page built from this commit.

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line and a fix. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p19r1-ag\antigravity_p19r1_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
