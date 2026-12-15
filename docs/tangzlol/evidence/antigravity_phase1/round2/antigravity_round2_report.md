# Code Review Report — Tangzlol-FPV Mod analog, Phase 1 (Thai text in `tg_ui`), Round 2 (Re-review)

- **Reviewer model:** Antigravity (Gemini 4, High)
- **Reviewed commit:** `d4b304820daaf71890beb3c4a50fcdf008a92128` (`d4b3048`), diffed against Round 1 commit `079ddcf` (and upstream `ccec424`)
- **Repository:** `C:\Users\thani\tzmod-review\round2\repo` (read-only audit; untouched, verified clean via `git status --short`)

---

## Executive Summary

All four `MAJOR` findings from Round 1 — plus Round 1 `MINOR #7` (`wrap_lines()` splitting multi-byte UTF-8 on >159-byte clusters) and three Round 1 `NOTE` items (`joined_before()` offset-0 guard, `"FO FA"` comment, `thai_next` comment) — are **resolved**.

Static analysis, 85,618 guarded-memory fuzz/invariant checks, differential testing against both `079ddcf` and upstream `ccec424`, and end-to-end execution of `gen_font.py` (Pillow 13.0.0) confirm **no new defects** in memory safety, loop termination/progress, ASCII/Latin behavior, or atlas regeneration (all five `.tgf` files regenerate 100% byte-identically). The three deferred Round 1 `MINOR` findings (5, 6, 8) are acceptable to leave open for Phase 1.

Only three non-blocking documentation/evidence `NOTE`s remain (most notably, `round1_fix_tests_windows.txt` recorded 9 skipped Thai tests rather than 9 passed because `cc` was absent from `PATH` during that capture, even though all 9 tests pass when `cc` is present).

---

## 1. Round 1 MAJOR Resolution Status

| Round 1 Finding | Status | Evidence (`file:line`) |
|---|---|---|
| **MAJOR 1:** SIL OFL 1.1 shipping & attribution for Noto Sans Thai | **Resolved** | `host/cli/src/build.ts:283` now filters `n.endsWith(".tgf") \|\| n === "OFL.txt" \|\| n === "OFL-NotoSansThai.txt"`, staging `OFL-NotoSansThai.txt` into `${device.files.ui_fonts}` (`lib/ui`) alongside `OFL.txt` and all five `.tgf` atlases. `THIRD-PARTY-NOTICES:507-603` (added in `7021b2a`) includes the full copyright notice (`Copyright 2022 The Noto Project Authors (https://github.com/notofonts/thai)`) and verbatim SIL OFL 1.1 license text matching `device/lib/ui/font/OFL-NotoSansThai.txt`. `git grep` across the repository confirmed no other runtime UI font staging site exists. |
| **MAJOR 2:** `fit_bytes()` returning `> 255` on >255-byte clusters (and **MINOR 7:** `wrap_lines()` UTF-8 split at 159 bytes) | **Resolved** | `device/lib/ui/draw.c:1247` caps the `lo == 0` fallback to `cluster_end(text, 0, len < 255 ? len : 255)`. `device/lib/ui/draw.c:203-215` updates `cluster_end()` to probe the next code point `q` via `utf8_next(&q)` before committing `p = q`, stopping at the last whole code point `<= len`. Verified via `device/lib/ui/test/thai.test.ts:126-135` (301-byte cluster) and guarded-memory fuzzing: `fit_bytes()` always returns `1 <= take <= min(len, 255)`, `wrap_all()` drops zero non-break bytes, and neither `wrap_all()` nor `wrap_lines()` splits valid UTF-8. |
| **MAJOR 3:** `gen_font.py:kept_latin()` missing bounds validation & header metric preservation | **Resolved** | `device/lib/ui/font/gen_font.py:84-101` checks `len(b) < 16`, `base = 16 + count * 20 > len(b)`, and per-kept-glyph `base + off + w * h > len(b)` (raising `SystemExit` with clear diagnostics), returns `None` when `table` is empty (re-rendering Latin cleanly), and returns `(table, data, line_h, ascent)`. `device/lib/ui/font/gen_font.py:110-116` preserves the kept atlas's `line_h` and `ascent` in both the output header and the `thai(...)` baseline calculation. Verified empirically with Pillow 13.0.0 across 8 malformed/edge-case atlases and full regeneration. |
| **MAJOR 4:** Out-of-bounds stack read past NUL in `thai.test.ts` / `thai_driver.c` | **Resolved** | `device/lib/ui/test/thai_driver.c:114-115` clamps `a` to `[0, (int)strlen(line + off)]` before calling `cluster_start()`. `device/lib/ui/test/thai.test.ts:123` replaces `"cut 3 ab"` with `"cut 2 ab"` and adds `"cut 9 ab"` (expecting `"2"`). Verified Round 1's exact reproducer (`"cut 3 กา\ncut 3 ab"` without trailing newline) now returns `0` and `2`, and negative/huge/empty inputs are safe. |

