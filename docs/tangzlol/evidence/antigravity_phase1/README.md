# Antigravity review — Phase 1

Reviewer: Antigravity (it names itself "Gemini 4, High"), run in the Antigravity app on the Owner's PC on a
disposable clone. Raw prompt and report per round are in `roundN/`, unedited.

| Round | Commit reviewed | Verdict | Findings |
|---|---|---|---|
| 1 | `079ddcf` | CONDITIONAL PASS | 0 BLOCKER, 4 MAJOR, 4 MINOR, NOTEs |
| 2 | `d4b3048` | **PASS** | 0 BLOCKER, 0 MAJOR, 0 MINOR, 3 NOTE (evidence file and two stale comments; corrected after) |

Round 1 MAJORs and what was done (fix commit: see git log after `d21898f`):
1. Noto OFL not shipped with the atlases — `build.ts` now stages `OFL-NotoSansThai.txt`; `THIRD-PARTY-NOTICES` already had it since `7021b2a` (the reviewer saw `079ddcf` only).
2. `fit_bytes` could return more than 255 bytes — capped; `cluster_end` no longer splits a code point (also MINOR 7).
3. `kept_latin` unchecked on a malformed atlas — now refuses with a message; keeps the atlas's own line height and ascent; an atlas with no Latin is rendered afresh.
4. Test read past the string's end — test corrected, driver clamps.
Also: `joined_before` guard at offset 0, two comments. New test: a 301-byte cluster. `round1_fix_tests_windows.txt` (captured again after round 2: the first capture ran without `cc` on PATH and showed 9 skipped, as round 2 NOTE 1 says): Thai tests 9/9; full suite 883 tests, 445 pass, the same 72 Windows-only failures as upstream.

Left open, by decision (MINOR): 5 SARA AM touches the ascender of ป ฝ ฟ ฬ (rare pairs); 6 marks on ป ฝ ฟ sit a few pixels further left than needed, and 2 px of possible touch between lines in the small font; 8 further test gaps.
