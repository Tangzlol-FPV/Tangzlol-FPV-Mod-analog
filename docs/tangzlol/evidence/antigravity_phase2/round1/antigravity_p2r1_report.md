# Antigravity Code Review — Tangzlol-FPV Mod analog, Phase 2 (Round 1)

- **Reviewer / Model:** Antigravity (Gemini 4 Neon, High)
- **Repository:** `C:\Users\thani\tzmod-review\p2r1\repo` (read-only; untouched)
- **Commit reviewed:** `e40b530` (`git diff 4152e14 e40b530`, 18 files changed)
- **Review date:** 2026-12-15

---

## Summary

Phase 2 implements drawing-time Thai translation in `device/lib/ui/draw.c` backed by `device/lib/ui/lang/th.txt` → `device/lib/ui/lang_th.h` (`lang/gen_lang.py`), adds a `language` setting to `device/core/display/mod.json`, and updates `wrap_lines()` for 384-byte Thai dialog lines. The core translation engine (`tr`, `tr_part`, `tr_holes`, `tr_match`, `tr_keep`) is memory-safe and always terminates on arbitrary input, `g_lang == 0` preserves upstream host behavior cleanly (aside from the `wrap_lines` change), all 191 Thai entries render without Phase 1 shaping defects and fit quickbar/dialog widths, and the device build wires `tgc.h`/`tgc.c` properly.

Two **MAJOR** issues and several **MINOR** issues should be addressed before hardware testing (Phase 3):
1. `core.display/mod.json` omits `"live": true` on `"language"`, causing every language switch to trigger an unnecessary full `dji_glasses` restart / mod reload.
2. `tg_ui_pane()` and `tg_ui_detail()` translate raw log lines, alert lines, user-supplied string config values (e.g. SSIDs), and control-logic `value` fields unconditionally, and a few global entries (notably `"Range"` → `"นอกช่วง"`) carry narrow context semantics that can mistranslate other screens.

---

## Findings

### MAJOR

#### [MAJOR-1] `core.display` `"language"` omits `"live": true`, triggering an unnecessary full UI restart / mod reload
- **Evidence:** `device/core/display/mod.json:10`, `device/core/display/display.c:796-809`, `device/runtime/common/tgc.c:646-650`, `device/core/settings/settings.c:677,695-699,1059-1066,1250`, `device/runtime/tgd/session.c:809-823`, `host/core/src/mod/manifest.ts:301-303`.
- **Detail:** Every other config field in `device/core/display/mod.json` (`status_icons`, `double_tap`, `console_key`) sets `"live": true`, but `"language"` does not.
  - Because `"live"` is omitted, `tgc_cfg_set()` sets `*reload = 1` (`tgc.c:649`) and `needsReload()` returns `true` (`manifest.ts:302`).
  - On the goggles, Display's page gains an `"Apply changes"` bar (`settings.c:677,695-699`), and saving writes `reload.req` (`settings.c:1250`), causing `tgd` (`session.c:809-823`) to stop apps, kill `dji_glasses`, clear run files, and respawn the entire modded stock UI.
  - Yet `core.display` (`display.c`) renders no text and never reads `"language"` in `tg_mod_changed()`, and the setting's own `help` text explicitly states: *"A screen takes it when it opens next."* Only standalone `tg_ui` apps (`settings`, `channels`, `quickbar`) read `"language"` once at `tg_ui_open*()`.
- **Recommendation:** Add `"live": true` to `"language"` in `device/core/display/mod.json:10` so changing the language saves immediately without restarting `dji_glasses`.

