# Code Review Report — Tangzlol-FPV Mod analog, Phase 1 (Thai text in `tg_ui`), Round 1

- **Reviewer model:** Antigravity (Gemini 4, High)
- **Reviewed commit:** `079ddcf14ebc3d2231bd42b1b84e481455f07ecb` (`079ddcf`) against parent `ccec424`
- **Repository:** `C:\Users\thani\tzmod-review\round1\repo` (read-only audit; untouched)

---

## Executive Summary

The Phase 1 implementation of Thai text rendering, positional shaping, and cluster-aware line breaking in `device/lib/ui/draw.c` and `device/lib/ui/font/gen_font.py` is clean, minimal, and memory-safe across all reachable paths in `draw.c` on NUL-terminated inputs. All five `.tgf` atlases preserve all 103 upstream Latin entries byte-for-byte (headers, tables, offsets, and coverage bitmaps), and ASCII/Latin text behavior matches `ccec424` while fixing the upstream `fit_bytes()` binary-search bug on multibyte UTF-8 characters.

No `BLOCKER` issues were found in production runtime code. However, four `MAJOR` issues should be resolved before merging/shipping:
1. Missing SIL OFL 1.1 license bundling and attribution for Noto Sans Thai (`host/cli/src/build.ts`, `THIRD-PARTY-NOTICES`).
2. `fit_bytes()` returning `> 255` on clusters exceeding 255 bytes, causing `tg_ui_detail()` to silently drop tail bytes.
3. Missing bounds validation in `gen_font.py:kept_latin()`, allowing crashes or silent atlas corruption on malformed `.tgf` files.
4. A real out-of-bounds stack read past NUL in the new host test (`thai.test.ts:123` calling `"cut 3 ab"` via `thai_driver.c:114`).

---

## Findings

### MAJOR

#### 1. SIL OFL 1.1 license and attribution omitted from device build packaging and `THIRD-PARTY-NOTICES`
- **Location:** `host/cli/src/build.ts:283`, `THIRD-PARTY-NOTICES:337-342` (in relation to added files `device/lib/ui/font/NotoSansThai-{Regular,Bold}.ttf`, `device/lib/ui/font/OFL-NotoSansThai.txt`, and modified `device/lib/ui/font/*.tgf`)
- **Evidence:**
  - `OFL-NotoSansThai.txt` (SIL OFL 1.1, Copyright 2022 The Noto Project Authors, matching the embedded TTF `name` tables of both `NotoSansThai-Regular.ttf` and `NotoSansThai-Bold.ttf`, Version 2.002, no Reserved Font Name declared) was added to `device/lib/ui/font/`.
  - However, `host/cli/src/build.ts:283` packages UI fonts with:
    ```ts
    for (const f of readdirSync(join(root, "device/lib/ui/font")).filter((n) => n.endsWith(".tgf") || n === "OFL.txt").sort())
    ```
    This copies the five modified `.tgf` atlases (which are rasterized Modified Versions of Noto Sans Thai) and `OFL.txt` (Atkinson Hyperlegible only), while **omitting `OFL-NotoSansThai.txt`**. Under SIL OFL 1.1 Condition 2, every redistributed copy of Original or Modified Versions of the Font Software must include its copyright notice and license.
  - `THIRD-PARTY-NOTICES:337-342` credits Atkinson Hyperlegible and Atkinson Hyperlegible Mono, but does not mention Noto Sans Thai or The Noto Project Authors.
- **Suggested fix:** Include `OFL-NotoSansThai.txt` (e.g. `n.endsWith(".tgf") || n.startsWith("OFL")`) in `host/cli/src/build.ts:283` and add Noto Sans Thai's copyright/OFL notice to `THIRD-PARTY-NOTICES`.

#### 2. `fit_bytes()` can return `> 255` on a cluster longer than 255 bytes, causing `tg_ui_detail()` to silently drop bytes
- **Location:** `device/lib/ui/draw.c:1238`, `device/lib/ui/draw.c:1296-1300`
- **Evidence:**
  - `fit_bytes()` caps its search range at `hi = len < 255 ? len : 255` and checks `int fits = cut <= 255;` inside the binary search loop (lines 1220, 1227).
  - When `lo == 0` (the very first cluster exceeds 255 bytes, e.g. in a corrupted/adversarial log or config line), line 1238 falls back to `return cluster_end(text, 0, len);` without the 255-byte cap.
  - **Concrete trigger:** `"a"` followed by 100 Thai tone marks `U+0E48` (`่`, 301 bytes total) with `max_w = 500`. Tested via `wrap_all()`: returns `n = 1, start[0] = 0, len[0] = 301`.
  - In `tg_ui_detail()` (line 1297), `int k = len[first + i] < 255 ? len[first + i] : 255;` prevents a stack buffer overflow on `char buf[256]`, so this is not a memory-safety crash — **but** bytes `255..300` are silently dropped (never drawn on line 0, and skipped when `wrap_all()` advances `at` to `301`), and raw truncation at byte 255 can slice a multi-byte UTF-8 character in half, rendering `?`.
