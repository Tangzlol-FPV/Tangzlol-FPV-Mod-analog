# Antigravity Code Review — Tangzlol-FPV Mod analog, Phase 2 (Round 2)

- **Reviewer / Model:** Antigravity (Gemini 4 Neon, High)
- **Repository:** `C:\Users\thani\tzmod-review\p2r2\repo` (read-only; untouched)
- **Commit reviewed:** `9d104e4` (`git diff e40b530 9d104e4`: commits `b243d96` and `9d104e4`)
- **Review date:** 2026-12-15

---

## Summary

Commit `9d104e4` cleanly resolves **both Round 1 MAJOR findings**, **6 of 7 MINOR findings** (with MINOR-7 partly resolved), and **NOTE-1**, without introducing any memory-safety, termination, `g_tr_depth`, or `g_lang == 0` translation regressions. All 199 Thai entries pass `gen_lang.py --check`, have zero Phase 1 shaping defects, and pass all 21 UI host tests (`thai.test.ts` + `lang.test.ts`).

The new two-line rail brand name in commit `b243d96` (`"TinkerGlass"` / `"mod Tangzlol_FPV thai"`) fits comfortably inside the 300 px rail and draws safely in both full-screen and popup layouts, with clean divider and tab spacing below it. However, moving and shrinking `brand_mark` from `(bx, by + 1, 34)` to `(bx, by - 9, 30)` introduces **1 new MAJOR finding**: it breaks the upstream Linux host pixel test `device/core/settings/test/settings.test.ts:936-946`, which asserts hardcoded pixel coordinates for the old 34 px mark in English popup mode.

---

## 1. Round 1 Findings Status

| Round 1 ID | Status | Evidence (`9d104e4`) |
|---|---|---|
| **MAJOR-1** (`core.display` `"language"` missing `"live": true`) | **Resolved** | `device/core/display/mod.json:10` adds `"live": true`. Language changes now save without setting `reload.req` or restarting `dji_glasses`. |
| **MAJOR-2** (unconditional translation of logs, alerts, detail body, user strings, control values; overloaded entries) | **Resolved** | `device/lib/ui/draw.c:1231-1239` skips `TG_ITEM_LOG` and `TG_ITEM_ALERT`, guards `TG_ITEM_ROW.value` via `tr_reading()` (`draw.c:220-224`, allowlisting only `"not set"`, `"set"`, `"the default"`, `"a PC or phone"`, `"a device"`), and skips `.value` on `TG_ITEM_TOGGLE` and `TG_ITEM_BAR`. `device/lib/ui/draw.c:1556` translates only `title` in `tg_ui_detail()`, leaving raw `text` verbatim. `device/lib/ui/lang/th.txt:8-11` explicitly documents the global semantics of `"Range"` and `"Video"` and the untranslated exclusions. |
| **MINOR-1** (`tg_ui_pane()` skipped `s->live` when `s->nlive > 2`) | **Resolved** | `device/lib/ui/draw.c:1252-1260` clamps `t.nlive = s->nlive > 2 ? 2 : s->nlive;` and translates the 2 drawn live lines (leaving `t.nlive == s->nlive` untouched when `g_lang == 0`). |
| **MINOR-2** (`ui_state` mismatch on `s->hint` and `tg_ui_dialog` `alt == NULL`) | **Resolved** | `device/lib/ui/draw.c:1251` sets `t.hint = tr_keep(s->hint);` before `pane_draw()`/`ui_state_pane()`. `device/lib/ui/draw.c:1444,1473,1484` translates `alt ? alt : "Cancel"` in `tg_ui_dialog()` when `tr_enter()` is true, so both the drawn button and `ui_state_dialog()` receive `"ยกเลิก"` in Thai while preserving `alt == NULL` in English. |
| **MINOR-3** (trailing spaces dropped in `tr()`; unchanged `tr_holes` match) | **Resolved** | `device/lib/ui/draw.c:195` uses `end + strlen(end)` when `dot == NULL`, preserving trailing spaces. `device/lib/ui/draw.c:164` checks `if (strcmp(buf, s)) return 1;`, preventing arena waste and `" · "` shadowing on unchanged hole matches. |
| **MINOR-4** (`wrap_lines()` backed up when buffer-capped at a break) | **Resolved** | `device/lib/ui/draw.c:1417` implements `int capped = take < total && !break_before(p, take);` as recommended, verified for spaces and preceding ZWSP. (See **NOTE-1** below for a synthetic ZWSP-at-boundary nuance.) |
| **MINOR-5** (Thai FPV terminology and 8 untranslated strings) | **Resolved** | `device/lib/ui/lang/th.txt:532-533,550-551` updates `"on air"` → `"กำลังรับภาพ"` and `"On air: OK again"` → `"กำลังรับภาพ: กด OK อีกครั้ง"`. `th.txt:183-190,210-223` updates failure messages to `...ไม่สำเร็จ` and clarifies `"Off at power-on, not stopped"`. `th.txt:246-260,581-588` adds all 8 missing entries (`"set"`, `"the default"`, `"live"`, `"edited"`, `"watching"`, `"Starting"`, `"Stopping"`, `"Pick"`). |
| **MINOR-6** (redundant copy from `thai[64]` back into `m[32]`) | **Resolved** | `device/lib/ui/draw.c:1361-1364` passes `shown` directly to `tg_ui_text_width()` and `tg_ui_text()`. |
| **MINOR-7** (test coverage gaps and CRLF fragility in `lang.test.ts`) | **Partly resolved** | `device/lib/ui/test/lang.test.ts:37` strips `\r`. `lang.test.ts:100-135` and `thai_driver.c:56-96,149-171,233-251` add screen-level `state` tests covering all 5 screen entry points, `nlive > 2`, `hint`, `tr_reading`, skipped kinds, default `Cancel`, `g_tr_depth`, trailing spaces, and unchanged hole matches. `thai.test.ts:143-150` tests the capped-line rule. Still open: `lang_load()` (`TG_UI_LANG` env handling) and arena-exhaustion tests (see **MINOR-1** below). |
| **NOTE-1** (literal invisible U+200B in source files) | **Resolved** | `device/lib/ui/lang/gen_lang.py:33`, `device/lib/ui/test/lang.test.ts:25,97`, and `device/lib/ui/test/thai.test.ts:35` now use `\u200b` escapes (`0` literal U+200B characters remain). |