#### [MAJOR-2] Raw logs, alert lines, user-supplied strings, and control-logic fields are translated unconditionally, enabling misleading accidental translations
- **Evidence:** `device/lib/ui/draw.c:1221-1227,1538`; `device/core/settings/settings.c:508-512,598-602,611,679-683,692,841,1134`; `device/lib/ui/lang/th.txt:503-504,524-525,584-585`.
- **Detail:**
  1. **Raw logs and alerts:** `tg_ui_pane()` translates `label` and `value` on `TG_ITEM_LOG` and `TG_ITEM_ALERT`, and `tg_ui_detail()` translates `text` (`draw.c:1538`, which in `settings.c:1134` is the raw log message `l->msg`). Concrete inputs:
     - An alert row `analog  ·  No video` or `settings  ·  Failed` has its log message translated inside an English log line; a log detail body `"Range"` becomes `"นอกช่วง"`, `"12 s"` becomes `"12 วินาที"`, and `"Foo  bar › baz"` matches `%s  %s › %s`. This also contradicts `docs/tangzlol/evidence/phase2/README.md:20` (*"ยังเป็นอังกฤษ: ... ข้อความ log"*).
  2. **User-supplied string config values and peer hostnames (`TG_ITEM_ROW`):** `settings.c:692` places raw non-secret string values (e.g., Wi-Fi SSID, hotspot name, country code) in `TG_ITEM_ROW.value`, and `settings.c:598-599` places peer hostnames (`c->name`) in `TG_ITEM_ROW.value`. Concrete inputs:
     - A Wi-Fi SSID or hostname named `"Home"`, `"System"`, `"Off"`, `"Top"`, `"Analog"`, `"Range"`, or `"Home  ·  5G"` is translated into `"หน้าหลัก"`, `"ระบบ"`, `"ปิด"`, `"บน"`, `"อนาล็อก"`, `"นอกช่วง"`, or `"หน้าหลัก  ·  5G"`, misrepresenting the actual stored value to the user. (Only the sentinels `"not set"`, `"a PC or phone"`, `"a device"` should be translated; user strings should stay verbatim.)
  3. **Control-logic `value` fields (`TG_ITEM_TOGGLE`, `TG_ITEM_BAR`):** `pane_row()` (`draw.c:912`) tests `*it->value == '1'` and `draw_bar()` (`draw.c:985`) calls `atoi(it->value)`. Passing their `.value` through `tr_keep()` works today only because `th.txt` happens to contain no pure-digit entry, needlessly coupling UI logic to the dictionary.
  4. **Context-overloaded global entries:** `th.txt:584-585` translates bare `"Range"` to `"นอกช่วง"` (*"out of range"*, for `quickbar.c:387`). Any mod setting, label, or status named `"Range"` (meaning distance/span) will display as *"Out of range"*. Similarly, `"Video"` → `"มีภาพ"` (*"has picture"*, `th.txt:503-504`) and `"%d found"` → `"พบ %d ช่อง"` (*"found %d channels"*, `th.txt:524-525`) bake channel-list meaning into generic phrases.
- **Recommendation:**
  - In `tg_ui_pane()` (`draw.c:1221-1227`), do not translate `TG_ITEM_LOG` (`label`/`value`), `TG_ITEM_ALERT` (`label` after the first `·`, or skip `TG_ITEM_ALERT` entirely), `TG_ITEM_TOGGLE.value`, or `TG_ITEM_BAR.value`.
  - In `tg_ui_detail()` (`draw.c:1538`), translate `title` only, not the raw `text` body.
  - Consider guarding `TG_ITEM_ROW.value` (or translating only known sentinel phrases rather than arbitrary user/SSID values, though `draw.c` cannot distinguish an SSID from `"a device"` without either a smaller allowlist or leaving `TG_ITEM_ROW.value` untranslated except specific sentinels).
  - Revisit `"Range"` → `"นอกช่วง"` (e.g., if `quickbar.c` stays untouched, document this collision explicitly or use a neutral/short wording if any other mod uses `"Range"`).

---

### MINOR

#### [MINOR-1] `tg_ui_pane()` skips translating `s->live` when `s->nlive > 2`
- **Evidence:** `device/lib/ui/draw.c:772,1196,1238-1245`.
- **Detail:** `draw_live()` (`draw.c:772`) clamps `int n = s->nlive > 2 ? 2 : s->nlive;`, whereas `tg_ui_pane()` (`draw.c:1238`) checks `s->nlive <= 2` and skips translation completely if a caller passes `nlive > 2`. The guard avoids an OOB read in `pane_text()` (`draw.c:1196`, which loops `i < s->nlive`), so there is no memory bug, but the 2 drawn live lines silently stay English. Clamping `int nl = s->nlive > 2 ? 2 : s->nlive; t.nlive = nl;` (when copying into `live[2]`) keeps both translation and `pane_text()` consistent and safe.