- **Suggested fix:** Cap the fallback in `fit_bytes()` to `<= 255` bytes (backing off to a UTF-8 code-point boundary so a multi-byte character is not split when clamping, while still advancing at least one code point).

#### 3. `gen_font.py:kept_latin()` lacks bounds validation on malformed `.tgf` atlases
- **Location:** `device/lib/ui/font/gen_font.py:76-93`, `device/lib/ui/font/gen_font.py:101-107`
- **Evidence:**
  - `kept_latin()` checks only `if b[:4] != b"TGF1": return None` (line 82).
  - A file of 4–15 bytes raises `struct.error` at line 84 (`struct.unpack_from("<H", b, 10)`).
  - A file where `16 + count * 20 > len(b)` raises `struct.error` at line 88.
  - Line 92 does `data += b[base + off:base + off + w * h]` without checking `base + off + w * h <= len(b)`. Python slicing past EOF silently yields fewer than `w * h` bytes, corrupting `len(data)` for every subsequent entry and silently producing an invalid `.tgf` file whose entries fail `glyph_exact()`'s bounds check (`-2`) at runtime.
  - If an existing atlas contains 0 non-Thai entries, `kept_latin()` returns `([], bytearray())`, which is truthy in `build()` (`if keep:` at line 102), silently writing an atlas with no Latin glyphs.
  - When `keep` is used, `build()` writes `line_h` and `ascent` from the current Pillow's `font.getmetrics()` (lines 101, 105) rather than preserving them from the existing atlas header, so a Pillow/FreeType version change could still alter header metrics while keeping Latin bitmaps.
- **Suggested fix:** Validate `len(b) >= 16`, `base <= len(b)`, `off <= len(b) - base`, and `w * h <= len(b) - base - off` in `kept_latin()` (returning `None` or raising a clear error on malformed input, and returning `None` if `table` is empty), and preserve header `line_h`/`ascent` alongside kept Latin entries.

#### 4. Out-of-bounds stack read past NUL in `thai.test.ts` / `thai_driver.c`
- **Location:** `device/lib/ui/test/thai.test.ts:123`, `device/lib/ui/test/thai_driver.c:113-114`
- **Evidence:**
  - `thai.test.ts:123` executes `"cut 3 ab"`, where `"ab"` is 2 bytes long (`strlen("ab") == 2`, `text[2] == '\0'`).
  - `thai_driver.c:114` passes `a = 3` directly to `cluster_start(line + off, a)` without clamping `a` to `strlen(line + off)`.
  - `cluster_start("ab", 3)` calls `joined_before("ab", 3)`, which reads `text[3]` — **one byte past the NUL terminator** inside `char line[8192]`, reading leftover stack bytes from previous `fgets()` lines.
  - **Concrete trigger:** Feeding `"cut 3 กา\ncut 3 ab"` (without a trailing newline on the second line) into the compiled `thai_driver.c` binary returns `0` then **`2`** (instead of `3`), because `line[9..11]` still holds `0xE0 0xB8 0xB2` (`า`, `thai_follows == 1`) from the previous command `"cut 3 กา"`. The test in `thai.test.ts` only passed by coincidence because `run()` appends `"\n"`, causing `fgets()` to overwrite `line[9]` with `'\0'`.
- **Suggested fix:** Fix the test case in `thai.test.ts:123` (e.g. `"cut 2 ab"` or `"cut 3 abc"`) and validate/clamp `0 <= a <= (int)strlen(line + off)` in `thai_driver.c:114`.

---

### MINOR

