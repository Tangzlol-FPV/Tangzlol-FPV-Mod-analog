# Antigravity Code Review — Tangzlol-FPV Mod analog, Phase 2 (Round 3)

- **Reviewer / Model:** Antigravity (Gemini 4 Neon, High)
- **Repository:** `C:\Users\thani\tzmod-review\p2r3\repo` (read-only; untouched)
- **Commit reviewed:** `622bb82` (`git diff 9d104e4 622bb82`)
- **Review date:** 2026-12-15

---

## Summary

Commit `622bb82` cleanly resolves **all Round 2 findings** (`MAJOR-1`, `MINOR-1`, `NOTE-1`, and `NOTE-2`) with **no new BLOCKER, MAJOR, or MINOR defects**.

Restoring `brand_mark(ui, bx, by + 1, 34)` at upstream's exact position and size satisfies every assertion of upstream's Linux pixel test (`device/core/settings/test/settings.test.ts:936-946`) — verified by rendering the English popup frame and sampling the dumped PPM. Re-laying out `"TinkerGlass"`, `"mod Tangzlol_FPV thai"`, and the divider at `rail.y + 86` above the first tab at `rail.y + 92` produces zero pixel overlaps and zero out-of-bounds pixels in both popup and full-screen layouts, and no other upstream host test inspects the affected region. The `wrap_lines()` `zwsp_at(p, take)` adjustment and the new `TG_UI_LANG` host test are sound. Nothing remains that should block proceeding to a Phase 3 RAM-install trial on the goggles.

---

## 1. Round 2 Findings Status

| Round 2 ID | Status | Evidence (`622bb82`) |
|---|---|---|
| **MAJOR-1** (`settings.test.ts:936-946` broken by moved/shrunk `brand_mark`) | **Resolved** | `device/lib/ui/draw.c:1298` restores `brand_mark(ui, bx, by + 1, 34)`; `settings.test.ts` is untouched. Verified by rendering the English popup frame (`POP_X=340, POP_Y=70, POP_W=1240, POP_H=940`, `g_lang = 0`, 4 tabs, `tab = 0`, `focus = 0`) to a `P6` PPM and sampling with the exact byte-offset logic of `settings.test.ts:154-158`: `at(405, 132) = [95, 212, 196]` (`#5fd4c4`, exact match); `at(394, 122) = [94, 207, 203]` (`topG = 207 >= 200`); `at(416, 143) = [91, 188, 230]` (`lowB = 230 >= 224`); `at(437, 132) = [46, 94, 114]` (`backG = 94`) vs `at(391, 132) = [94, 203, 208]` (`frontG = 203`), satisfying `backG > 64 && backG < frontG - 40` (`94 > 64 && 94 < 163`). All 4 assertions pass. |
| **MINOR-1** (`lang_load()` `TG_UI_LANG` env path untested on host) | **Resolved** | `device/lib/ui/test/lang.test.ts:140-148` adds `"the language is TG_UI_LANG's; without it a host build stays English"`, deleting any inherited `TG_UI_LANG` and verifying `"th"` → `"หน้าหลัก"` and `"en"`, `""`, and unset → `"Home"` through `ui_fonts_load()` without the `lang` override command. Passes (`22 pass, 0 fail`). |
| **NOTE-1** (`wrap_lines()` capped check missed ZWSP starting at `p[take]`) | **Resolved** | `device/lib/ui/draw.c:1417` updates `capped` to `take < total && !break_before(p, take) && !zwsp_at(p, take);`. Verified for ZWSP at bytes `379..383` (keeps full line before/including ZWSP) and `384` (backs up to previous break). |
| **NOTE-2** (`"Not started"` wording and Phase 2 README nits) | **Resolved** | `device/lib/ui/lang/th.txt:178` & `device/lib/ui/lang_th.h:87` update `"Not started"` to `"เริ่มไม่สำเร็จ"` (`gen_lang.py --check` exit 0; all 5 fonts have full glyph coverage; `TG_FONT_STRONG` width `148 px`; 0 Thai shaping hazards). `docs/tangzlol/evidence/phase2/README.md:21` removes the stale `โลโก้ "tinkerglass"` and duplicate `ข้อความ log`. |

