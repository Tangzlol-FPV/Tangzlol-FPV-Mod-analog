# Antigravity review — Tangzlol-FPV Mod analog, Phase 5, round 1 (I/Q recorder)

You are an independent reviewer. Do not modify, create or delete anything inside the repository folder; the only
file you may write is the report named at the end. No network, device, adb or USB.

Repository folder: C:\Users\thani\tzmod-review\p5r1\repo (a disposable clone, HEAD detached at d9e19d8).
The change to review is `git diff 8f8035b d9e19d8 -- mods/analog` (4 files): a recorder of the radio's frames for
replay on a PC. New: mods/analog/view/iqrec.h, mods/analog/test/iqrec_test.c, mods/analog/test/iqrec.test.ts.
Changed: mods/analog/view/view.c (include, replay(), cleaner(), rec_begin/rec_asked/rec_end, option -o, main),
mods/analog/README.md ("Recording the radio's frames").

Context: analog_view runs on DJI Goggles 3 (Android, aarch64, bionic). It shows live analog FPV video; its threads
are real-time (SCHED_FIFO), and a stall of the thread `cleaner` (which takes frames from the radio) or of main's
decode loop is a visible break in a pilot's picture. The device has no recovery partition. The code inside the
radio (mods/analog/hook/, view/load.c) is not touched by this change and must not be.

Check:
1. Correctness of iqrec.h: the single-producer/single-consumer ring (wrap-around, the atomics and their order, the
   `on`-then-`wr` rule the writer relies on), accounting of frames left out into the next frame's `lost`, the limits
   (seconds, bytes), the error path of write(), and the end (writer closes the file; iqrec_report; iqrec_stop).
   Any data race, use-after-free, deadlock, overflow or lost wake-up? Is iqrec_payload() right for every format in
   view/iq_pack.h and as clean() in view.c reads them (prelude sizes, bytes a sample)?
2. Can iqrec_frame() ever block or take long in the cleaner thread? What does it cost per frame while recording and
   while not? Can rec_end(0) in main's loop, or anything else added, stall the picture? Is rec_end(1) at `out:` safe
   in every path that reaches it (including goto out before the cleaner exists)?
3. view.c's replay(): is the new payload length right, and can a crafted or truncated file overflow r->u.bytes?
4. rec_asked()/rec_begin(): parsing of the request file, path building and truncation, statvfs arithmetic, the
   unlink, behaviour when the folder is missing or read-only. Anything that could fill /data and harm the goggles?
   Is keeping 200 MB free on /data enough of a guard, from what the repository says about that partition?
5. The test: does it prove what it claims? What is not covered? Build and run it:
   gcc -O2 -Wall -Wextra -Werror -std=gnu11 -pthread -o <temp>\iqrec_test.exe mods\analog\test\iqrec_test.c
   then run it with a temp folder as its argument (several times: it has threads).
6. Does the change alter the picture path when no recording is asked for? Would any upstream test notice it
   (mods/analog/test), from reading them?
7. Is anything left that should block trying this on the goggles from a RAM install (tg dev push; a reboot undoes it)?

A C compiler is at C:\Users\thani\tools\w64devkit\bin (gcc, cc). Build outputs go to a temp folder, not the
repository. Say what you ran and its output, and what you did not check.

Write your complete report (Markdown) to exactly this file and nowhere else:
C:\Users\thani\tzmod-review\p5r1\antigravity_p5r1_report.md
Start with the model you are and the commit you reviewed. Findings with severity BLOCKER / MAJOR / MINOR / NOTE.
End with the verdict line: PASS / CONDITIONAL PASS / HOLD.