#### 5. `SARA AM` (`ำ`, U+0E33) collides with the ascenders of tall consonants (`ป ฝ ฟ ฬ`)
- **Location:** `device/lib/ui/draw.c:138-156`, `device/lib/ui/font/gen_font.py:134-162`
- **Evidence:**
  - `draw.c` raises and shifts tone marks left before `ำ` (`next == 0x0E33` -> `THAI_PUA_HIGHLEFT` on `ป ฝ ฟ ฬ`), but draws `U+0E33` (`ำ`) itself at its plain offset.
  - Measured directly from the committed `.tgf` bitmaps (pixel overlap at coverage `> 64`), the upper circle (nikhahit) of `ำ` collides directly with the tall ascender stem in all five atlases:
    - `body.tgf`: `ปำ` 9 px overlap, `ฝำ` 7 px, `ฟำ` 7 px, `ฬำ` 6 px
    - `strong.tgf`: `ปำ` 20 px, `ฝำ` 15 px, `ฟำ` 16 px, `ฬำ` 14 px
    - `small.tgf`: `ปำ` 4 px, `ฝำ` 4 px, `ฟำ` 5 px, `ฬำ` 3 px
    - `title.tgf`: `ปำ` 38 px, `ฝำ` 27 px, `ฟำ` 24 px, `ฬำ` 22 px
    - `mono.tgf`: `ปำ` 4 px, `ฝำ` 4 px, `ฟำ` 5 px, `ฬำ` 3 px
  - In `ป้ำ`, `้` is shifted far left (`box=[-3,-1..8,6]` in `body.tgf`) while `ำ`'s circle sits on `ป`'s stem (`box=[9,9..28,33]`), misaligning the tone mark relative to the circle.
  - Similarly, `U+0E4E` (YAMAKKAN, `๎`) has no `LEFT` form and overlaps `ป` (4 px in `body`, 15 px in `strong`, 33 px in `title`), though `U+0E4E` is archaic/rare.
- **Suggested fix:** Decompose `U+0E33` (`ำ`) into `U+0E4D` (nikhahit, which already has a `LEFT` PUA form) followed by `U+0E32` (`า`) during shaping/drawing.

#### 6. `LEFT` upper marks are over-shifted on `ป ฝ ฟ` due to `min(asc_x)` across `ฬ`, and `small.tgf` has a `-2` px inter-line gap
- **Location:** `device/lib/ui/font/gen_font.py:144-145`, `device/lib/ui/font/*.tgf`
- **Evidence:**
  - `asc_left = min(asc_x(font, c) for c in TALL)` uses the leftmost ascender column across `ป ฝ ฟ ฬ`. Because `ฬ` (`U+0E2C`) has a left-leaning curly ascender (`asc_x = -9` in `body`, `-16` in `title` vs `-4..-6` in `body` and `-8..-11` in `title` for `ป ฝ ฟ`), `LEFT` marks on `ป ฝ ฟ` are shifted 3–5 px further left than necessary.
  - In `body.tgf`, `LEFT ี` (`U+F5B5`) on `ป` starts at `x = -6` relative to `ป`'s pen (`ป` ink starts at `x = 2`, `adv = 18`); in `title.tgf`, `LEFT ี` starts at `x = -11` (`LEFT ึ` at `x = -12`), extending over the preceding glyph.
  - In `small.tgf` (`line_h = 37`), raised tone marks reach `yo = -2` while dropped lower vowels reach `yo + h = 37` (`line_gap = -2` px if stacked on adjacent lines). In `tg_ui_text()`, negative `yo` is bounds-checked safely (`if (py < 0 || py >= TG_UI_H) continue;`), so there is no memory-safety issue, only potential 1–2 px vertical touching in dense `small` text.

#### 7. `wrap_lines()` can split a multi-byte UTF-8 sequence when a single cluster exceeds 159 bytes
- **Location:** `device/lib/ui/draw.c:1145-1146`, `device/lib/ui/draw.c:200-206`
- **Evidence:**
  - When `total > 159` and `cluster_start(p, 159) == 0`, `wrap_lines()` executes `take = cluster_end(p, 0, 159)`.
  - Inside `cluster_end()`, `utf8_next(&p)` advances past byte 159 to complete a 3-byte code point (safe against OOB because `p` is NUL-terminated at `total > 159`), and `return end < len ? end : len;` clamps `end` to `159`, cutting inside the UTF-8 sequence.
  - **Concrete trigger:** `"a"` + 100 `U+0E48` (`่`, 301 bytes), `max_w = 500`. Observed `wrap_lines()` output: `nl = 2, strlen(out[0]) = 159`, ending in truncated bytes `E0 B9` (and `out[1]` starting with orphan continuation byte `88`), drawing `?` on both lines.
- **Suggested fix:** In `cluster_end()`, avoid advancing past `len` if doing so splits a code point (step back to the prior code point boundary `<= len` whenever `p - text > len` and at least one code point already fit).