#### [MINOR-2] `ui_state` language mismatch on `s->hint` and `tg_ui_dialog()` default `alt == NULL`
- **Evidence:** `device/lib/ui/draw.c:1216-1246,1455,1466`; `device/lib/ui/ui.c:162,196`.
- **Detail:**
  - In `tg_ui_pane()`, `title`, `note`, `status`, `rail`, and `items` are passed to `ui_state_pane()` in Thai, while `t.hint` is never translated in `tg_ui_pane()` (translated later in `hint_line()`). Verified via harness: `ui_state_pane` received `title="ช่องอนาล็อก"` and `hint="BACK  close"`.
  - In `tg_ui_dialog()` (`draw.c:1455,1466`), when `alt == NULL` (as in `thai_driver.c:174`), the drawn button is `labels[1] = tr("Cancel", ...)` (`"ยกเลิก"`), but `ui_state_dialog()` receives raw `alt` (`NULL`) and writes `"Cancel"` (`ui.c:196`). Passing `labels[1]` to `ui_state_dialog()` fixes the discrepancy.
  - Note also that because `ui_state` publishes translated Thai strings on the goggles by default, host `tg ui` commands/scripts (`host/core/src/ui.ts`) using English names (e.g., `tg ui go Mods/Display`) will need Thai labels, `#index`, or `language=English`.

#### [MINOR-3] `tr()` drops trailing spaces on dot-joined translations, and `%s  %s › %s` shadows `" · "` splitting and wastes arena space when unchanged
- **Evidence:** `device/lib/ui/draw.c:134-166,180-181,187,195`; `device/lib/ui/lang/th.txt:242-243`.
- **Detail:**
  1. **Trailing spaces dropped:** When `dot == NULL`, `draw.c:187` trims trailing spaces from `end`, and `draw.c:195` sets `next = end`, so `sn = 0` drops trailing spaces whenever any segment translates. Verified concrete input: `tr("Home  ·  Mods   ")` returns `"หน้าหลัก  ·  ม็อด"`, while `tr("foo  ·  bar   ")` returns `"foo  ·  bar   "`.
  2. **`%s  %s › %s` returns `1` even when nothing changed:** `tr_holes()` (`draw.c:164`) always returns `1` on match. Verified concrete inputs:
     - `tr("Foo  bar › baz")` writes `"Foo  bar › baz"` into `buf` and returns `buf` (`tr_keep()` consumes 17 bytes of `g_tr_arena` for an unchanged string).
     - `tr("Foo  bar › baz  ·  12 s")` matches `%s  %s › %s` with `%s` #3 = `"baz  ·  12 s"`, calls `tr_part()` (which does not split on `" · "`), returns `buf != s`, and prevents `tr()` (`draw.c:181`) from splitting on `" · "` — leaving `"12 s"` untranslated. Checking `strcmp(buf, s) != 0` (or tracking `changed` in `tr_holes`) fixes both.

#### [MINOR-4] `wrap_lines()` unnecessarily backs up when a buffer-capped line already ends at a break boundary
- **Evidence:** `device/lib/ui/draw.c:1398,1405-1408`.
- **Detail:** When `take < total` (`capped = 1`) and `fits == 1`, the inner loop always searches backwards from `b = take - 1` for `break_before(p, b)` without checking whether `break_before(p, take)` is already true.
  - Verified concrete input: 383 bytes with a space at index 10 and a space at index 383 (`"aaaaaaaaaa a...a bbb"`), `max_w = 100000` (fits): `wrap_lines()` broke at index 10 (`len0 = 10, len1 = 376`) instead of keeping the full 383-byte word that ended right before the space at byte 383.
  - Fix: `int capped = take < total && !break_before(p, take);`.