---

## 2. New Findings

### MAJOR

#### [MAJOR-1] Commit `b243d96` breaks upstream Linux host test `device/core/settings/test/settings.test.ts:936-946`
- **Evidence:** `device/lib/ui/draw.c:1296-1303`, `device/core/settings/test/settings.test.ts:936-946`, `device/lib/ui/ui_internal.h:23-26`.
- **Detail:** `settings.test.ts:936-946` (*"the rail's mark is the SVG's: two lenses, the front one with a dot, a teal to blue gradient, the back one faded"*) renders `settings` in English popup mode (`POP_X=340, POP_Y=70, POP_W=1240, POP_H=940` → `rail=(366, 96, 300, 888)`, `bx=388, by=114`) and checks exact pixel coordinates for the upstream `brand_mark(ui, bx, by + 1, 34)` (front lens center `(405, 132)`).
  - Commit `b243d96` moved and resized the mark to `brand_mark(ui, bx, by - 9, 30)` (`draw.c:1298`), moving the front lens center to `(403, 120)` and shrinking the diameter from `34` to `30` px.
  - Empirically verified against `draw.c` in popup mode (`g_lang = 0`):
    - `at(405, 132)`: expected `[95, 212, 196]` (center dot), actual `[91, 186, 231]` (`#5bbae7`, bottom edge of front ring). **Fails.**
    - `at(394, 122)`: expected `topG >= 200`, actual `[9, 17, 19]` (`C_RAIL` background). **Fails.**
    - `at(416, 143)`: expected `lowB >= 224`, actual `[9, 17, 19]` (`C_RAIL`, below the mark). **Fails.**
    - `at(437, 132)` and `at(391, 132)`: expected `backG > 64 && backG < frontG - 40`, actual both `[9, 17, 19]` (`C_RAIL`). **Fails.**
  - Because `settings.test.ts` is gated by `linuxC` and skipped on Windows, this failure did not appear in `full_suite_windows.txt`, but `pnpm test` on Linux will fail immediately.
- **Recommendation:** Update the sample coordinates in `device/core/settings/test/settings.test.ts:940-945` to match `brand_mark(ui, bx, by - 9, 30)` (front lens center `(403, 120)` and corresponding ring/back-lens points for `size = 30`).

---

### MINOR