#### 8. Important gaps in `device/lib/ui/test/thai.test.ts`
- **Location:** `device/lib/ui/test/thai.test.ts:48-129`
- **Evidence:**
  - `an ellipsis cut fits its box` (lines 126–129) only asserts `returned_width <= w` — it never verifies that `text_fit()` drew non-empty text (`> 0`), appended `…`, or refrained from cutting inside a Thai cluster.
  - `marks and zero-width spaces take no width; Latin is unchanged` (lines 87–95) only checks `width("Ab\u200bc") == width("Abc")` and `> 0`; it does not check `U+200C`, `U+200D`, `U+2060`, `U+FEFF`, or Latin wrapping/ellipsis parity.
  - No test exercises the `fit_bytes()` binary-search fix on multibyte characters (e.g. `·`, `—`, `‹`, `›`), long inputs crossing the 159-byte (`wrap_lines`) or 255-byte (`fit_bytes`/`text_fit`) limits, empty strings, `max_w <= 0` or narrower than one glyph, lone leading vowels (`เ`), all-marks strings, truncated/invalid UTF-8, or atlas fallback without PUA glyphs.
  - `every atlas has Thai and the positional forms` (lines 48–61) checks only codepoint presence, not bitmap bounds (`off + w * h <= data_size`), `NOTAIL` heights, or Latin byte-identity.
  - `gen_font.py` has no automated tests (idempotence or `kept_latin` validation).

---

### NOTE

#### 9. Defensive hardening and minor observations
- **`joined_before()` / `cp_before()` precondition (`device/lib/ui/draw.c:175-186`):** `cp_before(text, 0)` computes `i = -1` and reads `text[-1]`. Every current call site in `draw.c` guarantees `at >= 1` (`cluster_start` guards `at > 0`; `cluster_end` and `text_fit` advance by at least one code point first), so this is not reachable today, but adding `if (at <= 0) return 0;` to `joined_before()` makes the helper safe against future callers.
- **`zwsp_at()` / `skip_breaks()` NUL-termination assumption (`device/lib/ui/draw.c:195-197`, `214-217`):** `zwsp_at(text, at)` reads `text[at + 1]` and `text[at + 2]` relying on `text[len] == '\0'` and C `&&` short-circuiting (`0x00 != 0x80` and `0x00 != 0x8b`). All current callers pass `len == strlen(text)`, and guard-page tests confirmed zero OOB reads on truncated `"\xe2"` and `"\xe2\x80"` at page ends; passing `len` (checking `at + 2 < len`) would make it safe even on non-NUL-terminated slices.
- **Leading space / leading ZWSP / BOM edge behavior (`device/lib/ui/draw.c:1152-1156`, `1224-1238`):**
  - On ASCII strings starting with a leading space whose first word exceeds `max_w` (e.g. `" hello world"` at `max_w = 40`), `ccec424`'s `wrap_lines()` emitted an empty line 0 `""` (`take = 0`), whereas `079ddcf` emits `" h"` / `" "` (consistent with `wrap_all()`). Across all other 252 tested ASCII/Latin combinations, `tg_ui_text_width`, `text_fit`, `wrap_lines`, and `wrap_all` matched `ccec424` identically, except on multibyte Latin (`·`, `—`, `°`, `×`, `‹`, `›`) where `079ddcf` fixes `ccec424`'s broken `fit_bytes()` and mid-UTF-8 `wrap_lines()` cuts.
  - A leading zero-width character (`U+200B`, `U+FEFF`, etc.) before a cluster wider than `max_w` can emit an invisible first line containing only that zero-width character because its width is `0 <= max_w`.
- **Stale/minor comments & test driver detail:**
  - `device/lib/ui/draw.c:110`: `"FO DI"` should be `"FO FA"` (`ฝ`, U+0E1D).
  - `device/lib/ui/font/gen_font.py:18`: comment references `thai_shape`, whereas `draw.c` defines `thai_next` / `shaped_glyph`.
  - `device/lib/ui/font/gen_font.py:136`: `0x0E4E` is omitted from the explicit `adv = 0` list, though Noto Sans Thai already gives `U+0E4E` advance `0` in all five committed atlases (verified).
  - `device/lib/ui/font/gen_font.py:161`: `max(1, min(h, latin_ascent - yo))` would produce `h = 1` if `h == 0` (harmless because `w == 0`).
  - `device/lib/ui/test/thai_driver.c:74-77`: the demo `pane()` sets `.pos = 1` on `TG_ITEM_TOGGLE` items instead of `.value = "1"` (which `draw.c:713` reads), so all demo toggles render OFF.