#### [MINOR-5] Thai FPV terminology and untranslated console/Analog strings in `th.txt`
- **Evidence:** `device/lib/ui/lang/th.txt:206-213,512-513,530-531`; `device/core/settings/settings.c:511,541-542,602,680`; `mods/analog/entry.c:174,180,197`.
- **Detail:**
  1. **Misleading FPV terminology (`th.txt:512-513,530-531`):** `"on air"` → `"ออกอากาศ"` and `"On air: OK again"` → `"ออกอากาศอยู่: กด OK อีกครั้ง"`. In Thai, `"ออกอากาศ"` means broadcasting/transmitting, which is counterintuitive on FPV goggles (a receiver) where `"on air"` means a live analog video channel is currently being received/displayed. Something like `"กำลังรับภาพ"` / `"กำลังแสดงภาพ"` / `"ใช้อยู่"` (and `"กำลังแสดงภาพ: กด OK อีกครั้ง"`) avoids implying radio transmission.
  2. **Awkward failure wording (`th.txt:206-213`):** `"Off at power-on, not stopped"` → `"ปิดตอนเปิดเครื่อง แต่ยังไม่หยุด"` reads slightly ambiguously (*"ปิดเมื่อเปิดเครื่องครั้งหน้า แต่ยังไม่หยุด"* is clearer); `"Not rebooted"` / `"Not powered off"` → `"ไม่ได้รีบูต"` / `"ไม่ได้ปิดเครื่อง"` (*"รีบูตไม่สำเร็จ"` / `"ปิดเครื่องไม่สำเร็จ"* makes failure clearer).
  3. **Untranslated strings visible on console and Analog FPV screens:**
     - `settings.c:680`: `"live"` and `"edited"` row chips — appear on nearly every setting row of Display and Analog FPV pages (not visible in `docs/tangzlol/evidence/phase2/th_mod_page.png` because `thai_driver.c:74-85` omitted `.tag = "live"`).
     - `settings.c:511`: `"the default"` and `"set"` (password field states; `"not set"` is translated while these two are not).
     - `settings.c:602`: `"watching"` fallback tag on Home viewers.
     - `mods/analog/entry.c:174,180,197`: LIVE rail footer `shortv` values `"Starting"`, `"Stopping"`, `"Pick"` (`th.txt` has `"Starting…"` and `"Stopping…"` with ellipsis, not the bare forms).
     - `settings.c:541-542`: `mod_preview()` builds `"<label> <value>  ·  <label> <value>"` on the Mods list (e.g., `"Bandwidth 20 MHz  ·  Antennas All four"`), which stays English because there is no `"%s %s"` hole (sensible to avoid broad accidental matching, but worth noting).

#### [MINOR-6] Redundant copy from `thai[64]` back into `m[32]` for the `"···  %d more"` indicator
- **Evidence:** `device/lib/ui/draw.c:1341-1347`.
- **Detail:** `snprintf(m, sizeof m, "%s", shown)` copies the translated string from `thai[64]` back into `m[32]`. With `"···  อีก %d"`, even `INT_MAX` (`2147483647`) is 29 bytes (fits `m[32]`), so there is no truncation today, but if the Thai phrasing ever grew by 3+ bytes it would truncate mid-UTF-8. Passing `shown` directly to `tg_ui_text_width()` and `tg_ui_text()` removes both the copy and the tight 32-byte limit.

#### [MINOR-7] Test coverage gaps and Windows CRLF fragility in `lang.test.ts`
- **Evidence:** `device/lib/ui/test/lang.test.ts:37,42-101`; `device/lib/ui/test/thai.test.ts:126-136`; `device/lib/ui/test/thai_driver.c:74-85,177-179`.
- **Detail:**
  - `lang.test.ts` thoroughly checks whole-entry parity with `lang_th.h`, hole matching, dot splitting, hint key prefixes, atlas glyph coverage, and dialog `wrap3` break positions, **but does not automatically test**:
    - Screen entry points (`tg_ui_pane`, `tg_ui_message`, `tg_ui_dropdown`, `tg_ui_dialog`, `tg_ui_detail`, `hint_line`, `toggle`) or direct `tg_ui_text` / `tg_ui_text_width` translation (the `pane`/`channels`/`dialog` commands in `thai_driver.c` are only used for manual PNG snapshots, and `thai_driver.c:74-85` omits `.tag = "live"`).
    - `g_tr_depth` balance across screen calls and malloc-failure / empty-list paths, or `g_tr_arena` exhaustion on a pane with hundreds of constructed rows.
    - The new `wrap_lines()` buffer-capped word-break logic (`capped = take < total` at `draw.c:1398-1408`): `thai.test.ts:126` uses a single 601-byte cluster with no spaces/ZWSPs (`b <= 0`), so it never exercises the `capped` branch breaking at a word boundary!
    - `lang_load()` / `TG_UI_LANG` environment handling (`thai_driver.c:177-179` mutates `g_lang` directly instead of calling `lang_load()`).
  - `lang.test.ts:37` parses `th.txt` with `.split("\n")` and `.split("\n\n")` without stripping `\r` (unlike line 29), so a Windows CRLF checkout of `th.txt` would break `lang.test.ts` even though `gen_lang.py` handles CRLF.

