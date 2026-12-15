# Antigravity review — Phase 2

Reviewer: Antigravity (it names itself "Gemini 4 Neon, High"), run in the Antigravity app on the Owner's PC on a
disposable clone. Raw prompt and report per round are in `roundN/`, unedited.

| Round | Commit reviewed | Verdict | Findings |
|---|---|---|---|
| 1 | `e40b530` | CONDITIONAL PASS | 0 BLOCKER, 2 MAJOR, 7 MINOR, 4 NOTE |
| 2 | `9d104e4` | CONDITIONAL PASS | 0 BLOCKER, 1 MAJOR (new), 1 MINOR, 2 NOTE; round 1's all resolved but MINOR 7 partly |
| 3 | `622bb82` | **PASS** | 0 BLOCKER, 0 MAJOR, 0 MINOR, 1 NOTE (3 px between the rail's divider and the first tab's focus ring; no overlap) |

Round 1, what was done:
- MAJOR 1 (language needed a full UI restart): `"live": true`.
- MAJOR 2 (texts translated that are not the console's own): log and alert rows and a log line's detail stay as
  written; a switch's and the apply bar's value are not looked up; a reading's value only when it is one of the
  console's own words (`tr_reading`), so a network called "Home" stays "Home". "Range", "Video", "%d found" keep
  their meaning from Analog FPV: noted at the head of `th.txt`.
- MINOR 1 live lines over two; 2 the hint and the default "Cancel" reach ui_state translated; 3 trailing spaces
  kept, an entry that changes nothing is no match; 4 a capped line that ends at a break is kept; 5 wording
  ("on air" is receiving, failures say so) and eight missing entries; 6 no copy back into `m[32]`; 7 screen-level
  tests through the driver's `state` commands, the capped-line test, CR stripped. NOTE 1 zero-width spaces written
  as escapes.
- Left open: the Mods list's preview line ("Bandwidth 20 MHz · Antennas All four") stays English, as the report
  itself advises; `lang_load` is still not driven by a test (it needs tgc on the goggles side).
- Since round 1 also: the rail's name (commit `b243d96`, Owner's wording), not yet reviewed.

Round 2, what was done:
- MAJOR 1 (the rail's mark, moved and shrunk for the fork's name, fails upstream's Linux-only pixel test
  `device/core/settings/test/settings.test.ts` "the rail's mark is the SVG's"): the mark is back where upstream
  draws it (`bx, by + 1`, 34 px) and the test is untouched; the name is laid out around it. The test itself is
  NOT RUN here (Linux only); its five sample points were read from a host render of the same rail and satisfy
  its conditions.
- MINOR 1: a test of `TG_UI_LANG` (th, en, empty, unset). NOTE 1: a capped line that ends before a zero-width
  space is kept. NOTE 2: "Not started" says it failed; the phase 2 README no longer lists the logo.

Round 3: PASS. Not checked by the reviewer: the Linux-only tests, the NDK build, the goggles.
