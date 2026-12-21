# Antigravity Review — Phase 16 Round 6: Tangzlol-FPV Mod 0.3.8 (`22fd9f48`)

Independent read-only review of `repo/` at `22fd9f48769e4d48ea5aeba6af2fc9fd843c2aca` (`22fd9f48`), `changes_238faa9b_to_22fd9f48.diff`, and `docs/tangzlol/evidence/antigravity_phase16/round5/linux_ci_2026-12-21.md`. No repository files were modified (`git status --short` clean), nothing was installed, and no adb/USB/push/deploy commands were run.

## Checks Executed vs NOT RUN / REPORTED

- **Executed (read-only)**:
  - Verified `git rev-parse HEAD` (`22fd9f48769e4d48ea5aeba6af2fc9fd843c2aca`), `git status --short` (clean), and `git diff --stat dfcda6a0..22fd9f48` (6 files, +283/-2: Round 5 evidence docs + `linux_ci_2026-12-21.md`, `mods/analog/README.md` 1 line, `mods/analog/test/channels.test.ts` +4/-1 — zero production/device/web code changes since Round 5's `dfcda6a0`).
  - Read `changes_238faa9b_to_22fd9f48.diff`, `docs/tangzlol/evidence/antigravity_phase16/round5/linux_ci_2026-12-21.md`, `mods/analog/channels.c` (lines 1-780), `mods/analog/bands.h`, `mods/analog/test/channels.test.ts` (full), `mods/analog/test/draw_log.c` (full), `device/lib/ui/draw.c` (lines 1-1600), `device/lib/ui/lang_th.h` (full), `device/lib/ui/lang/th.txt` (full), `device/lib/ui/test/lang.test.ts` (full), `device/lib/ui/font/gen_font.py` (full), `host/web/test/lang-overlay.test.ts` (full), `host/dev/Dockerfile` (full), `host/cli/src/devtest.ts` (full), `host/testing.ts` (full), `.github/workflows/ci.yml` (full), and Round 5's report.
  - Checked `TG_UI_LANG` references across the entire repo, `git` invocations across tests, and `POP_W`/`POP_H` consistency between `device/lib/ui/ui_internal.h` and `mods/analog/channels.c`.
  - Parsed the committed `.tgf` font atlases (`body.tgf`, `strong.tgf`, `small.tgf`, `title.tgf`, `mono.tgf`) directly with Node `v24.20.0` using `draw.c`'s exact `thai_next()` / `g.adv` accumulation, measured every string in `draw_spectrum_content()` for both English and Thai, swept all 63 tunable channels in `bands.h` at `-100 dB`, and compared `HEAD` `.tgf` advances against pre-Thai upstream `079ddcf1^` (`advDiffs: []` across all 5 fonts).
- **REPORTED (not independently verified)**:
  - GitHub Actions runs `50812044395` (on `238faa9b`) and `50813488333` (on `5175254e`) on `hyiplistchecker-gif/Tangzlol-FPV-Mod-analog`: raw run logs could not be retrieved over the web in this environment (no results returned for those run IDs; no authenticated API/CLI used). All CI counts below are **REPORTED** from `linux_ci_2026-12-21.md`:
    - Run `50812044395` on `238faa9b`: native `build` 1100 tests, 1088 pass, 11 skipped, 1 fail (`channels.test.ts` Live Spectrum layout: `expected cleanest O8 · 5600 MHz (-100 dB)`); `container-tests` 1098 tests, 1083 pass, 13 skipped, 2 fail (`channels.test.ts` + `lang-overlay.test.ts` `spawnSync git ENOENT`).
    - Run `50813488333` on `5175254e`: native `build` succeeded — 1100 tests, 1089 pass, 11 skipped, 0 fail (including Live Spectrum layout, `dclock`, `gfsk`), plus typecheck, `tg dev build --experimental`, core-only bundle, generated headers, `svelte-check`, static site build, and built-site test (4/4); `container-tests` 1098 tests, 1084 pass, 13 skipped, 1 fail (`lang-overlay.test.ts`, no git in image).
    - Skipped everywhere (qemu not on runner): NEON and ARM-assembly comparisons under qemu.
- **NOT RUN**:
  - Linux C tests / `channels.test.ts` / `dclock` / `gfsk` (Windows host; no `cc`, `gcc`, or `clang` installed).
  - `pnpm typecheck`, `host/web` tests, `site.test.ts`, `./tg web --build` (`node_modules/` absent in `repo/`).
  - Any hardware / goggles / live-site test.

---

## 1. Developer's Explanation of the First Failure & Goggles Layout Check

**The developer's explanation is factually wrong about Thai causing the failure — though the fallback mechanism in `channels.c` is real, and there is no card-2 layout bug on the goggles in either Thai or English.**

- **The test did NOT run in Thai**:
  - `mods/analog/test/channels.test.ts:82` compiles with `-DTG_HOST`.
  - Neither `channels.test.ts:621-629` nor `.github/workflows/ci.yml` sets `TG_UI_LANG`.
  - `device/lib/ui/draw.c:70-79` defaults `#ifdef TG_HOST` to `g_lang = 0` (**English**), so `tr()` returns the original English string unchanged (`draw.c:179`).
  - Also note `mods/analog/test/draw_log.c:63-72`: `__wrap_tg_ui_text()` logs the caller's raw English string `s`, not the translated buffer inside `__real_tg_ui_text()`, alongside `w = __real_tg_ui_text(...)` (the rendered width). So even under `TG_UI_LANG=th`, `draw.log` would still contain the text `"Cleanest"` (with `w = 96`).
- **Exact `.tgf` pixel math proves English — NOT Thai — drops `" MHz"`, by 1 pixel on `O8`**:
  - Card geometry (`mods/analog/channels.c:294-303,505-506,531-539`; matches `device/lib/ui/ui_internal.h:25-26`): `PW = 864`, `w1 = 350`, `gap = 14`, `w2 = 500`, `cl_w = clw + 40`, `bx = x2 + cl_w + 14`, `bmax = 500 - 12 - (cl_w + 14)`.
  - **English (`g_lang = 0`, what CI actually ran)**:
    - `"Cleanest"` in `body.tgf`: `22+8+18+18+19+18+16+11 = 130 px` -> `cl_w = 170`, `bx_rel = 184`, `bmax = 304 px`.
    - **All (`O8`, `5600 MHz`, `-100 dB`)**: `ch_w` (`"O8"`, `strong.tgf`) = `26+21 = 47 px`; `" · 5600 MHz (-100 dB)"` (`small.tgf`) = `258 px`. Total = **`305 px > 304 px`** (over by **1 px**!). `channels.c:545-546` therefore intentionally draws `" · 5600 (-100 dB)"` (`200 px`; total `247 px`, leaving `61 px` before `card2.x + card2.w - 8`).
    - **Common (`A8`, `5725 MHz`, `-100 dB`)**: `ch_w` (`"A8"`, `strong.tgf`) = `23+21 = 44 px`; `" · 5725 MHz (-100 dB)"` (`small.tgf`) = `250 px`. Total = **`294 px <= 304 px`**, so English keeps `" MHz"` (`14 px` before `card2.x + card2.w - 8`).
    - Sweeping all 63 tunable channels in `mods/analog/bands.h` at `-100 dB`, **`O8` (`5600 MHz`) is the only channel** where English drops `" MHz"` (`O8` at `-99 dB` is `293 px <= 304 px`).
  - **Thai (`g_lang = 1`, default on goggles)**:
    - `"ว่างที่สุด"` (`device/lib/ui/lang_th.h:44`) in `body.tgf`: `15+0+12+16+18+0+0+17+0+18 = 96 px` (**34 px narrower** than English!) -> `cl_w = 136`, `bx_rel = 150`, `bmax = 338 px`.
    - **All (`O8`, `5600`, `-100 dB`)**: `305 px <= 338 px` -> keeps `" MHz"` with **`37 px`** to spare before `card2.x + card2.w - 8`.
    - **Common (`A8`, `5725`, `-100 dB`)**: `294 px <= 338 px` -> keeps `" MHz"` with **`48 px`** to spare.
    - All 63 tunable channels keep `" MHz"` in Thai.
  - **Not caused by this fork's font changes**: comparing `HEAD:device/lib/ui/font/*.tgf` against pre-Thai `079ddcf1^:device/lib/ui/font/*.tgf` shows `advDiffs: []` and identical `line_h`/`ascent` across all 5 fonts (`gen_font.py:19-20,76-101` preserves upstream Latin glyphs verbatim), and `079ddcf1^:device/lib/ui/draw.c` uses the same `g.adv` summation. Upstream's own `channels.c` constants + Atkinson Hyperlegible atlases already produce `305 > 304` on `O8` at `-100 dB` in English.
- **Other Live Spectrum regions on goggles (English vs Thai, measured from `.tgf`)**:
  - **Chart header (`channels.c:560-572`)**: Thai legend (`214 + 106 = 320 px`) is 43 px narrower than English (`257 + 106 = 363 px`), giving `sub_max = 492 px` vs `449 px` (`sub All = 383 px`, `sub Common = 387 px`). Plenty of room in both.
  - **Selected channel strip (`channels.c:707-734`)**: Thai `sig` is `326 px` (`2 px` wider than EN `324 px`), but Thai pill tags (`"มีภาพ"` `53 px`, `"ว่างที่สุด"` `73 px`) are narrower than English (`"Video"` `65 px`, `"Cleanest"` `99 px`), leaving gaps to `sig` of `85 / 88 / 70 px` (TH) vs `75 / 64 / 46 px` (EN) for `R6` / `O8` / `A8`. Both use the full band name.
  - **Card 1 (`channels.c:511-527`)**: `Live Spectrum`/`#120` gap `17 px` (both EN/TH); `Starting…`/`Waiting...` gap `44 px` (EN) / `73 px` (TH); `Stopped`/`BACK to stop` gap `14 px` (EN) / `36 px` (TH). **Pre-existing upstream English-only bug found**: in `SPEC_STATE_FAILED`, `"Sweep error"` (`180 px`, ends at `PX + 229`) overlaps `"BACK to stop"` (`150 px`, starts at `PX + 188`) by **41 px** in English, while Thai (`"ผิดพลาด"` `105 px` vs `"BACK เพื่อหยุด"` `150 px`) has a **`+34 px` gap** (see Finding 3).
  - **Card 2 empty states (`channels.c:549-550`)**: `"Scanning..."` (`161` EN / `154` TH) and `"Unavailable"` (`173` EN / `80` TH) both fit comfortably (`bmax = 304` EN / `338` TH).
- **Is accepting the shorter form fair?** Yes in substance — it does not hide a layout defect on the goggles in either language. `channels.c:545-546` intentionally drops `" MHz"` so the detail stays inside `card2`, and Thai does not even trigger that drop. Only the comment/commit explanation is wrong (Finding 1).

---

## 2. Does the Changed Test Still Check Everything It Checked Before?

- **For whichever form is drawn: Yes.** All assertions in `mods/analog/test/channels.test.ts:549-556` (and sections 1, 3, and 4 at lines 533-539, 558-585) remain completely unchanged:
  - `cleanChip` and `cleanLbl` exist, and `cleanLbl` stays inside `cleanChip` with `>= 4 px` padding on each side.
  - `cleanCh` and `cleanRest` exist inside `card2`.
  - `cleanCh.x >= cleanChip.x + cleanChip.w + 6`.
  - `cleanRest.x >= cleanCh.x + cleanCh.w`.
  - `cleanRest.x + cleanRest.w <= card2.x + card2.w - 8`.
- `expected.cleanRest.replace(" MHz", "")` (`channels.test.ts:547`) produces `" · 5600 (-100 dB)"` and `" · 5725 (-100 dB)"`, matching `channels.c:546` (`" · %u (%d dB)"`) verbatim.
- **What was relaxed**: the test no longer enforces that `" MHz"` must appear when it *would* fit (e.g., `Common` / `A8`, where `294 <= 304` in English, or in Thai where `305 <= 338`). Also, the comment at line 541 (`with "MHz"`) and the failure message at line 552 (`expected cleanest ${expected.cleanCh}${expected.cleanRest}`) are now slightly stale.

---

## 3. Container-Only Failure (`host/web/test/lang-overlay.test.ts`)

**No, it should not block the live site.**

- `host/web/test/lang-overlay.test.ts:11` calls `execFileSync("git", ["ls-files", "host/web/src", "mods"], { cwd: repo, encoding: "utf8" })`.
- `host/dev/Dockerfile:6-9` installs only `gcc` and `libc6-dev` (no `git`).
- **Additional detail missed by the developer's summary**: `host/cli/src/devtest.ts:64` explicitly copies the repo into `/work` with `tar --exclude=./node_modules --exclude=./out --exclude=./.git -cf - . | tar -xf - -C /work`. So even adding `git` to `host/dev/Dockerfile` alone would still leave `lang-overlay.test.ts` failing with no `.git` repository.
- This is purely a container test-harness defect (it passed in the native Linux job per `linux_ci_2026-12-21.md:24` — REPORTED — and passed 3/3 in Round 5 on Windows). It does not affect the shipped site or device bundle.

---

## 4. Linux Gate Status & Live-Deploy Readiness (`22fd9f48`)

- **Is the Linux gate lifted?** **Yes, on the substance of REPORTED CI run `50813488333`**, with the single caveat that I could not independently fetch the raw GitHub Actions logs in this environment (so verify run `50813488333` green directly if not already confirmed by the Owner). `22fd9f48` differs from `5175254e` only by adding `linux_ci_2026-12-21.md`, and differs from Round 5's `dfcda6a0` only by evidence docs, 1 README line, and the 4-line test edit in `channels.test.ts` — zero production code changes.
- **What, if anything, still blocks deploying 0.3.8 to the live site from `22fd9f48`?**
  - **No code or test blocker remains.** Neither the `channels.test.ts` comment inaccuracy, the container-only `lang-overlay.test.ts` failure, the pre-existing English-only `Sweep error` overlap, nor the Round 5 footer hyphen blocks deploying 0.3.8.
  - **Operational / Owner-confirmation items before running the live deploy**:
    1. Confirm raw GitHub Actions run `50813488333` passed (since this review could only read the developer's summary, marked `REPORTED`).
    2. Push `22fd9f48` to `tangzlol/main` (not `main` or `v*` tags) before running `host/web/build-tangzlol.sh` so the AGPL §13 source link matches the deployed commit (carried from Round 5 Finding 7; `build-tangzlol.sh` does not enforce this check itself).
    3. Keep the existing live-site disclosures (`(รุ่นทดสอบ)` / `(test version)`, single 2026-12-21 NTSC flight, `dclock` held-reset/set-date untested on goggles, PAL untested).
  - **Note on skipped CI tests**: qemu NEON and ARM-assembly comparisons (11 skipped native / 13 container — REPORTED) remain unrun in CI due to missing `qemu` on `ubuntu-latest`; these were not part of Round 4/5's Linux C gate.

---

## 5. Findings

**Counts: 0 BLOCKER, 0 MAJOR, 4 MINOR, 2 NOTE.**

1. **[MINOR] Inaccurate Thai-cause explanation in `channels.test.ts` (and commit `5175254e`), plus relaxed `"MHz"` assertion on `Common`**
   - **Location**: `mods/analog/test/channels.test.ts:541,545-548,552` (and commit `5175254e` message)
   - **Detail**: The comment claims the chip is sized for its Thai label and triggers the `" MHz"` fallback. In reality, `channels.test.ts` builds with `-DTG_HOST` without `TG_UI_LANG`, so `draw.c:73-74` runs English (`"Cleanest"` = `130 px`, `bmax = 304 px`), where `O8 5600` (`47 + 258 = 305 px`) overflows `bmax` by **1 px**. Thai `"ว่างที่สุด"` is `96 px` (`bmax = 338 px`) and never drops `" MHz"` on any channel in `bands.h`. Also, allowing either form for both cases relaxes `Common` (`A8`, `294 <= 304`), and lines 541/552 still mention `"MHz"` / `${expected.cleanRest}`.
   - **Fix**: Update the comment at lines 541/545-546 (and line 552's message) to state the real cause (English `O8` at `-100 dB` is `305 > 304 px` by 1 px, so `channels.c:545-546` drops `" MHz"`). Optionally require the full `"MHz"` form for `Common` (or per-case `allowShort`) and add a `TG_UI_LANG=th` pass so Thai layout is directly exercised.

2. **[MINOR] `lang-overlay.test.ts` fails in `--container` (no `git` and no `.git`)**
   - **Location**: `host/web/test/lang-overlay.test.ts:11`, `host/dev/Dockerfile:6-9`, `host/cli/src/devtest.ts:64`
   - **Detail**: `lang-overlay.test.ts` invokes `git ls-files`, which fails in the container both because `host/dev/Dockerfile` omits `git` and because `host/cli/src/devtest.ts:64` excludes `./.git` from the tar copy into `/work`. Does not affect the live site.
   - **Fix**: Replace `git ls-files` in `host/web/test/lang-overlay.test.ts:11` with filesystem traversal under `host/web/src` and `mods` (matching the `/^(host\/web\/src|mods\/[^/]+\/web)\/.*\.(svelte|ts)$/` filter) so the test runs in the container too — or skip when `git`/`.git` is unavailable, matching `host/cli/test/build.test.ts:48`.

3. **[MINOR] Pre-existing English-only text overlap in Live Spectrum `SPEC_STATE_FAILED` header**
   - **Location**: `mods/analog/channels.c:513,516,524,527`
   - **Detail**: In `SPEC_STATE_FAILED` on English UI (`g_lang = 0`), `"Sweep error"` (`180 px`, ends at `PX + 229`) overlaps `"BACK to stop"` (`150 px`, starts at `PX + 188`) by **41 px**. Thai (`"ผิดพลาด"` `105 px` ending at `PX + 154` vs `"BACK เพื่อหยุด"` `150 px` starting at `PX + 188`) has a **`+34 px` gap** and does not overlap. Pre-existing from upstream (`887eb125`), outside `238faa9b..22fd9f48`, and not exercised by `channels.test.ts`.
   - **Fix**: In a follow-up, shorten `"Sweep error"` (e.g. `"Error"`), widen `w1`, or truncate/check width against `sw_x` in `channels.c:516-527`.

4. **[MINOR] Footer `toolya` attribution still uses ASCII hyphen (carried from Round 5 MINOR 2)**
   - **Location**: `host/web/src/routes/+layout.svelte:164`, `host/web/lang/en.json:813`
   - **Detail**: Renders `toolya - https://toolya.dev` instead of `"toolya — https://toolya.dev"` (`NOTICE:21`). Commit `238faa9b` notes the Owner chose to leave this as is.
   - **Fix**: Optional — replace `-` with `—` if desired later.

5. **[NOTE] CI run counts are REPORTED, and `22fd9f48` adds evidence after `5175254e`**
   - **Location**: `docs/tangzlol/evidence/antigravity_phase16/round5/linux_ci_2026-12-21.md:1-19`
   - **Detail**: Raw logs for GitHub Actions runs `50812044395` and `50813488333` could not be read in this environment, so test/build counts are marked `REPORTED`. `22fd9f48` adds only that markdown file on top of `5175254e`. Also note `linux_ci_2026-12-21.md:24` mentions only "no git in the image" and omits `devtest.ts:64`'s `--exclude=./.git`.
   - **Fix**: Optionally verify run `50813488333` directly and save/link raw logs in the evidence folder if stronger archival proof is wanted.

6. **[NOTE] `channels.c` English `O8` overflow and `draw_log.c` caller-string logging**
   - **Location**: `mods/analog/channels.c:531-547`, `mods/analog/test/draw_log.c:63-72`
   - **Detail**: `HEAD` and `079ddcf1^` `.tgf` font atlases have identical glyph advances across all 5 fonts (`advDiffs: []`); `O8` at `-100 dB` triggering the `" MHz"` fallback in English (`305 > 304`) is pre-existing upstream behavior. Separately, if `TG_UI_LANG=th` is ever added to `channels.test.ts`, note `draw_log.c:68` logs the untranslated caller string `s` with the translated rendered width `w`, which works for `channels.test.ts:543` (`"Cleanest"`) as long as callers account for that.
   - **Fix**: None required; keep in mind when adding future Thai layout assertions.

---

## 6. Verdict

The Linux gate from Rounds 4 and 5 is lifted based on **REPORTED** green native CI run `50813488333` on `5175254e` (code-identical to `22fd9f48`), the `channels.test.ts` relaxation preserves all presence/overlap/overflow checks without hiding any goggles layout defect in either Thai or English, and the container-only `lang-overlay.test.ts` failure is non-blocking. Verdict is `CONDITIONAL PASS` solely because the raw GitHub Actions run logs could not be independently fetched here (`REPORTED` only) and `22fd9f48` must be pushed to `tangzlol/main` before running `host/web/build-tangzlol.sh` (AGPL §13); no code defect blocks deploying 0.3.8 to the live site.

CONDITIONAL PASS
