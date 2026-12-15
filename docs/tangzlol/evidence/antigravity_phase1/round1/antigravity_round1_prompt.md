# Antigravity review — Tangzlol-FPV Mod analog, Phase 1 (Thai text in tg_ui), round 1

You are an independent reviewer. Do not modify, create or delete anything inside the repository folder; the only file you may write is the report named at the end. Do not use the network, any device, adb or USB.

Repository (working directory): a fork of tinkerglass (AGPL-3.0-or-later, a mod platform for DJI Goggles 3).
Review target: commit 079ddcf against its parent ccec424 (upstream). Run `git diff ccec424 079ddcf`.
Changed: device/lib/ui/draw.c, device/lib/ui/font/gen_font.py, the five .tgf atlases, Noto Sans Thai TTFs + OFL,
device/lib/ui/test/thai_driver.c, device/lib/ui/test/thai.test.ts.

Goal of the change: Thai text on the goggles' own UI (tg_ui) without a shaping engine:
- gen_font.py adds Thai glyphs from Noto Sans Thai to the pre-rendered atlases and positional forms at private
  code points (raised/left-moved tone marks, left-moved upper vowels, lowered lower vowels, YO YING/THO THAN
  without tail). Latin entries of the existing atlases must stay byte-identical.
- draw.c picks those forms (thai_next / shaped_glyph), draws zero-width spaces as nothing, breaks Thai text at
  spaces and U+200B, and never cuts inside a cluster (cluster_start / cluster_end / joined_before), in
  tg_ui_text, tg_ui_text_width, text_fit, wrap_lines, fit_bytes and wrap_all. fit_bytes' binary search was
  also changed (the old `hi = mid - 1` lost longer prefixes when mid fell inside a multibyte character).

What to check (draw.c runs on the goggles in the console and in mod apps, on any text, including text from
config files and logs):
1. Memory safety: every read of text past `at`/`len`, peek_cp/utf8_next at string ends and on truncated or
   invalid UTF-8, cp_before at small offsets, buffers buf[256] / buf[160] / out[3][160], the 255-byte cap,
   cluster_end returning > len, infinite loops or non-termination in fit_bytes / wrap_lines / wrap_all /
   cluster_start on any input (empty, all marks, a lone leading vowel, invalid bytes, very long words, max_w
   smaller than one glyph).
2. Behaviour unchanged for ASCII / Latin text (line breaking, ellipsis, widths) compared with ccec424.
3. Correctness of the Thai rules and of gen_font.py (offsets of shared bitmaps, NOTAIL height, idempotence,
   kept_latin parsing of a malformed atlas).
4. Tests: do they test what they claim; is anything important untested.
5. Licence/credit of the added fonts.

Test results from the developer's machine (Windows) are in ../review_inputs/ (thai tests 8/8; full suite equal to
upstream's, 72 Windows-only failures on both). You may build and run the host test yourself if a C compiler is
available (`cc` = gcc from w64devkit is on PATH if present); say what you ran and its output.

Report: findings with severity BLOCKER / MAJOR / MINOR / NOTE, each with file:line and evidence (and, where you
can, a concrete input that triggers it), what you did not check, and a verdict PASS / CONDITIONAL PASS / HOLD.

Repository folder: C:\Users\thani\tzmod-review\round1\repo (a disposable clone, HEAD detached at 079ddcf).
Developer test transcripts: C:\Users\thani\tzmod-review\round1\review_inputs
A C compiler is at C:\Users\thani\tools\w64devkit\bin (gcc, cc). Build outputs must go to a temp folder, not the repository.

Write your complete report (Markdown, English or Thai) to exactly this file and nowhere else:
C:\Users\thani\tzmod-review\round1\antigravity_round1_report.md
Start the report with the model you are and the commit you reviewed, and end it with the verdict line.