#### [MINOR-1] `lang_load()` `TG_UI_LANG` environment path is still untested on the host
- **Evidence:** `device/lib/ui/draw.c:70-79`, `device/lib/ui/test/lang.test.ts:27-30`, `device/lib/ui/test/thai_driver.c:252-254`.
- **Detail:** `docs/tangzlol/evidence/antigravity_phase2/README.md:22` leaves `lang_load()` untested because the `#else` branch (`tgc_cfg_get`) runs on the goggles. However, `ui_fonts_load()` already calls `lang_load()` on the host (`draw.c:234`), so the `TG_UI_LANG=th`, `TG_UI_LANG=en`, and unset (`g_lang == 0`) branches are testable directly in `lang.test.ts` by spawning `thai_driver` with `env: { TG_UI_LANG: ... }` without sending a `lang` override command.
- **Recommendation:** Add a short test in `lang.test.ts` exercising `TG_UI_LANG=th`, `TG_UI_LANG=en`, and unset `TG_UI_LANG` via `ui_fonts_load()`. (Testing the `#else` `tgc_cfg_get` branch during Phase 3 on goggles/Linux remains reasonable.)

---

### NOTE

- **[NOTE-1] `wrap_lines()` capped-boundary check with a ZWSP starting at `p[take]` (`device/lib/ui/draw.c:401-403, 1417`):** `break_before(p, take)` returns true for `p[take] == ' '` or `zwsp_at(p, take - 3)`, but not `zwsp_at(p, take)`. If a 383-byte line ends immediately *before* a ZWSP (`p[383..385] == "\u200b"`), `capped` remains `1` and `wrap_lines()` backs up to an earlier break (verified in harness: `zwsp_at_383` broke at byte 10, while `zwsp_at_380` stayed at 383), even though `skip_breaks()` skips a ZWSP at `take`. Harmless in practice because 383 bytes of normal Thai text exceeds 1,200 px and never fits a 640 px dialog box; if ever revisited, `!break_before(p, take) && !zwsp_at(p, take)` handles both symmetrically.
- **[NOTE-2] Minor wording and documentation nits:**
  - `device/lib/ui/lang/th.txt:177-178`: `"Not started"` remains `"ไม่ได้เริ่ม"` whereas all other `"Not ..."` failure notes were updated to `...ไม่สำเร็จ` (`"เริ่มไม่สำเร็จ"` would match).
  - `docs/tangzlol/evidence/phase2/README.md:21`: still mentions `โลโก้ "tinkerglass"` (the rail now renders `"TinkerGlass"` / `"mod Tangzlol_FPV thai"` per `b243d96`) and repeats `ข้อความ log` from line 20.

---

## 3. Detailed Checklist Verification

### Regression check on `9d104e4` changes
- **Memory safety & termination:** Pass.
  - `tr_holes()` (`draw.c:134-167`): when `n == 0` and a pattern starts with `%s`, `o + vn >= n` (`0 + vn >= 0`) still returns `0` before writing `buf[0]`. When `strcmp(buf, s) == 0`, the loop continues cleanly and returns `0` if no subsequent hole changes the string (so `tr_part()` returns `s` and `tr_keep()` consumes `0` bytes of `g_tr_arena`).
  - `tr()` (`draw.c:195`): `next = end + strlen(end)` stays within `s`, and `o + tn + sn >= n` guards the buffer before both `memcpy` calls.
  - `wrap_lines()` (`draw.c:1408-1439`): strict forward progress holds under the new `capped` condition; verified with narrow `max_w` (still wraps when `capped == 0` and `fits == 0`) and across 2,000 randomized fuzz inputs including Thai marks, ZWSPs, spaces, dots, invalid UTF-8, and `max_w = 0`.
- **`g_tr_depth` balance:** Pass. Balanced across all 5 screen entry points (`tg_ui_pane`, `tg_ui_message`, `tg_ui_dialog`, `tg_ui_detail`, `tg_ui_dropdown`), including `malloc` failures and `n <= 0` (verified in harness).
- **Behavior when Thai is not chosen (`g_lang == 0`):** Pass. `tr_enter()` returns `0`, `tg_ui_pane()` performs `0` allocations and keeps `s->nlive` and `s->hint` verbatim, `tg_ui_dialog()` passes raw `alt` (`NULL` stays `NULL`), `tg_ui_detail()` passes raw `title`/`text`, and `hint_line()`/`more` bypass translation. Output matches upstream apart from `wrap_lines()` and the rail brand header (`b243d96`).
- **Pane copy (`t.nlive`, `t.hint`, skipped kinds, `tr_reading`):** Pass.
  - `t.nlive` clamps to 2 when `g_lang == 1`, preventing OOB reads in `pane_text()` and `ui_state_pane()` while translating both rendered LIVE rows.
  - `t.hint = tr_keep(s->hint)` works cleanly for both single hints (`"BACK  categories"`) and multi-part hints (`"OK  open   ·   BACK  close"` → `"OK  เปิด   ·   BACK  ปิด"` with `"   ·   "` preserved so `hint_line()` still parses every keycap).
  - Skipped kinds (`TG_ITEM_LOG`, `TG_ITEM_ALERT`, `TG_ITEM_TOGGLE.value`, `TG_ITEM_BAR.value`) and `tr_reading()` on `TG_ITEM_ROW.value` match all callers in `settings.c` and `channels.c` (`TG_ITEM_LIVE` holds only mod status strings and channel search status, so translating its `.value` is appropriate).