---

## 2. New Findings

No **BLOCKER**, **MAJOR**, or **MINOR** findings.

### NOTE

- **[NOTE-1] Tight 3 px clearance between the rail divider and the focused first tab's accent ring (`device/lib/ui/draw.c:1303-1305`):** Moving the divider down to `rail.y + 86` while keeping the first tab at `rail.y + 92` leaves `5 px` to the tab fill (`rel y = 92`) and `3 px` (`rel y = 87..89`) to the first tab's 2 px focus outline (`rel y = 90`, drawn when `focus == 0 && tab == 0`). Pixel-level overlap checking and 2× zoomed visual inspection confirm `0` overlapping pixels and a clean visual separation; noted only for awareness in case the rail header is adjusted again later.

---

## 3. Detailed Checklist Verification

### Rail header layout (`device/lib/ui/draw.c:1296-1308`)
- **Full-screen and popup pixel geometry:** Verified by rendering each element independently onto `C_RAIL` in both popup mode (`card = (340, 70, 1240, 940)`, `rail = (366, 96, 300, 888)`) and full-screen mode (`card = (0, 0, 1920, 1080)`, `rail = (26, 26, 300, 1028)`). Because both layouts share `RAIL_W = 300`, `PAD = 26`, and corner radius `28`, all header coordinates relative to `(rail.x, rail.y)` are identical:
  - `brand_mark(ui, bx, by + 1, 34)`: `rel x = 22..74`, `rel y = 19..52` (`1124 px`).
  - `"TinkerGlass"` (`TG_FONT_STRONG`, `bx + 64, by - 2`, width `192 px`): `rel x = 86..277`, `rel y = 24..48` (`2417 px`) — `11 px` horizontal gap from `brand_mark`, `22 px` minimum horizontal clearance to the right rail border (clear of the `r = 28` top-right corner arc).
  - `"mod Tangzlol_FPV thai"` (`TG_FONT_SMALL`, width `259 px < 280 px`, centered at `rail.x + 20`, `by + 34`): `rel x = 21..277`, `rel y = 59..81` (`1843 px`) — `6 px` below `brand_mark`, `10 px` below `"TinkerGlass"`, `4 px` above the divider (`rel y = 86`), aligned horizontally with the divider (`22..277`) and `"TinkerGlass"` right edge (`277`).
  - Divider (`rail.x + 22, rail.y + 86, rail.w - 44, 1`): `rel x = 22..277`, `rel y = 86..86` (`256 px`).
  - First tab focused (`focus = 0, tab = 0`, 2 px accent ring at `r.y - 2 = rail.y + 90`): `rel x = 10..289`, `rel y = 90..193`.
  - **Overlap & bounds check:** `0` overlapping pixels between every pair (`mark-title = 0`, `mark-fork = 0`, `title-fork = 0`, `fork-div = 0`, `div-tab0 = 0`, `fork-tab0 = 0`), `0` pixels outside the rail interior, `0` pixels touching the 1 px rail border.
  - **Bottom rail clearance:** With 4 tabs (`settings`, including focus ring on tab 4 at `rel y = 524`) and 2 LIVE rows (`LIVE` header at `rel y = 696` popup / `836` full-screen), `172 px` (popup) and `312 px` (full-screen) remain clear.
  - Visually confirmed in 2× zoomed crops of the rendered popup/full-screen rail headers (with focused first tab) and in all 4 updated evidence screenshots (`en_mod_page.png`, `th_mod_page.png`, `th_channels.png`, `th_dialog.png`).