*(Also resolved from Round 1 NOTEs: `device/lib/ui/draw.c:184` adds `if (at <= 0) return 0;` in `joined_before()`; `device/lib/ui/draw.c:110` fixes `"FO DI"` to `"FO FA"`; `device/lib/ui/font/gen_font.py:18` updates `thai_shape` to `thai_next`.)*

---

## 2. Regression, Termination, and Safety Audit of the Round 2 Fixes

### `cluster_end()` (`device/lib/ui/draw.c:203-215`)
- **Preconditions at all call sites:** `text` is NUL-terminated and `0 <= at < len <= strlen(text)` (`wrap_lines` lines 1155 & 1164; `fit_bytes` lines 1235 & 1247).
- **Progress & bounds:** `utf8_next(&p)` advances `p` by at least 1 byte (never past NUL, since `(0x00 & 0xc0) != 0x80`). If `(int)(p - text) >= len`, it returns `len > at`. Otherwise the `while` loop starts with `at < p - text < len <= strlen(text)` (`*p != '\0'`), probes `q` with `utf8_next(&q)` (so `q >= p + 1`, never past NUL), breaks if `q - text > len`, sets `p = q`, and breaks if `p - text == len`. Thus `p` strictly increases on every iteration and is bounded by `len`, guaranteeing termination in `<= len - at` iterations and `at < return_value <= len`.
- **UTF-8 integrity:** No valid UTF-8 code point is split unless the very first code point at `text + at` itself exceeds `len - at` bytes (which cannot happen on valid UTF-8 at any caller in `draw.c`, where `len` is at least a complete code-point boundary or `min(total, 159)` / `min(total, 255)`).

### `fit_bytes()` and `wrap_all()` (`device/lib/ui/draw.c:1227-1266`)
- **Binary search termination:** When `lo < hi`, `mid = (lo + hi + 1) / 2` satisfies `lo < mid <= hi <= min(len, 255)`. `cut` starts as `cluster_start(text, mid)`; if `cut <= lo`, `cluster_end(text, lo, len)` returns `cut > lo`. Hence `cut >= lo + 1` always holds. Each iteration either strictly increases `lo` (`lo = cut`), strictly decreases `hi` (`hi = cut - 1`), or executes `break`. Because `lo, hi` lie in `[0, 255]`, the loop terminates in at most 255 steps.
- **Line buffer cap & progress:** If `lo > 0`, `fits` previously verified `cut <= 255`, so `1 <= lo <= min(len, 255)`. If `lo == 0`, the fallback `cluster_end(text, 0, len < 255 ? len : 255)` returns `1 <= take <= min(len, 255)`. Note that passing `len` inside the loop (`line 1235`) while capping the `lo == 0` fallback (`line 1247`) is desirable: when a >255-byte cluster follows an earlier prefix (e.g. `"x"` + 301-byte cluster), line 0 cleanly takes `"x"` (`lo = 1`) and only splits the oversized cluster when it starts at offset 0 on the next line.
- **`wrap_all()` progress:** Since `take >= 1`, the break-scan loop `while (sp > 1 && ...)` keeps `take >= 1`, so `at = skip_breaks(text, at + take, total)` strictly advances by at least 1 byte per line, bounded by `total` and `DETAIL_LINES`. Because `len[i] <= 255` always holds, `tg_ui_detail()` (`line 1306`) never truncates or drops tail bytes.

### `wrap_lines()` (`device/lib/ui/draw.c:1148-1174`)
- On entry to the outer `while` loop (`*p != '\0'`, `lines < 3`), `total >= 1` and initial `take` lies in `[1, min(total, 159)]` on a whole UTF-8 boundary (for valid UTF-8).
- Inside `for (;;)`, either width fits (`break`), `b <= 0` triggers `take = cluster_end(p, 0, take)` (`1 <= take <= 159`) and `break`, or `1 <= b < take` sets `take = b` (strictly decreasing). Thus the inner loop always terminates with `1 <= take <= 159`, `p` advances by at least `take >= 1`, and the outer loop runs at most 3 times.

### ASCII/Latin Behavior & Atlas Regeneration
- **ASCII/Latin parity:** Differential test across 20 ASCII/Latin/multibyte-Latin strings × 11 widths (240 output lines covering `tg_ui_text_width`, `text_fit`, `wrap_lines`, `wrap_all`) showed **0 differences** between `d4b3048` and `079ddcf`, and the exact same 17 expected improvements/differences against `ccec424` noted in Round 1 (leading-space `wrap_lines` consistency and multibyte Latin `fit_bytes` / `wrap_lines` UTF-8 fixes).
- **Atlas regeneration:** Running `gen_font.py` with Pillow 13.0.0 on a temporary copy of `device/lib/ui/font/` reproduced all five committed atlases (`body.tgf`, `strong.tgf`, `small.tgf`, `title.tgf`, `mono.tgf`) **byte-for-byte identically**.