- **New `th.txt` entries:** All 199 entries pass `gen_lang.py --check`, have 0 shaping hazards, have full glyph coverage in all 5 fonts, and fit their UI slots (`"มีผลทันที"` 84 px, `"แก้แล้ว"` 64 px, `"กำลังดู"` 62 px, `"กำลังรับภาพ"` 112 px, `"กำลังเริ่ม"` 80 px, `"กำลังหยุด"` 90 px, `"เลือก"` 47 px inside 150 px LIVE half-rail; `"กำลังรับภาพ: กด OK อีกครั้ง"` 372 px and `"ปิดเมื่อเปิดเครื่องครั้งหน้า แต่ยังไม่หยุด"` 488 px in header note pills).

### Rail brand name (`b243d96`, `draw.c:1296-1307`)
- **Geometry & safety in every rail:** Pass.
  - Both full-screen (`c = (0, 0, 1920, 1080)`, `rail = (26, 26, 300, 1028)`) and popup (`c = (340, 70, 1240, 940)`, `rail = (366, 96, 300, 888)`) share the same `RAIL_W = 300`, `PAD = 26`, and corner radius `28` (`quickbar.c` uses `tg_ui_open_popup_at`, not `tg_ui_pane`). All drawing primitives clip against `[0, TG_UI_W) x [0, TG_UI_H)`.
  - Measured ink bounding boxes relative to `(rail.x, rail.y)` (identical in full-screen and popup):
    - `brand_mark(ui, bx, by - 9, 30)`: `rel x = 22..67`, `rel y = 9..38` (well clear of the 28 px top-left corner curve, which is at `rel x ≈ 7.4` at `rel y = 9`).
    - `"TinkerGlass"` (`TG_FONT_STRONG`, width `192 px`): `rel x = 78..269`, `rel y = 12..36` (31 px right margin inside the 300 px rail, clear of the top-right 28 px corner curve starting at `rel x = 272`, and 12 px below the top rail edge).
    - `"mod Tangzlol_FPV thai"` (`TG_FONT_SMALL`, `fw = 259 px < rail.w - 20 = 280 px`, centered via `text_fit`): `rel x = 21..277`, `rel y = 50..72` (20/21 px advance margins, 12–14 px vertical clearance below line 1, 8 px clearance above the divider).
- **Divider and tab layout below:** Pass.
  - Divider sits at `rel y = 80` (moved down 6 px from `74`), leaving 12 px above the first tab at `rel y = 92`. All tabs (`TAB_H = 100, TAB_GAP = 10`) and bottom-anchored `draw_live()` remain untouched (174 px clear between 4 tabs and 2 LIVE rows in popup mode). Confirmed visually in `en_mod_page.png`, `th_mod_page.png`, `th_channels.png`, and `th_dialog.png`.
- **Impact on upstream host tests (from reading `device/core/settings/test/*`, `device/core/display/test/*`, and `mods/*/test/*`):**
  - **Broken:** `device/core/settings/test/settings.test.ts:936-946` (**MAJOR-1** above).
  - **Unaffected:** All other pixel tests in `settings.test.ts` inspect coordinates outside the rail brand header (`x >= 690` or `y >= 230`, or compare two detail-view frames). `uistate.test.ts`, `uidrive.test.ts`, `sound.test.ts`, `device/core/display/test/uisound.test.ts`, and `mods/analog/test/channels.test.ts` do not inspect rail pixels and run with `g_lang = 0`. No other test under `mods/*/test` links `device/lib/ui/draw.c`.

