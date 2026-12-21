# Antigravity Review — Phase 16 Round 4: Tangzlol-FPV Mod (`988be8fc`)

Independent read-only review of `repo/` at `988be8fc6aef0991b0ecf5837f6d036e7cfc9f7d` (parent `de44997b`, branch `tz/port-0.7.0`), `changes_de44997b_to_988be8fc.diff`, and `pane_038_rail.png`. No repository files were modified (`git status -s` clean before and after).

## Checks Executed vs NOT RUN

- **Executed (read-only on repo; outputs written only to conversation scratch folder)**:
  - Verified `HEAD` (`988be8fc`), `git show --stat 988be8fc` (`device/lib/ui/draw.c` +6/-1, `device/lib/ui/test/fork_version.test.ts` +15), `git show --stat de44997b` (only 6 files under `docs/tangzlol/evidence/antigravity_phase16/`), and `git diff de44997b..988be8fc` matches `changes_de44997b_to_988be8fc.diff`.
  - Read `device/lib/ui/draw.c` (lines 1–650, 690–735, 1200–1330), `device/lib/ui/lang_th.h` (lines 1–257), `device/lib/ui/test/thai_driver.c` (lines 1–275), `device/lib/ui/test/lang.test.ts` (lines 1–148), `device/lib/ui/test/thai.test.ts` (lines 1–150), `device/lib/ui/test/fork_version.test.ts` (lines 1–15), `device/core/settings/test/settings.test.ts` (lines 920–980), `mods/analog/mod.json` (version `"0.3.8"`), `package.json`, `CLAUDE.md`, `docs/tangzlol/DEPLOY.md`, `host/web/build-tangzlol.sh`, `host/web/build-tangzlol-test.sh`, `host/web/wrangler.tangzlol.jsonc`, `host/web/src/routes/+layout.svelte` (lines 90–130), `host/web/src/routes/+page.svelte` (lines 80–120), `host/web/src/routes/about/+page.svelte` (lines 15–60), and `docs/tangzlol/evidence/antigravity_phase16/round3/antigravity_p16r3_report.md`.
  - Inspected `pane_038_rail.png` visually.
  - Searched the repository (`git grep`) for `"mod Tangzlol_FPV thai"`, `"mod Tangzlol"`, `"Tangzlol_FPV"`, `"TinkerGlass"`, `TZ_FORK_VERSION`, `FORK_LONG`, `FORK_SHORT`, `pane_draw`, and `draw.c`.
  - Compiled `device/lib/ui/test/thai_driver.c` (w64devkit `cc`, `-O1 -Wall -Wextra -Werror -Wno-unused-parameter -Wno-format-truncation -std=gnu11 -DTG_HOST`) into scratch: exit 0. Also tested `-Wshadow`: zero warnings in `draw.c` (only a pre-existing shadowed `n` in `thai_driver.c:199`).
  - Ran all three UI test files via Node `v24.20.0` (`node --test --test-force-exit --import=.../host/leftovers.ts ...`): **23/23 pass, 0 fail, 0 skipped** (exit 0).
  - Measured `TG_FONT_SMALL` widths, `small.tgf` glyph coverage for `[A-Za-z0-9._+-]`, `tr()` outputs in `lang th` / `lang en`, `thai_next()` shaping, and exact pixel bounding boxes on rendered `pane_en.ppm` and `pane_th.ppm` in scratch.
  - Tested the `FORK_SHORT` and `text_fit` truncation paths by compiling scratch copies of `draw.c` with `TZ_FORK_VERSION` set to `"0.3.10"`, `"0.3.6-1"`, and `"0.3.8-beta.1"`.
