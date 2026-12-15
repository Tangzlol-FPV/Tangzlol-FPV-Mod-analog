# Review request — Phase 5 round 4 (I/Q recorder: destination rule)

You are the independent reviewer. Read-only: do not modify, commit or push anything in `C:\Users\thani\tzmod-review\p5r4\repo`
(detached at `260f464`). Write your report to `C:\Users\thani\tzmod-review\p5r4\antigravity_p5r4_report.md` and nothing else.

## What changed since round 3 (PASS on `582c61f`)
Only `git diff 582c61f..260f464 -- mods/analog/view/view.c mods/analog/README.md` is code/user documentation; the rest is evidence under `docs/tangzlol/`.

Reason (developer's observation on real DJI Goggles 3, firmware 01.00.1600, RAM install, see `docs/tangzlol/evidence/phase5/README.md`):
a 5 s recording (146 MB) into `/data` was complete, but immediately afterwards `view/service.c` logged "the picture hangs" and killed
the viewer with signal 9 (status file older than `STALE_MS` = 6 s). The same recording onto the SD card (`/mnt/media_rw/sdcard0`) left the viewer running.
The developer's explanation (status writes stalled behind the flash writeback) is INFERRED, not proven.

The change: the default folder is the SD card, and `rec_begin()` refuses a folder whose `st_dev` equals that of the status file's folder.
Developer's check on the goggles after the change (RAM install of `260f464`): a request naming `/data/tinkerglass/data/analog` was refused with
the radio.log line and the viewer kept running; a request without a folder recorded 3.0 s, 5637 frames, 88 MB, 0 left out onto the SD card.

## Please check
1. Correctness of the new code in `rec_begin()` / `rec_asked()` (stat/st_dev comparison, `beside_status`, buffers, errno used in the message, the `-o` path where `g_status` may be unset).
2. Cases the rule gets wrong: SD card absent (what does `/mnt/media_rw/sdcard0` resolve to then, and what happens?), a folder on another filesystem that shares the same physical flash, symlinks.
3. Whether refusing is the right behaviour versus the inferred cause; is there a more likely cause in `view.c` / `later.h` / `service.c` for the stale status after a `/data` recording (for example the writer thread, `later` slots, fsync, or the recorder's 32 MB ring) that this rule merely hides?
4. Anything in the diff that could affect the live picture or latency when no recording is asked for.
5. README accuracy against the code.

Classify findings BLOCKER / MAJOR / MINOR / NOTE with file:line. State what you did not check or run. End with one verdict line: PASS, CONDITIONAL PASS or HOLD.