### Round 1 "left open" items
- **`mod_preview()` (`settings.c:541-542`, `"Bandwidth 20 MHz  ·  Antennas All four"` staying English):** Acceptable to leave open for Phase 2 (purely cosmetic; avoiding a broad `"%s %s"` rule in `draw.c` while keeping `settings.c` untouched is the right trade-off).
- **`lang_load()` not driven by a test:** Leaving the `#else` goggles-config (`tgc_cfg_get`) path for Phase 3 hardware/Linux verification is acceptable given our static verification in Round 1, while the host-side `TG_UI_LANG` env-var path can easily be tested now (**MINOR-1**).

---

## 4. What Was Run and Output

All commands were executed read-only against `C:\Users\thani\tzmod-review\p2r2\repo`, with temporary test binaries built in `%TEMP%\p2r2_review` and deleted afterwards (`git status --short` confirmed empty).

1. **`gen_lang.py --check`:**
   - Command: `C:\Users\thani\.venvs\tzmod\Scripts\python.exe device\lib\ui\lang\gen_lang.py --check`
   - Output: exit code `0` (`lang_th.h` matches `th.txt`).
2. **UI Thai & Language host tests (Node v24.20.0 + gcc w64devkit):**
   - Command: `node --test --test-force-exit --import=./host/leftovers.ts device/lib/ui/test/thai.test.ts device/lib/ui/test/lang.test.ts`
   - Output: `21 pass, 0 fail, 0 skipped` (2108.7 ms).
3. **Custom C geometry, pixel, regression, and fuzz harness against `draw.c` (`-DTG_HOST -O1 -g -Wall -Wextra` in `%TEMP%\p2r2_review`):**
   - Verified rail ink bounding boxes in both full-screen and popup modes (`brand_mark` `rel x=22..67, y=9..38`; `TinkerGlass` `rel x=78..269, y=12..36`; `FORK` `rel x=21..277, y=50..72`; divider `rel y=80`, first tab `rel y=92`).
   - Empirically reproduced the `settings.test.ts:936-946` pixel regression in popup mode (`(405,132) = #5bbae7`, `(394,122)/(416,143)/(437,132)/(391,132) = #091113`; new dot center at `(403,120) = #5fd4c4`).
   - Verified `tr_holes` unchanged-string handling and zero arena usage, `tr()` trailing spaces and multi-part hints, `n = 0, 1` small-buffer safety on `%s` patterns, `tr_reading()` allowlist, `tg_ui_pane()` `nlive` clamping and `g_lang == 0` zero allocations, `tg_ui_dialog()` `alt == NULL` in `en`/`th`, `tg_ui_detail()` title-only translation, `g_tr_depth == 0` across all 5 screens and `malloc` failures, `wrap_lines()` capped-boundary cases (including discovering the `zwsp_at_383` vs `zwsp_at_380` nuance), 2,000 randomized fuzz inputs, and pixel widths of all new Thai entries. Exit code `0`.
4. **Python `th.txt` & source escape audit (`C:\Users\thani\.venvs\tzmod\Scripts\python.exe`):**
   - Confirmed `0` literal U+200B characters in `gen_lang.py`, `lang.test.ts`, `thai.test.ts`, and `th.txt`; `199` entries total; `0` Thai shaping hazards (`TALL+AM`, `TALL+TONE+AM`, `TONE+UPPER`, `DOUBLE_UPPER`).
5. **Visual inspection of updated evidence screenshots:**
   - Inspected `docs/tangzlol/evidence/phase2/en_mod_page.png`, `th_mod_page.png`, `th_channels.png`, and `th_dialog.png`: verified the two-line rail brand name, divider/tab alignment, updated `"กำลังรับภาพ"` / `"กำลังรับภาพ: กด OK อีกครั้ง"` wording, and dialog rendering.

## 5. What Was Not Checked

- **Linux-only host tests (`settings.test.ts`, `uistate.test.ts`, `uidrive.test.ts`, `sound.test.ts`, `channels.test.ts`, `uisound.test.ts`, full `pnpm test` / `pnpm typecheck`):** Not executed (Windows host, no `node_modules`); inspected by source reading and verified the `settings.test.ts:936-946` pixel failure via our C harness.
- **Android NDK cross-compilation (`tg dev build`) and on-goggles runtime (`core.display`, `core.settings`, `channels`, `quickbar`, `lang_load()` `tgc_cfg_get` path):** Not run (no NDK, device, adb, or USB).

---

CONDITIONAL PASS
