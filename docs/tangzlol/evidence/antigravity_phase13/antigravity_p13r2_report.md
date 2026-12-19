# Antigravity Review — Phase 13 Round 2: Tangzlol-FPV Mod analog `0.3.6-1.native` (antenna presets)

- **Reviewed commit:** `2165b502` (`2165b5023663d153ad19d4fbd47995881f186272`, detached)
- **Base:** `8edbd14f` (`changes_8edbd14f_to_2165b502.diff`, 4 files, +15 / -8; verified byte-for-byte match with `git diff 8edbd14f..2165b502`)
- **Repository:** `C:\Users\thani\tzmod-review\p13r2-ag\repo` (kept read-only; `git status --short` clean before and after)
- **Finding counts (this round):** 0 BLOCKER, 0 MAJOR, 1 MINOR (new regression in `-DHOOK_RAW_TEST`), 1 NOTE (new wording detail); plus carried-over items noted below

## Summary

The diff from `8edbd14f` to `2165b502` is small and strictly limited to the four files named (`README.md`, `hook/hook.c`, `test/mrc4_test.c`, `view/iq_pack.h`). The normal `radio_hook.bin` and `analog_view` code paths are completely unchanged.

Three of the four edits are accurate and complete (`README.md`, `iq_pack.h`/`hook.c` comments, and `mrc4_test.c` label). The fourth edit — wrapping `hb_fixed()` in `#ifndef HOOK_RAW_TEST` (`mods/analog/hook/hook.c:655-664`) — is incomplete and breaks `-DHOOK_RAW_TEST` compilation because `run_iq_stream_packed()` (`hook.c:1358`) is not guarded by `#ifndef HOOK_RAW_TEST` and still calls `hb_fixed()` at `hook.c:1474`. That defect was caused by following round 1's NOTE 6 literally (round 1 misstated that `run_iq_stream_packed` was inside `#else`). It does **not** affect the normal shipped `radio_hook.bin` build or co-developers, because `HOOK_RAW_TEST` is never defined in `mod.json` / `host/cli/src/build.ts`.

None of the items left as they are should stop giving this private test build to co-developers, provided the Owner sends the install notes covering `MINOR 4` and `NOTE 1` (attach only the ZIP, do not tick `analog` in the catalog list, and re-attach the ZIP when using the live site later or it restores `0.3.5`).

---

## Check 1 — Review of Each Fix in `8edbd14f..2165b502`

