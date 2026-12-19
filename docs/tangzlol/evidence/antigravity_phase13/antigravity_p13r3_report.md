# Antigravity Review — Phase 13 Round 3: Tangzlol-FPV Mod analog `0.3.6-1.native` (antenna presets)

- **Reviewed commit:** `7c5e901f` (`7c5e901fb48da1624c160dbecf8cf6ab1de5fe7a`, detached)
- **Round diff:** `2165b502..7c5e901f` (`changes_2165b502_to_7c5e901f.diff`, 2 files, +2 / -4; verified byte-for-byte match, 2402 bytes)
- **Cumulative diff since round 1:** `8edbd14f..7c5e901f` (`changes_8edbd14f_to_7c5e901f.diff`, 4 files, +13 / -8; verified byte-for-byte match, 5719 bytes)
- **Repository:** `C:\Users\thani\tzmod-review\p13r3-ag\repo` (kept read-only; `git status --short` clean before and after)
- **Finding counts (this round):** 0 BLOCKER, 0 MAJOR, 0 MINOR, 0 NOTE (both round 2 items resolved; carried-over items listed under Check 2)

## Summary

Both round 2 items are cleanly and completely fixed in `7c5e901f`, and nothing else changed. Removing `#ifndef HOOK_RAW_TEST` / `#endif` around `hb_fixed()` restores `mods/analog/hook/hook.c` to the exact executable code of `8edbd14f` (only two comments differ since round 1), eliminating the undeclared/undefined call regression introduced in `2165b502` when compiling with `-DHOOK_RAW_TEST`. `mods/analog/README.md:300-301` now also notes that goggles with an older core show the new choices in English alongside the live site.

Nothing in the code should stop packaging `7c5e901f` with `tg dev pack` and sending the standalone test ZIP to co-developers, provided it ships with the planned Thai install notes (attach only the ZIP, do not tick `analog` in the list, re-attach it later or the live site puts `0.3.5` back, compare presets by the picture rather than signal level, English labels, and not tried on goggles).

---

## Check 1 — Both Fixes and Diff Scope

1. **Round 2 MINOR 1 (`mods/analog/hook/hook.c:655-662`) — Right and complete**
   - `#ifndef HOOK_RAW_TEST` and `#endif` around `hb_fixed()` are removed (lines shifted back by -2 relative to `2165b502`).
   - `git diff 8edbd14f..7c5e901f -- mods/analog/hook/hook.c` confirms **zero code changes** relative to `8edbd14f`; only the two comments at `mods/analog/hook/hook.c:629` and `mods/analog/hook/hook.c:655-657` differ.
   - Preprocessor scan of the full file shows only the two pre-existing `#ifdef HOOK_RAW_TEST` blocks: `mods/analog/hook/hook.c:1723-1825` (`raw_test`) and `mods/analog/hook/hook.c:1936-1946` (`case CMD_RAW_TEST` / `#else` `case CMD_IQ_STREAM_PACKED`). `hb_fixed()` (`hook.c:658-662`) is again unconditionally visible to `run_iq_stream_packed()` (`hook.c:1356`, calling `hb_fixed();` at `hook.c:1472`), matching `8edbd14f` (note: any unused-function behavior of `run_iq_stream_packed()` itself under `-DHOOK_RAW_TEST` is pre-existing and unaffected by this fork; `HOOK_RAW_TEST` is not defined in `host/cli/src/build.ts:332-333` or `mods/analog/mod.json`).
   - `g_hb.fixed` assignment (`hook.c:1407`) and reset (`hook.c:652`) are unchanged.

2. **Round 2 NOTE 1 (`mods/analog/README.md:300-301`) — Right and complete**
   - Now reads: *"On the live site and on goggles with an older core the new choices and their help are in English (their Thai is in core and the site, not in the mod)."*
   - Confirmed against `device/lib/ui/lang/th.txt` / `device/lib/ui/lang_th.h` (four new option labels live in core; no help strings exist in `lang/th.txt`) and `host/web/src/lib/mod-th.ts` (option labels and help live in the site). Accurate and clear for readers.

3. **Nothing else changed — Confirmed**
   - `git diff 2165b502..7c5e901f` matches `changes_2165b502_to_7c5e901f.diff` byte-for-byte (`mods/analog/README.md` and `mods/analog/hook/hook.c` only, +2 / -4).
   - `git diff 8edbd14f..7c5e901f` matches `changes_8edbd14f_to_7c5e901f.diff` byte-for-byte (`README.md`, `hook/hook.c`, `test/mrc4_test.c`, `view/iq_pack.h`, +13 / -8).
   - Cumulative `5f03cf4d..7c5e901f` diff stat covers the expected 15 files (+161 / -14), and `mods/analog/mod.json` keeps version `0.3.6-1.native` with the three `0.3.5` flags (`-DTZ_HOLD_NOISY_LINES=1`, `-DTZ_CLOCK_FOLLOW=1`, `-DTZ_NO_HEADBAND=1`) and `radio_hook.bin` max `24576`.

---

## Check 2 — Anything Stopping Co-Developer Distribution?

No. All carried-over items from round 1 remain non-blocking for a private co-developer test ZIP when accompanied by the planned Thai install notes:

| Severity | Item / `file:line` | Origin | Status & Fix / Mitigation | Stops co-dev build? |
|---|---|---|---|---|
| MINOR | `host/web/src/lib/components/ModReview.svelte:72-73` — prints `"มากับเว็บนี้"` for uploaded ZIPs when `OWN_MODS=1` | Pre-existing fork | Re-checked unchanged. Cosmetic only. Fix later in `ModReview.svelte`. | No |
| MINOR | `host/web/src/lib/app.svelte.ts:733-742`, `host/core/src/mod/plan.ts:360` — ticking `analog` in catalog while attaching ZIP throws `duplicate requested mod id analog` | Pre-existing | Re-checked unchanged (`ownIds` already excludes `fileIds`, so leaving `analog` unticked works). Mitigated by Thai install note: attach only the ZIP, do not tick `analog`. | No (with install notes) |
| NOTE | `host/web/src/lib/app.svelte.ts:733-737` — later visits to live `0.3.5` site without re-attaching the ZIP put `analog` back into `ownIds` | Pre-existing | Re-checked unchanged. Mitigated by Thai install note: re-attach the ZIP later or the site puts `0.3.5` back. | No (with install notes) |
| NOTE | `mods/analog/hook/hook.c:1407` — `g_hb.fixed` vs `IQP_F_CONTINUE` format changes | Round 1 (`8edbd14f`) | Carried over (`view/radio.c` does not change format across `IQP_F_CONTINUE`). Line shifted from `1409` to `1407` after guard removal. | No |
| NOTE | `mods/analog/hook/hook.c:632-639` — `hb_switch()` reads `HB_PINS` twice per side | Pre-existing | Re-checked unchanged; negligible cost while search is held. | No |
| NOTE | `gain_set_gapless` fallback | Pre-existing / round 1 | Carried over; only runs on `fastgain` RF bus failure. | No |
| NOTE | `mods/analog/view/view.c:1115, 1123-1124, 1191` — `-r` replay / `-F` fixed flags and `"no preset"` log wording | Round 1 (`8edbd14f`) | Re-checked lines 1114-1126 and 1189-1196; developer/bench log wording only. | No |
| NOTE | `settings_test.c`, `mod.json`, hook headroom | Pre-existing / round 1 | Carried over. `hook.c` code is unchanged from `8edbd14f` (developer reports `radio_hook.bin` 23884 / 24576 bytes, 692 bytes spare). | No |

Note on round 1's shared-gain / peak-level behavior (documented in `mods/analog/README.md:297-300`): the planned Thai install note ("compare presets by the picture not the level") properly covers testers who do not read `README.md`.

Also note in the install guide that the build has not been tried or flown on goggles yet, and that the new labels appear in English on the live site and older cores (both already planned per prompt).

---

## Check 3 — Tests & Verification in This Environment

**Environment:** Windows, Node `v24.20.0`, Python 3.14. Missing: `gcc`, `cc`, `clang`, `arm-none-eabi-gcc`, `aarch64-linux-gnu-gcc`, `zig`, `cl`, `pnpm`, `tg`, `node_modules/`.

- **PASS:** `node --test host/web/test/lang-overlay.test.ts` — 3/3 passed (378.3 ms).
- **PASS:** `node --test mods/analog/test/menu_entries.test.ts` — 2/2 passed (210.5 ms).
- **PASS:** Byte-for-byte match of `changes_2165b502_to_7c5e901f.diff` vs `git diff 2165b502..7c5e901f` and `changes_8edbd14f_to_7c5e901f.diff` vs `git diff 8edbd14f..7c5e901f`; `git status --short` clean before and after.
- **PASS (static check):** Verified `hb_fixed` / `g_hb.fixed` / `IQP_F_HEADBAND` references and all `#if`/`#ifdef`/`#ifndef`/`#else`/`#endif` lines in `mods/analog/hook/hook.c`; re-checked `host/cli/src/build.ts:315-350`, `mods/analog/mod.json`, `mods/analog/README.md:280-320`, `host/web/src/lib/app.svelte.ts:725-755`, `host/web/src/lib/components/ModReview.svelte:60-90`, `host/core/src/mod/plan.ts:358-362`, and `mods/analog/view/view.c` preset/log lines.
- **NOT RUN:**
  - `tg dev build --no-cache` and binary size verification (no `tg` / ARM toolchain; developer reported `radio_hook.bin` 23884 bytes, `analog_view` 237888 bytes).
  - `tg dev pack` ZIP creation and packaged archive inspection (not built yet).
  - Compiling `mods/analog/hook/hook.c` with `-DHOOK_RAW_TEST` (no C/ARM compiler).
  - `mods/analog/test/combine.test.ts` (5/5 skipped — needs Linux and `cc`).
  - `mods/analog/test/settings.test.ts` (1/1 skipped — needs Linux and `cc`).
  - `mods/analog/test/mrc4_test.c` and `mods/analog/test/settings_test.c` (no C compiler).
  - Remaining `mods/analog/test/*.test.ts` (require Linux / `cc`).
  - `device/lib/ui/test/lang.test.ts` and `thai.test.ts` (require `cc`).
  - `host/web/test/mod-catalog.test.ts` (exited with `ERR_MODULE_NOT_FOUND: Cannot find package 'semver'` — no `node_modules/`).
  - `pnpm typecheck` and remaining `host/web/test/*.test.ts` (no `pnpm` / `node_modules/`).
  - On-goggles testing and flight tests.

---

## Findings (This Round)

None. **0 BLOCKER, 0 MAJOR, 0 MINOR, 0 NOTE.**

- Round 2 **MINOR 1** (`mods/analog/hook/hook.c:655-662`, origin `2165b502`): **Resolved** in `7c5e901f`.
- Round 2 **NOTE 1** (`mods/analog/README.md:300-301`, origin `2165b502`): **Resolved** in `7c5e901f`.

Carried-over items remain as tabulated in Check 2.

---

PASS