- **NOT RUN**:
  - `./tg dev build` (not re-run; developer's Windows exit 0 with only the code-size budget warning is noted, not independently verified).
  - `tsc --noEmit` / `pnpm typecheck` (`node_modules/` is absent in the review copy; nothing installed per read-only scope).
  - Full `pnpm test` and `device/core/settings/test/settings.test.ts` (requires Linux and `node_modules`).
  - Linux C tests.
  - Any runtime or visual test on DJI Goggles 3 hardware.

---

## 1. Change Check

### Correctness (`device/lib/ui/draw.c:699-700, 1302-1308`)
- **Two static strings (`draw.c:1304`)**: `static const char FORK_LONG[] = "mod Tangzlol_FPV " TZ_FORK_VERSION, FORK_SHORT[] = "Tangzlol_FPV " TZ_FORK_VERSION;`. In C11, `static const char` applies to both declarators; both are null-terminated arrays with static storage duration formed by compile-time string literal concatenation. No dangling pointer or mutability issue.
- **Pointer named `FORK` (`draw.c:1305`)**: `const char *FORK` cleanly replaces the former `static const char FORK[]` array at the same local scope with no macro collision and no `-Wshadow` issue in `draw.c`.
- **Widths, centring, `text_fit` (`draw.c:1305-1307`)**:
  - `rail.w` is `RAIL_W` (`300`, `draw.c:702`), so `rail.w - 20 == 280`.
  - `"mod Tangzlol_FPV thai 0.3.8"` = `324 px` (matches commit message); old `"mod Tangzlol_FPV thai"` = `259 px`.
  - Verified host measurements in `TG_FONT_SMALL` (font 2):
    - `"mod Tangzlol_FPV 0.3.8"` = **274 px** (`<= 280`, matches developer's claim); `"Tangzlol_FPV 0.3.8"` = `216 px`.
    - `"mod Tangzlol_FPV 0.3.9"` = `274 px` (fits `FORK_LONG`).
    - `"mod Tangzlol_FPV 0.3.10"` = `285 px` -> selects `FORK_SHORT` `"Tangzlol_FPV 0.3.10"` (`227 px`, rendered `rel x = 36..261`, `outside_280 = []`).
    - `"mod Tangzlol_FPV 0.3.6-1"` = `294 px` -> selects `FORK_SHORT` `"Tangzlol_FPV 0.3.6-1"` (`236 px`, rendered `rel x = 32..265`, `outside_280 = []`).
    - `"mod Tangzlol_FPV 0.3.8-beta.1"` = `350 px` -> selects `FORK_SHORT` (`292 px > 280`) -> `text_fit` truncates cleanly with `…` (`18 px`) to **273 px** (rendered `rel x = 10..281`, `outside_280 = []`).
  - Boundary at `fw == 280`: `fw < rail.w - 20 ? rail.x + (rail.w - fw) / 2 : rail.x + 10` yields `rail.x + 10` on both branches.
  - Pixel verification on `pane_en.ppm` and `pane_th.ppm` (`rail.x = 26, rail.y = 26, rail.w = 300`):
    - Drawn at `rail.x + 13`, `by + 34` (`rail.y + 52`); ink spans `rel x = 14..285`, `rel y = 60..81` (1971 px).
    - Exact 13 px margin to both rail inner edges (`x = 1` and `x = 298`); `0` pixels in `rel x = 1..9` or `290..298`.
    - `0` pixels in `rel y = 53..59` (`7 px` below `brand_mark` at `y = 19..52`, `12 px` below `"TinkerGlass"` at `y = 24..47`) and `4 px` blank above the divider at `rel y = 86` (`x = 22..277`).
    - Matches `pane_038_rail.png` visually (crisp, centred, legible).
  - Glyph coverage: `small.tgf` has **0 missing glyphs** for `"mod Tangzlol_FPV 0.3.8"`, `"Tangzlol_FPV 0.3.8"`, and the entire `mod.json` version charset `^[A-Za-z0-9._+-]{1,63}$` (`host/core/src/gen/validators.js:4`).
- **Translation layer & shaping**:
  - `pane_draw()` is static and called only from `tg_ui_pane()` (`draw.c:1264`), which enters `tr_enter()` (`g_tr_depth == 1`, `draw.c:1226-1265`). Inside `tg_ui_text_width()` (`draw.c:514`) and `tg_ui_text()` (`draw.c:525`), `tr()` is skipped whenever `g_tr_depth != 0`.
  - Even if `tr()` were called directly (`g_tr_depth == 0`), no entry in `LANG_TH` (`device/lib/ui/lang_th.h:5-234`) or `LANG_TH_HOLES` (`device/lib/ui/lang_th.h:236-257`) matches `"mod Tangzlol_FPV ..."` or `"Tangzlol_FPV ..."` (the only `%s` pattern is `"%s  %s › %s"`). Verified via `thai_driver.exe` in `lang th`: unchanged output, unchanged `thai_next()` code points (pure ASCII), and **0 pixel diffs** between `pane_en.ppm` and `pane_th.ppm` across the entire rail header (`300 × 90`).
  - `mod.json`'s version schema (`^[A-Za-z0-9._+-]{1,63}$`) forbids spaces and `" · "`, so even direct `tr()` calls cannot split a valid version on `" · "`.
- **Stale references to `"mod Tangzlol_FPV thai"`**:
  - **Code, tests, `lang/th.txt`, `lang_th.h`, `mods/`, `host/web/`**: **0 occurrences.** On the web, `host/web/src/routes/+layout.svelte:108` reads `TinkerGlass <small>mod Tangzlol_FPV</small>` (never included `"thai"`).
  - **Docs**: Only `CLAUDE.md:15` (Phase 2 historical status table row) and historical evidence files under `docs/tangzlol/evidence/antigravity_phase2/` and `docs/tangzlol/evidence/phase3/README.md:29` (which should remain untouched as historical records).
- **Test (`device/lib/ui/test/fork_version.test.ts:1-15`)**: Correctly asserts `TZ_FORK_VERSION` matches `mods/analog/mod.json:6` (`"0.3.8"`) and checks `/"mod Tangzlol_FPV " TZ_FORK_VERSION/`. Passes under Node 24.

---

## 2. Credit Check

- `device/lib/ui/draw.c:1300-1301` is unchanged: `brand_mark(ui, bx, by + 1, 34)` (`rel x = 22..74, y = 19..52`) and `tg_ui_text(ui, TG_FONT_STRONG, bx + 64, by - 2, "TinkerGlass", C_TEXT)` (`rel x = 86..277, y = 24..47`) stay at upstream's exact coordinates and size.
- The divider at `rail.y + 86` (`draw.c:1308`) and tabs starting at `rail.y + 92` (`draw.c:1310`) are unchanged.
- Hardcoded pixel assertions in `device/core/settings/test/settings.test.ts:936-946` check only `brand_mark`, so nothing in this commit conflicts with them (test itself NOT RUN on Windows).
- Note: `"mod Tangzlol_FPV 0.3.8"` keeps the fork attribution right under `"TinkerGlass"`; only `"thai"` was replaced by the version number to fit `280 px`.

---

## 3. Redeploying the 0.3.8 Test Page

- **Nothing in `988be8fc` stops redeploying the `0.3.8` test page.**
- Preconditions required by `host/web/build-tangzlol-test.sh:18-22` and `host/web/build-tangzlol.sh:15-16`:
  1. Push `988be8fc` to the public remote before running `build-tangzlol-test.sh` (line 22 enforces `git branch -r --contains "$HEAD"` for the AGPL §13 source link).
  2. Clean working tree and `VITE_TZ_REPO` set.
  3. `build-tangzlol.sh:23,29` runs `./tg web --build --with-mods` from `HEAD`, so the updated `draw.c` will be built into `tinkerglass.zip` for both Thai and English editions of `/TinkerGlassModTangzlolFPV/test/0.3.8/`.
- For the **live site**, Phase 16 Round 3's gates remain unchanged (goggles hardware/flight test and Linux C tests).

---

## 4. Findings

**Counts: 0 BLOCKER, 0 MAJOR, 0 MINOR, 5 NOTE.**

1. **[NOTE] `FORK_LONG` extends 8 px past each end of the divider**
   - **Location**: `device/lib/ui/draw.c:1307-1308`
   - **Detail**: `"mod Tangzlol_FPV 0.3.8"` (`274 px`, ink `rel x = 14..285`) is wider than the `256 px` divider below it (`rel x = 22..277`), overhanging by `8 px` per side. It remains well inside the `280 px` box (`10..289`) and `13 px` inside both rail inner edges (`1` and `298`), with no clipping or overlap (visible in `pane_038_rail.png`).
   - **Fix**: None required. If wider horizontal padding is ever wanted, either widen the divider or switch the threshold from `rail.w - 20` (`280`) to `rail.w - 44` (`256`).

2. **[NOTE] `fork_version.test.ts` does not assert `FORK_SHORT` or that `FORK_LONG` fits**
   - **Location**: `device/lib/ui/test/fork_version.test.ts:14`
   - **Detail**: The regex checks `"mod Tangzlol_FPV " TZ_FORK_VERSION` and `TZ_FORK_VERSION == mod.version`, but does not check `"Tangzlol_FPV " TZ_FORK_VERSION` or the rendered width. Safe today (verified in scratch for `0.3.8`, `0.3.10`, `0.3.6-1`, `0.3.8-beta.1`).
   - **Fix**: Optional: add an assertion for `FORK_SHORT` and/or a `thai_driver` width check when next touching the test.

3. **[NOTE] Double `tg_ui_text_width` call and ALL_CAPS pointer name `FORK`**
   - **Location**: `device/lib/ui/draw.c:1305-1306`
   - **Detail**: When `FORK_LONG` fits, `tg_ui_text_width(ui, TG_FONT_SMALL, FORK_LONG)` is called twice (negligible cost on a pane redraw). `const char *FORK` keeps the previous ALL_CAPS array identifier as a local pointer; valid C11, no shadowing or macro collision.
   - **Fix**: None required (optional: cache `int fw = tg_ui_text_width(ui, TG_FONT_SMALL, FORK_LONG);` and only re-measure `FORK_SHORT` when `fw > rail.w - 20`).

4. **[NOTE] `TZ_FORK_VERSION` mirrors `mods/analog/mod.json`, not `package.json`**
   - **Location**: `device/lib/ui/draw.c:699-700`, `mods/analog/mod.json:6`, `package.json:4`
   - **Detail**: The console rail belongs to `device/lib/ui`, yet displays `0.3.8` (the analog mod's version) while the root `package.json` is `0.5.0`. Intentional per Owner request and guarded by `fork_version.test.ts`.
   - **Fix**: None required; if a future core-only release ships without bumping `mods/analog/mod.json` (or another mod becomes the main version), revisit whether the rail should stay tied to `mods/analog/mod.json`.

5. **[NOTE] Historical Phase 2 row in `CLAUDE.md` still quotes the old rail text**
   - **Location**: `CLAUDE.md:15`
   - **Detail**: Phase 2's table row reads `แถบซ้ายแสดง "TinkerGlass / mod Tangzlol_FPV thai"`. Accurate as a Phase 2 record (and evidence files under `docs/tangzlol/evidence/` should stay untouched), but slightly stale relative to `988be8fc`.
   - **Fix**: Optional: add a brief parenthetical note in `CLAUDE.md:15` that `988be8fc` changed the rail's second line to `"mod Tangzlol_FPV <version>"`.

---

## 5. Verdict

Nothing in `988be8fc` blocks redeploying the `0.3.8` test page (once pushed to the public remote as required by `host/web/build-tangzlol-test.sh:22`). Overall verdict is `CONDITIONAL PASS` only because `./tg dev build`, `tsc --noEmit`, Linux C / `settings.test.ts` tests, and on-goggles verification were NOT RUN in this review (and live-site deployment remains gated by Round 3's hardware and Linux C test requirements).

CONDITIONAL PASS
