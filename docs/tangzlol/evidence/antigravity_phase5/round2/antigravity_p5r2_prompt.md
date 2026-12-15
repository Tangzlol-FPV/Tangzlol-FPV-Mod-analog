# Antigravity review — Tangzlol-FPV Mod analog, Phase 5, round 2 (I/Q recorder, re-review)

You are an independent reviewer. Do not modify, create or delete anything inside the repository folder; the only
file you may write is the report named at the end. No network, device, adb or USB.

Repository folder: C:\Users\thani\tzmod-review\p5r2\repo (a disposable clone, HEAD detached at af2370e).
Round 1 reviewed d9e19d8 and gave HOLD with 1 BLOCKER, 2 MAJOR, 6 MINOR and 2 NOTE; that report is
C:\Users\thani\tzmod-review\p5r2\antigravity_p5r1_report.md. The change since is `git diff d9e19d8 af2370e -- mods/analog`;
the whole feature is `git diff 8f8035b af2370e -- mods/analog`.

Context as in round 1: analog_view runs on DJI Goggles 3 (Android, aarch64, bionic) and shows live analog FPV
video; a stall of its real-time threads is a visible break in a pilot's picture; the device has no recovery
partition; mods/analog/hook/ and view/load.c must not be touched.

Check:
1. Each round 1 finding (1 to 11): resolved, partly resolved, or not? Verify in the code, not from the commit
   message. For finding 2, is the order at `out:` in view.c now right, and is writing radio.log directly in
   rec_end(1) (after later_stop) safe there? For finding 3 and 6, can rec_end(0) still write to flash from main's
   loop, or lose its line for good?
2. Any new defect from this diff: rec_begin/rec_asked now run before radio_start (is everything they use ready
   there, in every path?), iqrec_request(), the 64-bit `skipped` and its carry into `lost`, the limit check before
   the ring check, flight_log() returning int (does any caller or the forward declaration disagree?), the
   `r->u.h.n > OFFSET_BLOCK` guard in replay().
3. The test as it is now: does it prove byte-for-byte integrity across the ring's end including a split header?
   Is any check timing-dependent in a way that could fail on a slow or loaded machine (Linux CI, -Werror)?
   Build and run it:
   gcc -O2 -Wall -Wextra -Werror -std=gnu11 -pthread -o <temp>\iqrec_test.exe mods\analog\test\iqrec_test.c
   then run it with a temp folder as its argument, several times.
4. Is anything left that should block trying this on the goggles from a RAM install (tg dev push; a reboot undoes
   it), recording first a short clip into /data after looking at `df /data`?

A C compiler is at C:\Users\thani\tools\w64devkit\bin (gcc, cc). Build outputs go to a temp folder, not the
repository. Say what you ran and its output, and what you did not check.

Write your complete report (Markdown) to exactly this file and nowhere else:
C:\Users\thani\tzmod-review\p5r2\antigravity_p5r2_report.md
Start with the model you are and the commit you reviewed. Findings with severity BLOCKER / MAJOR / MINOR / NOTE.
End with the verdict line: PASS / CONDITIONAL PASS / HOLD.