---

### NOTE

- **[NOTE-1] Literal invisible U+200B in source files:** `device/lib/ui/lang/gen_lang.py:33`, `device/lib/ui/test/lang.test.ts:25,97`, and `device/lib/ui/test/thai.test.ts:35` embed a literal invisible zero-width space character rather than `\u200b`, making diffs and reviews harder to inspect visually.
- **[NOTE-2] Process-global translation state:** `g_lang`, `g_tr_depth`, `g_tr_arena`, and `g_tr_used` (`draw.c:63-66`) are non-thread-safe file-scope statics. This is fine for current `tg_ui` apps (all single-threaded on the UI canvas), as long as that single-threaded contract remains true.
- **[NOTE-3] `tr_match()` `%d` accepts leading `+`/`-`:** `draw.c:111` allows optional `+`/`-` before digits, so `"-5 s"` → `"-5 วินาที"` and `"-5 more"` → `"อีก -5"`. Because `+%d more` (`th.txt:56`) precedes `%d more` (`th.txt:518`) in `LANG_TH_HOLES`, `"+3 more"` correctly produces `"+อีก 3"` rather than `"อีก +3"` — keep `+%d more` ordered before `%d more` if `th.txt` is ever reordered.
- **[NOTE-4] `device/lib/ui/font/gen_font.py:77` & `CLAUDE.md`:** Both changes are accurate documentation/comment updates only.

---

## Checklist Verification

1. **Memory safety & termination (`tr`, `tr_part`, `tr_holes`, `tr_match`, `tr_keep`, `hint_line`, `m[32]`, arena, `g_tr_depth`):**
   - **Pass.** All loops strictly advance (`tr_match` advances `pat`/`s`, `tr()` advances `p` by ≥4 bytes per `" · "` separator, `tr_holes` recursion is capped at `depth < 2` with ~2.5 KB max stack).
   - Buffer bounds (`in[256]`, `out[512]`, `thai[512]`, `part[256]` in `hint_line`, `g_tr_arena[32768]`) are checked before every write, including when remaining arena space is `n == 0` (`o + 1 >= n` and `o + vn >= n` and `o + tn + sn >= n` all reject before writing `buf[0]`). Whole-entry lookups return static pointers into `LANG_TH` and still succeed even when the 32 KB arena is completely full.
   - No pointers into `g_tr_arena` outlive a screen call: `ui_state_*` (`device/lib/ui/ui.c:151-207`) copies strings by value into `st_view`/`st_modal`, `pane_text`/`detail_text` write via `fprintf`, and `items`/`tabs`/`thai` arrays are freed before return.
   - `g_tr_depth` is balanced on every return path of `tg_ui_message`, `tg_ui_pane`, `tg_ui_dialog`, `tg_ui_detail`, and `tg_ui_dropdown` (including `malloc` failure and `n <= 0`).
   - Minor caveats noted in **MINOR-3** and **MINOR-6**.

2. **`tg_ui_pane()` translated copy:**
   - **Pass with caveats.** Copies `*s`, translates `head.{title,note,status}`, `items[i].{label,detail,value,tag}`, `tabs[i].{label,value}`, and `live[i].{label,value}`, preserving `pinned`, `sel`, `focus`, `tab`, `dim_rail`, `icon`, `level`, `dot`, `danger`, `pos`, `min`, `max`, `kind`. `ui->row_box` / `ui->row_box_ok` still work identically. On `malloc` failure for `items` or `tabs`, `t.items`/`t.tabs` safely fall back to the original untranslated pointers and `free(NULL)` is safe.
   - Issues noted in **MAJOR-2** (over-broad item translation), **MINOR-1** (`nlive > 2`), and **MINOR-2** (`s->hint` in `ui_state_pane`).