---

## Verification Performed

1. **Git diff & static audit:** Reviewed full diff `git diff ccec424 079ddcf` across all 12 changed files plus related packaging/license files (`host/cli/src/build.ts`, `THIRD-PARTY-NOTICES`, `device/lib/ui/ui_internal.h`, `host/leftovers.ts`) and developer test transcripts in `C:\Users\thani\tzmod-review\round1\review_inputs` (confirmed `failing_upstream.txt` and `failing_tangzlol.txt` are byte-identical).
2. **Binary `.tgf` & TTF verification (Python, read-only):**
   - Parsed all five `.tgf` atlases at `ccec424` and `079ddcf`: verified headers (`px`, `line_h`, `ascent`, `reserved`) and all 103 Latin entries (codepoints, dimensions, offsets, advances, and bitmap bytes) are **100% byte-identical** across all five atlases.
   - Verified all 217 entries per atlas have unique codepoints and valid in-bounds bitmap offsets (`off + w * h <= data_size`).
   - Verified `NOTAIL` cropping on `ญ` (`U+0E0D`) and `ฐ` (`U+0E10`) removes the tail cleanly at `latin_ascent` with zero overlap against `ุ`/`ู`.
   - Checked pixel overlaps and overhangs across all Thai positional combinations (`ปำ`/`ฝำ`/`ฟำ`/`ฬำ`, `ป้ำ`, `น้ำ`, `ปี่`, `ฎุ`, `ฏู`, `ญุ`, `ฐุ`, `ป๎`).
   - Verified embedded `name` tables of `NotoSansThai-Regular.ttf` and `NotoSansThai-Bold.ttf` against `OFL-NotoSansThai.txt`.
3. **Host test execution (`C:\Users\thani\tools\w64devkit\bin\cc` + Node `v24.20.0`, outputs in `$env:TEMP` only):**
   - Compiled `device/lib/ui/test/thai_driver.c` with `-O1 -Wall -Wextra -Werror -Wno-unused-parameter -Wno-format-truncation -std=gnu11 -DTG_HOST`: exit code `0`, zero warnings.
   - Ran `node --test device/lib/ui/test/thai.test.ts`: **8/8 passed** (2379 ms).
4. **Custom guarded-memory fuzzing & differential harness (compiled in `$env:TEMP\tzmod_r1` and removed afterward):**
   - Placed test strings flush against both leading and trailing `VirtualAlloc(..., PAGE_NOACCESS)` guard pages and exercised `tg_ui_text_width`, `tg_ui_text`, `text_fit`, `wrap_lines`, `fit_bytes`, `wrap_all`, `cluster_start`, and `cluster_end` on: empty string, all 255 single bytes `0x01..0xFF`, 24 malformed/truncated UTF-8 & Thai edge cases, 300–540 byte single-cluster/ZWSP/continuation strings, widths `{-5, 0, 1, 5, 10, 18, 25, 40, 80, 200, 1000}`, and 2,000 randomized adversarial inputs. Result: **zero crashes, zero OOB reads, zero infinite loops** in `draw.c`; confirmed the `wrap_lines` 159-byte UTF-8 split and `fit_bytes` 301-byte return described in Findings #2 and #7.
   - Compiled `draw.c` from `ccec424` vs `079ddcf` side-by-side and diffed outputs across 21 ASCII/Latin/multibyte-Latin strings × 12 widths (252 cases): confirmed identical behavior on all normal ASCII/Latin cases, plus the leading-space difference and `fit_bytes` multibyte fix noted above.
   - Reproduced Finding #4 directly against `thai.exe` (`"cut 3 กา\ncut 3 ab"` -> `0`, `2`).

## What Was Not Checked

- **Executing `gen_font.py` end-to-end / runtime idempotence check:** Pillow (`PIL`) is not installed in the local Python environment, so `gen_font.py` was audited statically and verified against the committed `.tgf` binaries rather than re-executed to confirm byte-for-byte regeneration idempotence.
- **Visual inspection of rendered PPM screenshots (`pane`, `dialog`) and on-device goggles rendering:** Per review constraints (no device/adb/USB), visual quality was assessed from raw glyph bitmap geometry/overlaps rather than full-screen rendered UI images or real hardware.
- **Full repository test suite (`pnpm test`):** Not re-run locally; relied on the provided Windows transcripts in `review_inputs/` (verifying `failing_upstream.txt` == `failing_tangzlol.txt`) and ran `thai.test.ts` directly.

---

**Verdict: CONDITIONAL PASS**