- **Impact on other upstream host tests (`device/core/*/test`, `mods/*/test`):**
  - Audited all 57 test files under `device/core/*/test` and `mods/*/test`. Only 6 test files link `device/lib/ui/draw.c`: `device/core/settings/test/{settings,uistate,uidrive,sound}.test.ts`, `device/core/display/test/uisound.test.ts`, and `mods/analog/test/channels.test.ts`.
  - Among those, only `settings.test.ts` inspects rendered PPM pixels. Aside from `settings.test.ts:936-946` (verified passing above), every other pixel assertion inspects coordinates outside the rail header (`x >= 640` or `y >= 230`: title-line note pills at `x = 1300..1554, y = 136..206`, title truncation at `x >= 900`, reboot icon at `x = 716..744, y = 361..389`, dialog hints at `x = 640..1280, y = 584..614`, pinned/more markers at `x >= 710, y >= 300`, keycaps at `x >= 690, y >= 851`, preview title at `x = 690..1300, y = 130..205`, log badges at `x = 700..1560, y = 300..900`, detail scroll comparison). All upstream tests leave `TG_UI_LANG` unset (`g_lang = 0`). No other upstream host test will notice the rail header changes.

### New diff defect check (`git diff 9d104e4 622bb82`)
- **`wrap_lines()` (`device/lib/ui/draw.c:1417`):** Pass.
  - **Bounds safety of `zwsp_at(p, take)`:** `zwsp_at()` evaluates `(unsigned char)text[at] == 0xe2 && (unsigned char)text[at + 1] == 0x80 && (unsigned char)text[at + 2] == 0x8b`. Because `&&` short-circuits and neither `0xe2` nor `0x80` is `0x00`, calling `zwsp_at(p, take)` with `take < total` on any NUL-terminated string never reads past the NUL terminator — even for truncated trailing `0xe2` (`total == take + 1`) or `0xe2 0x80` (`total == take + 2`).
  - **Boundary semantics:** Adding `!zwsp_at(p, take)` handles not only a ZWSP starting at byte `383` (`383..385`), but also a 3-byte ZWSP straddling the 383-byte limit at `381..383` or `382..384` (where `cluster_start(p, 383)` returns `381` or `382`, clearing `capped` so `skip_breaks()` skips the ZWSP cleanly without dropping back to an earlier word). Verified in harness for `zpos = 379..384`, truncated `0xe2`/`0xe2 0x80` at byte `383`, leading vowel `เ` right before ZWSP at `383`, narrow `max_w = 400`, and 3,000 randomized fuzz inputs.
- **New `TG_UI_LANG` test (`device/lib/ui/test/lang.test.ts:140-148`):** Pass. Properly isolates `env` by deleting any inherited `TG_UI_LANG`, strips CRLF (`/\r?\n/`), and covers `"th"`, `"en"`, `""`, and unset.

### Readiness for Phase 3 (RAM install on goggles)
- **Ready (no blockers).**
  - `device/core/display/mod.json:10` declares `"language"` with `"live": true`, avoiding unnecessary `reload.req` / `dji_glasses` restarts when switching languages.
  - `host/core/src/build.ts:283,297-298` packages all 5 `.tgf` font atlases + `OFL-NotoSansThai.txt` and compiles/links `device/lib/ui/ui.c`, `device/lib/ui/draw.c`, and `device/runtime/common/tgc.c` together.
  - `device/lib/ui/draw.c:12-14,76-78` includes `tgc.h` for non-host builds and calls `tgc_cfg_get("core.display", "language", v, sizeof v)` matching `tgc.h:81,100` (`TGC_CFG_VALUE = 96`).
  - Items to verify on hardware/Linux during Phase 3: Android NDK build (`tg dev build`), Linux `pnpm test` (live run of `settings.test.ts` and `channels.test.ts`), on-goggles `lang_load()` `tgc_cfg_get` path (default Thai and live switch to English on next open), and OLED readability of Thai glyphs and the rail header.

---

## 4. What Was Run and Output