---

## 3. Assessment of Deferred Round 1 MINORs (5, 6, 8)

None of the three deferred `MINOR` items listed in `docs/tangzlol/evidence/antigravity_phase1/README.md:17` **must** block Phase 1:

1. **MINOR 5 (`SARA AM` colliding with ascenders of `ป ฝ ฟ ฬ`) — OK to leave open for Phase 1.**
   Purely cosmetic overlap on rare consonant–`ำ` pairs unlikely to appear in FPV goggles UI strings; zero impact on memory safety, line breaking, or Latin rendering. Notably, because `LEFT U+0E4D` and `U+0E32` already exist in all five `.tgf` atlases, decomposing `U+0E33` in `draw.c` later requires no atlas format or regeneration change if Phase 2 translations ever need it.
2. **MINOR 6 (`LEFT` shift from `ฬ` on `ป ฝ ฟ`; `-2` px theoretical `small.tgf` inter-line gap) — OK to leave open for Phase 1.**
   Visual inspection of `docs/tangzlol/evidence/phase1/thai_text.png`, `thai_pane.png`, and `thai_dialog.png` confirms the rendered Thai text across all five fonts and actual UI layouts is clean and legible; the `-2` px `small.tgf` worst-case only occurs if a dropped lower vowel (`ฎุ`/`ฏู`) sits directly above a raised tone mark on consecutive lines of `small` text (and `small` is used for single-line labels/details/status).
3. **MINOR 8 (`thai.test.ts` coverage gaps) — OK to leave open for Phase 1, recommended to tighten before Phase 2 / upstream merges.**
   The runtime paths not yet covered by `thai.test.ts` were independently verified in Round 1 and Round 2 fuzz/differential/Python checks, so this does not block Phase 1. However, `an ellipsis cut fits its box` (`thai.test.ts:137-140`) still checks only `<= w` (which would pass even if `text_fit()` returned `0`), and `gen_font.py`'s new `kept_latin()` validation has no automated regression test; adding assertions for those before Phase 2 or the next upstream merge is recommended.

---

## Findings

*(No `BLOCKER`, `MAJOR`, or new `MINOR` findings in `d4b3048`.)*

### NOTE

#### 1. `round1_fix_tests_windows.txt` recorded 9 skipped Thai tests, contradicting `README.md`
- **Location:** `docs/tangzlol/evidence/antigravity_phase1/round1_fix_tests_windows.txt:1-16`, `docs/tangzlol/evidence/antigravity_phase1/README.md:15`
- **Evidence:** `README.md:15` reports `` `round1_fix_tests_windows.txt`: Thai tests 9/9 ``, whereas `round1_fix_tests_windows.txt:1-16` shows all 9 tests in `thai.test.ts` were skipped (`pass 0`, `skipped 9`, `# needs a C compiler (cc); ./tg dev test runs it`) because `cc` was not on `PATH` when that file was captured. (When `cc` is on `PATH`, all 9 tests execute and pass, as verified below.)
- **Suggestion:** Re-capture `round1_fix_tests_windows.txt` with `C:\Users\thani\tools\w64devkit\bin` on `PATH` so the recorded evidence matches `README.md` and `CLAUDE.md`.

#### 2. Stale docstring in `gen_font.py:kept_latin()` and stale test count in `CLAUDE.md`
- **Location:** `device/lib/ui/font/gen_font.py:77`, `CLAUDE.md:30`
- **Evidence:**
  - `gen_font.py:77` docstring still says `as (table, data), or None`, while line 101 now returns `(table, data, line_h, ascent)`.
  - `CLAUDE.md:30` comment still says `# 8 tests` (there are now 9 tests in `thai.test.ts`).

---

## Verification Performed (All Build Outputs in `%TEMP%\tzmod_r2`, Removed Afterward)

1. **Git diff & static audit:**
   - Inspected `git log --oneline -n 5`, `git diff --stat 079ddcf d4b3048`, full diffs of `device/lib/ui/draw.c`, `device/lib/ui/font/gen_font.py`, `device/lib/ui/test/thai_driver.c`, `device/lib/ui/test/thai.test.ts`, `host/cli/src/build.ts`, `NOTICE`, and `THIRD-PARTY-NOTICES`, plus `docs/tangzlol/evidence/antigravity_phase1/*` and `docs/tangzlol/evidence/phase1/thai_{text,pane,dialog}.png`.
   - Verified `git diff 079ddcf d4b3048 -- "device/lib/ui/font/*.tgf" "device/lib/ui/font/*.ttf" "device/lib/ui/font/OFL*"` produced no unexpected font binary changes.
   - Verified `git grep -n "OFL\|ui_fonts\|device/lib/ui/font"` across the repo.
