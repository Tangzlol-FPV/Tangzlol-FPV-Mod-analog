# Antigravity review — Tangzlol-FPV Mod analog, Phase 2 (Thai translation layer in tg_ui), round 1

You are an independent reviewer. Do not modify, create or delete anything inside the repository folder; the only
file you may write is the report named at the end. No network, device, adb or USB.

Repository folder: C:\Users\thani\tzmod-review\p2r1\repo (a disposable clone, HEAD detached at e40b530).
A fork of tinkerglass (AGPL-3.0-or-later, mod platform for DJI Goggles 3). Phase 1 (Thai glyphs, shaping, line
breaks) was reviewed and passed at d4b3048. Review target now: `git diff 4152e14 e40b530` (Phase 2).

What Phase 2 does: the programs (device/core/settings/settings.c, mods/analog/channels.c, mods/analog/quickbar.c)
keep writing English and are NOT changed. device/lib/ui/draw.c translates at drawing time from
device/lib/ui/lang/th.txt (generated into device/lib/ui/lang_th.h by lang/gen_lang.py): a text is looked up whole
(tr_whole_entry), then against entries with %d / %s (tr_match, tr_holes), then part by part between " · " (tr).
tg_ui_pane, tg_ui_message, tg_ui_dropdown, tg_ui_detail and tg_ui_dialog translate their arguments into an arena
(tr_keep, tr_enter, g_tr_depth); tg_ui_text / tg_ui_text_width translate when an app calls them directly; hint_line
translates each part. Language: core.display config "language" (Thai default on the goggles), TG_UI_LANG env, host
builds English. wrap_lines got a 384-byte line (WRAP_LINE) and breaks a buffer-capped line at a word break.

Check, with file:line evidence and a concrete input where you can:
1. Memory safety and termination of tr, tr_part, tr_holes, tr_match, tr_keep on ANY input text (texts come from mod
   manifests, status files, logs, config values: very long, empty, invalid UTF-8, many dots, "%" characters, text
   that looks like an entry with holes): buffer sizes (in[256], out[512], thai[512], the 32768-byte arena, part[256]
   in hint_line, m[32]), recursion depth, the arena when a pane has hundreds of rows, pointers into the arena that
   outlive it (anything kept after the next screen call starts?), g_tr_depth left wrong on any return path.
2. tg_ui_pane's translated copy: every field the drawing code reads is still right (items, tabs, live, head, hint,
   pinned, sel); ui->row_box and ui_state_* still behave; malloc failure paths.
3. Behaviour with Thai NOT chosen (g_lang == 0, i.e. every upstream host test): must be identical to before Phase 2,
   apart from the wrap_lines change. Is the wrap_lines change correct and does it always advance?
4. Wrong translations by accident: can a text a user or a mod supplies (an SSID, a file name, a log line) be turned
   into something misleading by the whole-text, hole or part lookup? How bad, and is any guard needed?
5. On the goggles (not TG_HOST) lang_load calls tgc_cfg_get("core.display", "language", ...): read
   device/runtime/common/tgc.c and say whether that call is right (return value, when the key is missing, cost, any
   process that uses tg_ui but must not read config), and whether draw.c is always built with tgc.h reachable
   (host/cli/src/build.ts).
6. device/core/display/mod.json: is the new "language" field valid for the manifest schema and the host code
   (host/core/src/mod/manifest.ts, contract/*.json)? Does core.display itself need to react to it?
7. lang/th.txt and gen_lang.py: format errors, entries whose %d/%s order would mis-translate, hints whose key names
   would no longer be parsed by hint_line, Thai that draws wrong with the Phase 1 shaping. If you read Thai, flag
   translations that are wrong or misleading for an FPV goggles UI.
8. Tests (device/lib/ui/test/lang.test.ts, thai.test.ts, thai_driver.c): do they test what they claim; what
   important thing is untested.

A C compiler is at C:\Users\thani\tools\w64devkit\bin (gcc, cc); Python with Pillow at
C:\Users\thani\.venvs\tzmod\Scripts\python.exe. Build outputs go to a temp folder, not the repository.
Developer evidence is in docs/tangzlol/evidence/phase2/. Say what you ran and its output, and what you did not check
(Linux-only tests and the goggles are NOT RUN by the developer too).

Write your complete report (Markdown) to exactly this file and nowhere else:
C:\Users\thani\tzmod-review\p2r1\antigravity_p2r1_report.md
Start with the model you are and the commit you reviewed. Findings with severity BLOCKER / MAJOR / MINOR / NOTE.
End with the verdict line: PASS / CONDITIONAL PASS / HOLD.