3. **Behavior with Thai NOT chosen (`g_lang == 0`) and `wrap_lines()`:**
   - **Pass with minor edge case.** When `g_lang == 0`, `tr()` immediately returns `s`, `tr_enter()` returns `0` (verified zero `malloc` calls in `tg_ui_pane()`), `toggle()` computes `max(width("OFF"), width("ON"))` == `width("OFF")`, and `hint_line()`/`more` skip `snprintf`. Behavior is identical to before Phase 2 apart from `wrap_lines()`.
   - `wrap_lines()` (`draw.c:1390-1420`) always terminates and strictly advances `p` on all inputs (verified analytically and across 2,000 fuzz inputs including `max_w = 0`, leading spaces/ZWSPs, combining-mark floods, and invalid UTF-8). One minor non-safety edge case when a buffer-capped line already ends at a break boundary is noted in **MINOR-4**.

4. **Wrong translations by accident:**
   - **Flagged as MAJOR-2** (raw logs/alerts/detail body, user string settings / SSIDs / peer hostnames in `TG_ITEM_ROW`, and context-overloaded entries like `"Range"` → `"นอกช่วง"`).

5. **`lang_load()` calling `tgc_cfg_get("core.display", "language", ...)` and `tgc.h` reachability:**
   - **Pass.** `tgc_cfg_get()` (`device/runtime/common/tgc.c:602-619`) returns `(int)strlen(out) >= 0` with NUL-terminated `out` when found in schema or config, and `-1` when missing from both. `draw.c:77` sets `g_lang = 0` iff `tgc_cfg_get(...) >= 0 && !strcmp(v, "English")`, defaulting cleanly to Thai (`1`) when missing or unconfigured.
   - **Cost:** Called once per `tg_ui_open*()` inside `ui_fonts_load()` (`draw.c:226`); reads `core.display.conf` + `current/settings` once at startup (<1 ms), negligible alongside loading five `.tgf` font atlases.
   - **Process scope:** `host/core/src/mod/manifest.ts:187` forbids `build.preload` from using SDK libraries (`"ui"`), so `draw.c` only runs in standalone `build.bins` executables (`core.settings`, `analog/channels`, `analog/quickbar`), all of which already link `tgc.c` and read config.
   - **Build reachability:** `host/cli/src/build.ts:237,239,296-301` always includes `-I device/runtime/common` in `COMMON` and compiles `device/runtime/common/tgc.c` whenever `unit.use` includes `"ui"`. Host builds define `-DTG_HOST` (skipping `#include "tgc.h"`).

6. **`device/core/display/mod.json`:**
   - **Schema valid; runtime behavior flagged as MAJOR-1.** The new `"language"` field is valid under `contract/mod.schema.json` and `host/core/src/mod/manifest.ts` (schema 2, valid enum key/label/default/options, 4 fields ≤ `settings_fields` 32). `core.display` (`display.c`) does not draw text and does not need to react to `"language"`, which is precisely why `"language"` should carry `"live": true` (**MAJOR-1**).

7. **`lang/th.txt` and `gen_lang.py`:**
   - `gen_lang.py --check` passes (`lang_th.h` matches `th.txt` exactly; 174 whole entries in `strcmp`/UTF-8 byte order + 17 hole entries).
   - All multi-hole entries (`%s  %s › %s`, `Up %dd %dh`, `Up %dh %dm`, `%d-%d of %d`) preserve exact positional order.
   - All key hints preserve `OK`/`BACK`/`UP`/`DOWN`/`LEFT`/`RIGHT` + double-space formatting so `hint_line()` parses them accurately (visually confirmed in `docs/tangzlol/evidence/phase2/th_mod_page.png` and `th_channels.png`).
   - All 191 Thai entries have zero tall-consonant + `ำ` (U+0E33) or other Phase 1 shaping defects, every character exists in all 5 `.tgf` atlases, and all quickbar/dialog Thai strings fit their pixel boxes (widest quickbar values in `TG_FONT_TITLE`: `"Arm อยู่"` 173 px, `"นอกช่วง"` 160 px, `"ล้มเหลว"` 149 px ≤ `TILE_W` 210 px; widest dialog buttons: `"ปิดเครื่องเลย"` 165 px ≤ 318 px).
   - Terminology and missing-string findings are noted in **MAJOR-2** and **MINOR-5**.