All checks were executed read-only against `C:\Users\thani\tzmod-review\p2r3\repo` (HEAD `622bb828c3ab4c7f1003a2db92a9d5398ac97330`); temporary build and image outputs were written to `%TEMP%\p2r3_review` and deleted afterwards (`git status --short` confirmed empty).

1. **`gen_lang.py --check`:**
   - Command: `C:\Users\thani\.venvs\tzmod\Scripts\python.exe C:\Users\thani\tzmod-review\p2r3\repo\device\lib\ui\lang\gen_lang.py --check`
   - Output: exit code `0` (`lang_th.h` matches `th.txt`).
2. **UI Thai & Language host tests (Node v24.20.0 + gcc w64devkit):**
   - Command: `node --test --test-force-exit --import=./host/leftovers.ts device/lib/ui/test/thai.test.ts device/lib/ui/test/lang.test.ts`
   - Output: `22 pass, 0 fail, 0 skipped` (2311.4 ms), including the new `TG_UI_LANG` test.
3. **Custom C rendering, geometry, pixel, and `wrap_lines` verification harness (`gcc -O1 -g -Wall -Wextra -Werror -std=gnu11 -DTG_HOST` in `%TEMP%\p2r3_review`):**
   - Rendered full-screen and popup English frames with `tg_ui_pane()` (`POP_X=340, POP_Y=70, POP_W=1240, POP_H=940`, 4 tabs, `tab = 0`, `focus = 0`) and wrote `popup_en.ppm` / `full_en.ppm`.
   - Verified all 4 pixel assertions of `settings.test.ts:936-946` both in-memory and from `popup_en.ppm` via Python (`at(405,132) = [95,212,196]`, `at(394,122) = [94,207,203]`, `at(416,143) = [91,188,230]`, `at(437,132) = [46,94,114]`, `at(391,132) = [94,203,208]`: all PASS).
   - Verified exact isolated ink bounding boxes, `0` pixel overlaps across all rail header pairs and focused first tab, `0` pixels outside rail or touching rail border, and bottom clearance to 2 LIVE rows (`172 px` popup / `312 px` full-screen).
   - Verified `wrap_lines()` with ZWSP at bytes `379..384`, truncated `0xe2`/`0xe2 0x80` at byte `383`, leading Thai vowel `เ` before ZWSP at `383`, narrow `max_w = 400`, and 3,000 randomized fuzz inputs.
   - Verified `"Not started"` → `"เริ่มไม่สำเร็จ"` (`TG_FONT_STRONG` width `148 px`, full glyph coverage in all 5 fonts). Exit code `0` (`ALL CHECKS PASSED`).
4. **Python `th.txt` & PPM/image verification (`C:\Users\thani\.venvs\tzmod\Scripts\python.exe`):**
   - Re-verified `settings.test.ts:936-946` directly on `popup_en.ppm`, generated 2× zoomed crops of the rendered popup and full-screen rail headers for visual inspection, and confirmed `199` entries in `th.txt`, `0` Thai shaping hazards, and `0` literal U+200B bytes in `draw.c`, `th.txt`, `lang.test.ts`, and `thai.test.ts`.
5. **Visual inspection:**
   - Inspected 2× zoomed renders of the popup and full-screen rail headers (focused first tab) and all 4 evidence PNGs (`docs/tangzlol/evidence/phase2/en_mod_page.png`, `th_mod_page.png`, `th_channels.png`, `th_dialog.png`).

## 5. What Was Not Checked

- **Linux-only host test execution (`settings.test.ts`, `uistate.test.ts`, `uidrive.test.ts`, `sound.test.ts`, `uisound.test.ts`, `channels.test.ts`, full `pnpm test` / `pnpm typecheck`):** Not executed on this Windows host; verified by source audit and direct C/PPM rendering of `settings.test.ts:936-946`.
- **Android NDK cross-compilation (`tg dev build`) and on-goggles runtime (`lang_load()` `tgc_cfg_get` branch, live switching in `core.display`, OLED rendering):** Not run (no NDK, device, adb, or USB).

---

PASS