2. **Official Thai test suite (`node --test` with `C:\Users\thani\tools\w64devkit\bin` on `PATH`):**
   - Command: `$env:PATH = "C:\Users\thani\tools\w64devkit\bin;" + $env:PATH; node --test C:\Users\thani\tzmod-review\round2\repo\device\lib\ui\test\thai.test.ts`
   - Output: **9/9 passed**, 0 failed, 0 skipped (`duration_ms 2007.0316`).
3. **Standalone C compile & MAJOR #4 regression test (`%TEMP%\tzmod_r2\thai.exe`):**
   - Compiled `device/lib/ui/test/thai_driver.c` with `cc -O1 -Wall -Wextra -Werror -Wno-unused-parameter -Wno-format-truncation -std=gnu11 -DTG_HOST ... -lm`: exit code `0`, zero warnings.
   - Ran Round 1 reproducer `"cut 3 กา\ncut 3 ab"` (no trailing newline): output `'0\r\n2\r\n'`.
   - Ran bounds suite `"cut -5 ab\ncut 0 ab\ncut 2 ab\ncut 999999 ab\ncut 3 \n"`: output `'0\r\n0\r\n2\r\n2\r\n0\r\n'`.
4. **End-to-end `gen_font.py` regeneration & `kept_latin()` validation (`C:\Users\thani\.venvs\tzmod\Scripts\python.exe`, Pillow 13.0.0, on `%TEMP%\tzmod_r2\font_copy`):**
   - Regenerated all 5 `.tgf` files: `body.tgf` (62208 B), `strong.tgf` (65785 B), `small.tgf` (37932 B), `title.tgf` (149274 B), `mono.tgf` (44566 B) — all 5 **byte-identical** (`byte_identical=True`) to the committed files.
   - Verified `kept_latin()` on: missing file, 0-byte, 3-byte, non-TGF1 (`None`); 4/10/15-byte truncated headers (`SystemExit`); table past EOF (`SystemExit`); glyph bitmap past EOF (`SystemExit`); glyph offset past EOF (`SystemExit`); Thai-only atlas with 0 Latin entries (`None`); and custom header `line_h=99, ascent=77` (preserved in `build()` output header).
5. **Guarded-memory fuzz & invariant harness (`%TEMP%\tzmod_r2\fuzz_r2.exe`, compiled `-O2 -Wall -Wextra -Werror`):**
   - Every test string placed flush against both leading and trailing `VirtualAlloc(..., PAGE_NOACCESS)` guard pages; tested `joined_before`, `cluster_start`, `cluster_end`, `tg_ui_text_width`, `tg_ui_text`, `text_fit`, `fit_bytes`, `wrap_lines`, and `wrap_all` across empty string, all 255 single bytes `0x01..0xFF`, 29 hand-crafted boundary/oversized/malformed UTF-8 cases (157–161 B, 253–257 B, 301–600 B single clusters, 4-byte emoji clusters, leading vowels + ZWSP, truncated UTF-8), 2,000 random valid UTF-8 strings, and 1,000 random raw byte strings × 13 widths `{-10..1000}`.
   - Output: `FUZZ DONE: total_checks=85618 failures=0` (0 crashes, 0 OOB reads, 0 non-terminating loops, 0 UTF-8 splits on valid UTF-8, 0 dropped non-break bytes).
6. **Differential test (`%TEMP%\tzmod_r2\diff_{d4b3048,079ddcf,ccec424}.exe`):**
   - 20 ASCII/Latin/multibyte-Latin strings × 11 widths (240 output lines): **0 diffs vs `079ddcf`**, **17 diffs vs `ccec424`** (all identical to Round 1's documented leading-space and multibyte-Latin improvements).
7. **Repo cleanliness check:**
   - Removed `%TEMP%\tzmod_r2`; `git -C C:\Users\thani\tzmod-review\round2\repo status --short` returned empty output, `HEAD` unchanged at `d4b304820daaf71890beb3c4a50fcdf008a92128`.

## What Was Not Checked

- **Full repository test suite (`pnpm test`) and `pnpm typecheck`:** Not re-run locally (no `node_modules` installed in the disposable review clone and `pnpm test` has 72 known POSIX-only Windows failures); relied on direct execution of `thai.test.ts` plus static inspection of `host/cli/src/build.ts` and the committed transcripts.
- **Linux host tests (`./tg dev test` / ASan+UBSan) and on-device goggles build/rendering:** Not run per review constraints (Windows host; no Linux container, network, device, adb, or USB).
- **`gen_font.py --latin` full Latin re-render:** Not run (not part of the default workflow; only default `kept_latin` path and malformed/empty `kept_latin` fallbacks were executed).

---

**Verdict: PASS**