8. **Tests (`lang.test.ts`, `thai.test.ts`, `thai_driver.c`):**
   - Existing tests accurately verify what they claim and pass (17/17). Gaps and CRLF fragility are detailed in **MINOR-7**.

---

## What Was Run and Output

All commands were executed read-only against `C:\Users\thani\tzmod-review\p2r1\repo`, with temporary test binaries built in `%TEMP%\p2r1_review` and deleted afterwards (`git status --short` confirmed empty).

1. **`gen_lang.py --check`:**
   - Command: `C:\Users\thani\.venvs\tzmod\Scripts\python.exe device\lib\ui\lang\gen_lang.py --check`
   - Output: exit code `0` (`lang_th.h` matches `th.txt`).
2. **UI Thai & Language tests (Node v24.20.0 + gcc 16.2.0 w64devkit):**
   - Command: `node --test --test-force-exit --import=./host/leftovers.ts device/lib/ui/test/thai.test.ts device/lib/ui/test/lang.test.ts`
   - Output: `17 pass, 0 fail, 0 skipped` (2093 ms).
3. **Quickbar/dialog width & `th.txt` shaping audit (compiled `thai_driver.c` in `%TEMP%` + Python):**
   - All 13 quickbar captions/values measured in Thai vs English (all ≤ 173 px inside `TILE_W = 210`).
   - All 9 dialog buttons/titles measured in Thai (all fit cleanly).
   - All 191 `th.txt` entries scanned for tall-consonant + `ำ`, `TONE+UPPER`, `DOUBLE UPPER`: `0` shaping hazards found.
4. **Custom C stress/fuzz harness against `draw.c` (compiled with `-O1 -g -Wall -Wextra -DTG_HOST` in `%TEMP%`):**
   - Confirmed: `small_buf_safe` (`n = 0, 1`), `arena_full_safe` (`g_tr_used = 32768`), `pane_1000_rows` (`g_tr_depth = 0`, `g_tr_used = 32734`, `row_box_ok = 1`), `malloc_fail_paths` (all 5 screen functions return cleanly with `g_tr_depth = 0`), `g_lang0_zero_mallocs` (`0` allocations in `tg_ui_pane`), and `fuzz_2000` (2,000 randomized inputs with invalid UTF-8, dots, `%`, ZWSP, arrows, Thai marks through `tr()`, `wrap_lines()`, and `hint_line()` — all terminated cleanly with exit code `0`).
   - Empirically confirmed **MINOR-2** (`state_hint=[BACK  close]`, `dialog_null_alt_state=[<NULL>]`), **MINOR-3** (`trailing_spaces_translated=[หน้าหลัก  ·  ม็อด]`, `hole_shadows_dot=[Foo  bar › baz  ·  12 s] (in_buf=1)`, `hole_unchanged_uses_buf=[Foo  bar › baz] (in_buf=1)`), and **MINOR-4** (`wrap_capped_at_space: nl=2 len0=10 len1=376`).
5. **Visual inspection of developer evidence screenshots:**
   - Inspected `docs/tangzlol/evidence/phase2/th_mod_page.png`, `th_channels.png`, and `th_dialog.png`: Thai shaping, tone/vowel placement, keycap alignment, and dialog word breaks render cleanly (and confirmed `th_mod_page.png` omits `.tag = "live"` chips).

## What Was Not Checked

- **Linux-only host tests (`settings.test.ts`, `uistate.test.ts`, `channels.test.ts`, `uisound.test.ts`, full `pnpm test` / `pnpm typecheck`):** Not run (this disposable clone has no `node_modules` and is on Windows; Linux-only C tests were also NOT RUN by the developer).
- **Android NDK cross-compilation (`tg dev build`) and on-goggles runtime (`core.display`, `core.settings`, `channels`, `quickbar` on DJI Goggles 3 firmware 01.00.1600):** Not run (no NDK/device/adb; also NOT RUN by the developer).

---

CONDITIONAL PASS