1. **`mods/analog/README.md:296-301` (round 1 MINOR 1, MINOR 2, NOTE 2) — Right, with one minor wording NOTE**
   - HUD rows (`README.md:296-297`): matches `mods/analog/view/view.c:789-795`, `mods/analog/view/hud.c:84`, and `mods/analog/view/g3_analog_hud.h:430-455`. All four rows stay visible (`out->shown = a23 | r01`), only preset rows are lit with bars, and headband presets show `H2`/`H3`.
   - Signal level, bars, and shared gain (`README.md:297-300`): matches `view.c:745-751, 788, 819, 929`, `hud.c:79, 98-100`. Telling testers to compare presets by the picture (`lines on time, noise, sync`) rather than signal level is accurate.
   - English fallback (`README.md:300-301`): accurate that the Thai lives in core and the site, not in the mod (see NOTE 1 below for mentioning an older core's goggles OSD menu alongside the live site).

2. **`mods/analog/view/iq_pack.h:103-106` and `mods/analog/hook/hook.c:629, 656` (round 1 NOTE 3) — Right and complete**
   - Comments now match `hook.c:1409` (`fmt == IQP_FMT_IQ8X4`, including when `IQP_F_CP_OFFLOAD` was requested but CP is not ready) and correctly note "not CP" / "not combined on CP".

3. **`mods/analog/hook/hook.c:655-664` (round 1 NOTE 6) — Incomplete; introduces a `-DHOOK_RAW_TEST` build error (MINOR 1 below)**
   - In the normal build (no `-DHOOK_RAW_TEST`), `hb_fixed()` is defined and called identically to `8edbd14f`; zero code-path change.
   - Under `-DHOOK_RAW_TEST`, `hb_fixed()` is compiled out, but `run_iq_stream_packed()` (`hook.c:1358-1671`) is **still compiled** and calls `hb_fixed();` at `hook.c:1474` (only `case CMD_IQ_STREAM_PACKED:` at `hook.c:1943-1948` is inside `#else`).

4. **`mods/analog/test/mrc4_test.c:91` (round 1 NOTE 8) — Right and complete**
   - Label changed from `"use 0x0c, 0 +6"` to `"use 0x0c, 1 +6"`, matching `{ 0, 6, 0, 0 }` (`lv[1] = 6`). Optional extra cases (`0x0f`, all-zero) were not requested/added; acceptable.

5. **Diff scope — Confirmed**
   - `git diff 8edbd14f..2165b502` matches `changes_8edbd14f_to_2165b502.diff` byte-for-byte. Only the four files above changed; the normal hook code path is completely unchanged apart from the `#ifndef HOOK_RAW_TEST` guard.

---

## Check 2 — Items Left As They Are (Safe for Co-Developers?)

| Item | Status / Re-check | Blocks co-developer test build? |
|---|---|---|
| Round 1 **MINOR 3** (`ModReview.svelte:72-73`) | Re-checked: still prints `"มากับเว็บนี้"` for uploaded ZIPs when `OWN_MODS=1`; cosmetic, old fork. | No |
| Round 1 **MINOR 4** (`app.svelte.ts:733-742`, `plan.ts:360`) | Re-checked: `ownIds` excludes `fileIds`, so leaving `analog` unticked works; ticking it throws `duplicate requested mod id analog`. Covered by Owner's install notes. | No (with install notes) |
| Round 1 **NOTE 1** (`app.svelte.ts:733-737`) | Re-checked: live `0.3.5` site puts `analog` back into `ownIds` if ZIP is not re-attached. Covered by Owner's install notes. | No (with install notes) |
| Round 1 **NOTE 4** (`hook.c:1409`) | Carried over; `view/radio.c` does not change format across `IQP_F_CONTINUE`. | No |
| Round 1 **NOTE 5** (`hook.c:632-639`) | Re-checked: `hb_switch()` still reads `HB_PINS` twice per side; negligible cost while L1C is held. | No |
| Round 1 **NOTE 7** (`gain_set_gapless` fallback) | Carried over; only on `fastgain` RF bus failure. | No |
| Round 1 **NOTE 9** (`view.c:1115, 1123-1124, 1191`) | Re-checked: `-r` replay / `-F` fixed flags and `"no preset"` log wording; developer/bench only. | No |
| Round 1 **NOTE 10** (`settings_test.c`, `mod.json`, headroom) | Carried over; pre-existing. Hook code unchanged from `8edbd14f` (developer reports 23884 / 24576 bytes, 692 spare). | No |

Note on round 1 **MINOR 1** (shared gain / peak from all four receivers): still true in code by design for this test build and now clearly documented in `mods/analog/README.md:297-300`. The Owner should keep that same reminder ("compare presets by the picture, not by the level") in the message to co-developers since most testers won't read `README.md`.

---

## Check 3 — Tests & Builds in This Environment

**Environment:** Windows, Node `v24.20.0`. No `gcc`/`cc`/`clang`, no `arm-none-eabi-gcc`, no `aarch64-linux-gnu-gcc`, no `pnpm`, no `tg`, no `node_modules/`.

- **PASS:** `node --test host/web/test/lang-overlay.test.ts` — 3/3 passed (472 ms).
- **PASS:** `node --test mods/analog/test/menu_entries.test.ts` — 2/2 passed (228 ms).
- **PASS:** Exact diff match between `changes_8edbd14f_to_2165b502.diff` and `git diff 8edbd14f..2165b502`; `git status --short` clean before and after.
- **PASS (static check):** Preprocessor scan of `mods/analog/hook/hook.c` (`#ifndef HOOK_RAW_TEST` lines 655–664, `#ifdef HOOK_RAW_TEST` lines 1725–1827 and 1938–1948) and grep of `hb_fixed` / `HOOK_RAW_TEST` / `IQP_F_HEADBAND` across the repo.
- **NOT RUN:**
  - `tg dev build --no-cache` and binary size verification (developer reported `radio_hook.bin` 23884 bytes, `analog_view` 237888 bytes — same as `8edbd14f`).
  - Compiling `mods/analog/hook/hook.c` with `-DHOOK_RAW_TEST` (no C/ARM compiler available).
  - `mods/analog/test/mrc4_test.c` (no C compiler; developer reported ok, checksum `34bd85cb`).
  - `mods/analog/test/settings_test.c` (no C compiler).
  - Remaining `mods/analog/test/*.test.ts` (need Linux / `cc`).
  - `device/lib/ui/test/lang.test.ts` and `thai*.test.ts` (need `cc`).
  - `host/web/test/mod-catalog.test.ts` and `pnpm typecheck` (no `pnpm` / `node_modules`).
  - On-goggles testing and flight tests.

---

## Findings

### MINOR

1. **MINOR — `#ifndef HOOK_RAW_TEST` around `hb_fixed()` breaks compilation with `-DHOOK_RAW_TEST`**
   - **Location:** `mods/analog/hook/hook.c:655-664, 1358, 1474, 1938-1948` (compare `host/cli/src/build.ts:332-334`)
   - **Origin:** this commit (`2165b502`), following round 1's inaccurate NOTE 6
   - **Detail:** `hook.c:655-664` wraps `hb_fixed()` in `#ifndef HOOK_RAW_TEST`, but `run_iq_stream_packed()` (`hook.c:1358-1671`) is **not** inside `#ifndef HOOK_RAW_TEST` — only `case CMD_IQ_STREAM_PACKED:` (`hook.c:1943-1948`) is inside `#else`. Therefore, compiling with `-DHOOK_RAW_TEST` leaves an undeclared call to `hb_fixed()` at `hook.c:1474`. Under `-std=gnu11 -Wall -Wextra -Werror` (`host/cli/src/build.ts:332-333`) that is a compile error (implicit function declaration), and without `-Werror` it becomes an undefined symbol error at link time (`hook.c:1474`). (In `8edbd14f`, `hb_fixed()` itself was actually referenced by `run_iq_stream_packed()` even under `-DHOOK_RAW_TEST`, so it would not have triggered `-Wunused-function` on `hb_fixed()` — only `run_iq_stream_packed()` itself was unused.) Does **not** affect the normal shipped `radio_hook.bin` build, which never defines `HOOK_RAW_TEST`.
   - **Fix:** Either wrap the call site `hb_fixed();` at `hook.c:1474` in `#ifndef HOOK_RAW_TEST` as well, remove the `#ifndef HOOK_RAW_TEST` guard around `hb_fixed()`, or guard the entire `run_iq_stream_packed()` (`hook.c:1358-1671`) with `#ifndef HOOK_RAW_TEST` (matching the comment at `hook.c:1726`, "builds it in place of the packed stream"). Note: `-DHOOK_RAW_TEST` build was NOT RUN here due to no compiler; verify with `-DHOOK_RAW_TEST` on a toolchain host.

### NOTE

1. **NOTE — `README.md:300` mentions only the live site for the English fallback**
   - **Location:** `mods/analog/README.md:300-301`
   - **Origin:** this commit (`2165b502`)
   - **Detail:** Line 300 says "On the live site the new choices and their help are in English (their Thai is in core and the site, not in the mod)." On a `0.3.5` core, the goggles' OSD menu also shows the new choices in English (since `lang_th.h` is in core). The parenthetical already makes this clear, so this is purely optional polish.
   - **Fix:** Optional: change "On the live site" to "On the live site and an older core".

*(Carried-over items unchanged from round 1: MINOR 3, MINOR 4, NOTE 1, NOTE 4, NOTE 5, NOTE 7, NOTE 9, NOTE 10. Minor 1's runtime behavior is intentionally unchanged and now documented in `mods/analog/README.md:297-300`.)*

---

CONDITIONAL PASS
