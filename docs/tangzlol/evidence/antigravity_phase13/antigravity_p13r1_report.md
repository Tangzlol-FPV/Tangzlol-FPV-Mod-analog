# Antigravity Review — Phase 13 Round 1: Tangzlol-FPV Mod analog `0.3.6-1.native` (antenna presets)

- **Reviewed commit:** `8edbd14f` (`8edbd14f45a5e5453883842a3124f0e644ba5802`, branch `tz/antenna-presets-0.3.6.1`, detached)
- **Base:** `5f03cf4d` (`changes_5f03cf4d_to_8edbd14f.diff`, 15 files, +156 / -14)
- **Repository:** `C:\Users\thani\tzmod-review\p13r1-ag\repo` (kept read-only; verified clean)
- **Finding counts:** 0 BLOCKER, 0 MAJOR, 4 MINOR, 10 NOTE

## Summary

The change is minimal, well-scoped, and safe to hand to a small group of co-developers as a private standalone mod ZIP test build. Hook safety is sound: `hb_fixed()` writes `HB_PINS` (`0x5200c818u`) only while `L1C_SEARCH_BR == L1C_SEARCH_HOLD` and only on a change, `pk_ring_stop()` calls `hb_reset()` before `search_release()`, band search uses `PHASE8` (`g_hb.fixed == 0`), and exiting analog calls `radio_stock()` to reset and reload stock O4 firmware. Antenna mask bits (`A0..A3` = bits `0..3`), `HB_LANE(s) = 2 + s`, `hud.c`'s `ROW[]`, and `mrc4.c`'s zeroing loop all agree. `0.3.6-1.native` is valid SemVer (prerelease), strictly newer than `0.3.5`, and strictly older than `0.3.6`.

There are no blockers or majors. The main caveats co-developers must know before comparing presets in flight are:
1. `signal_db` (HUD, `analog.status`, `radio.log`), the HUD's antenna bars, and the shared RF gain (`fastgain` / `gain_follow`) still read the peak of **all four** receivers — including receivers excluded from the preset.
2. When uploading the ZIP on the `OWN_MODS=1` live site, co-developers must not re-tick `analog` in the catalog list (otherwise the planner rejects the duplicate ID).
3. On the live `0.3.5` site/core, the four new option labels and the updated `antennas` help text fall back to English (translations live in core/site, not the mod ZIP).

---

## Checks Performed

### 1. Hook safety (`mods/analog/hook/hook.c`, `mods/analog/view/radio.c`, `mods/analog/view/service.c`)
- `hb_fixed()` (`hook.c:658-662`) returns immediately when `!g_hb.fixed` or `REG32(L1C_SEARCH_BR) != L1C_SEARCH_HOLD`.
- `hb_switch()` (`hook.c:633-639`) returns without writing when `hb_pin(side) == on`.
- `g_hb.fixed` is set per stream request (`hook.c:1407`): `1u + ((flags & IQP_F_HEADBAND) ? 1u : 0u)` for `fmt == IQP_FMT_IQ8X4`, else `0u`.
  - CP offload active (`cp_on == 1`, `fmt == IQP_FMT_IQ8_MRC4`): `g_hb.fixed = 0u`, `hb_fixed()` is a no-op; `-DTZ_NO_HEADBAND=1` (`mod.json:83`) still sends `HB_HOME` (`view.c:600`) so plain `All four` with CP offload behaves identically to `0.3.5`.
  - Presets and plain `All four` without CP offload (`cp_on == 0`, `fmt == IQP_FMT_IQ8X4`): `g_hb.armed` is cleared (`hook.c:1360`) and never re-armed (`hook.c:1470`), so `hb_tick()` is a no-op (`hook.c:1021`). Plain `All four` without CP offload gets `g_hb.fixed = 1u` (fold-outs).
  - Receiver pauses (`g_pk_gw.open || g_pk_gw.pend_ms`) do not conflict with `hb_fixed()`; the switch stays fixed across pauses.
  - `IQP_F_KEEP` / `IQP_F_CONTINUE` between chunks: `g_hb.fixed` is refreshed on every request (`hook.c:1407`), and `hb_fixed()` runs every loop round (`hook.c:1472`).
  - Stream error (`usb_send_all < 0` at `hook.c:1420` or `ok == 0` at `hook.c:1654`) or final chunk without `IQP_F_KEEP` calls `pk_ring_stop()` (`hook.c:664-672`), which runs `hb_reset()` (switches both pins back to `0` if held, clears `g_hb.fixed = 0u`) **before** `search_release()`.
  - `pk_start()` (`hook.c:1139-1154`) calls `pk_ring_stop()`, optionally holds the search, then calls `hb_reset()` again before arming.
  - Band search / live spectrum (`scan.c:87, 130`) uses `RADIO_FLAGS` (`IQP_FMT_PHASE8`), so `g_hb.fixed = 0u` and `pk_start()` resets switches to fold-outs.
  - Leaving analog (`service.c:334`) runs `radio_stock()`, resetting and reloading stock O4 firmware. Even if `analog_view` is killed via `SIGKILL` mid-stream, leaving analog still calls `radio_stock()`. A switch cannot remain stuck on the headband for O4.
  - Per-round cost: 1 uncached SHARERAM read (`L1C_SEARCH_BR`) + 4 uncached MMIO reads (`HB_PINS` read twice per side in `hb_switch`/`hb_pin`) = ~150 cycles per outer loop iteration (negligible vs ~160k cycles per 260 µs frame at 620 MHz, `< 0.1%`).

### 2. Correctness of presets (`settings.{h,c}`, `mrc4.{h,c}`, `view.c`, `hud.c`, `g3_analog_hud.h`, `fastgain.h`)
- Mask vs lanes verified end to end:
  - `headband.h:18`: `HB_LANE(s) = 2 + s` (A2 left, A3 right); `A0, A1` = crossed middle pair.
  - `settings.c:22-28`: `Fold-outs L+R` = `{0x0c, 0}`, `Middle pair` = `{0x03, 0}`, `Headband L+R` = `{0x0c, 1}`, `Middle + headband` = `{0x0f, 1}`.
  - `hud.c:67`: `ROW[4] = { G3H_R0, G3H_R1, G3H_A2, G3H_A3 }` matches mask bits `0..3`; `g3_analog_hud.h:433, 443-447` maps `G3H_A2`/`G3H_A3` + `headband` bits `0`/`1` to `H2`/`H3` and headband graphics.
- `mrc4.c:101-108` zeroing loop:
  - Zeroes `m->p[a]`, `m->cr[a]`, `m->ci[a]` for excluded receivers every frame before choosing `best`, so excluded lanes get weight `0` and never win `best` when any enabled receiver has non-zero power.
  - Terminates in at most 2 iterations: on retry `m->have = 0`, so `m->p[best]` is freshly computed as frame power `p[best]` (independent of `r`), guaranteeing `m->p[best] <= REF_UP * m->p[r]`.
  - No division-by-zero risk: `norm` clamps `m->cr[r]` to `>= 1.0f`; `sum > 0` guarantees `top > 0`.
- `view.c:1123-1125`: `g_mrc4_use`, `g_preset_hb`, and `g_mrc4_dc` are written before `hud_start()` (`view.c:1127`) and `cleaner` thread creation (`view.c:1158`).
- Restart paths (`view.c:1188-1192`): every transition among `Best one`, `Two combined`, `All four`, and the four presets sets `rc = VIEW_RESTART`. Toggling `cp_offload` while a preset is active does not restart (`!set.preset`).
- `flight_log` (`view.c:1129-1131, 915`): logs preset label, mask, and switch position at start; `antennas %.0f/%.0f/%.0f/%.0f %%` reports 0% for excluded receivers because `four_heard()` reads zeroed `m.p`.
- Issues found: see MINOR #1 (peak/gain/HUD bars/`signal_db` include excluded receivers) and MINOR #2 (HUD shows all four rows with 2 dimmed).

### 3. Settings & compatibility
- `settings.c:57-64` checks exact preset labels before prefix matching `All` / `Two` / `Best`. None of the four new labels starts with `All`, `Two`, or `Best` (verified by script).
- Existing `analog.conf` values from `0.3.5` (`Best one`, `Two combined`, `All four`, or unset) keep the user's choice unchanged.
- `git grep` across `host/`, `device/`, and `packages/` found no other parser of the `antennas` setting or its labels (only translation tables and UI tests).
- Downgrading back to `0.3.5` with a preset saved in `analog.conf` safely falls back to `combine = 2` (`All four`) in `0.3.5`.

### 4. Standalone mod ZIP distribution over an `OWN_MODS=1` site carrying `0.3.5`
- `0.3.6-1.native` matches schema 3's SemVer pattern (`host/core/src/gen/validators.js:4`).
- SemVer precedence: `0.3.5 < 0.3.6-1.native < 0.3.6` (prerelease `[1, "native"]`). Installing over `0.3.5` appears as `update` (`อัปเดต`); reverting to `0.3.5` appears as `downgrade` (`ถอยรุ่น`).
- `app.svelte.ts:733-737` skips `"analog"` in `ownIds` when `"analog"` is present in uploaded `files` (`!fileIds.includes(id)`), so the ZIP replaces the bundled `0.3.5` cleanly.
- Developer mode + unverified mods allows ZIP upload (`MarketplaceInstall.svelte:277`, `app.svelte.ts:720`). Permanent install works even when `ownIds.length > 0` because `OWN_MODS` is true (`MarketplaceInstall.svelte:367`, `app.svelte.ts:790`).
- No other mod in `mods/` declares a `requires` or `conflicts` constraint on `"analog"` (verified via `git grep`).
- Details: see MINOR #3, MINOR #4, and NOTE #4–#6.

### 5. Wording (English & Thai)
- Option labels (`mod.json:112-115`, `settings.c:24-27`, `th.txt:400-410`, `lang_th.h:59,62,89,90`, `mod-th.ts:12-15`, `en.json:653-656`) match byte-for-byte across all files and name only the antennas used, with no range or coverage claims:
  - `Fold-outs L+R` / `เสาพับ ซ้าย+ขวา`
  - `Middle pair` / `เสาไขว้คู่กลาง`
  - `Headband L+R` / `เสาสายคาดหัว ซ้าย+ขวา`
  - `Middle + headband` / `คู่กลาง + สายคาดหัว`
- English and Thai `help` strings (`mod.json:118`, `mod-th.ts:48`, `en.json:689`) match byte-for-byte and accurately state that presets combine fixed antennas on the goggles without CP offload and have not been flown yet, so none is known to reach further or cover more directions.
- `device/lib/ui/lang_th.h` exact section (231 entries) is strictly sorted in byte order (verified by script), and `th.txt` contains all four pairs verbatim.
- `host/web/test/lang-overlay.test.ts` passed 3/3 (confirming `en.json` matches every line of `mod-th.ts` with no stale entries).

### 6. Tests & builds run in this environment
- **Environment:** Windows, Node `v24.20.0`. No `gcc`/`cc`, no `arm-none-eabi-gcc`, no `aarch64-linux-gnu-gcc`, no `pnpm`, no `node_modules/` in the repo.
- **PASS:** `node --test host/web/test/lang-overlay.test.ts` — 3/3 passed.
- **PASS (2) / SKIP (54):** `node --test mods/analog/test/*.test.ts` — 2 passed (`menu_entries.test.ts`), 54 skipped (need Linux and `cc`).
- **PASS (static script in scratch):** `C:\Users\thani\.gemini\antigravity\brain\6680392b-0bff-4a14-81f0-61710d531a57\scratch\verify.mjs` and `verify2.mjs` — schema 3 SemVer regex match, `lang_th.h` strict sort order (231 exact entries, 0 issues), `th.txt` / `mod-th.ts` / `mod.json` / `settings.c` label and help consistency, no prefix collision with `All` / `Two` / `Best`.
- **NOT RUN:** `mods/analog/test/mrc4_test.c` (no C compiler), `mods/analog/test/settings_test.c` (no C compiler; also uses `/tmp`), `device/lib/ui/test/lang.test.ts` (12 skipped, needs `cc`), `device/lib/ui/test/thai*.test.ts` (10 skipped, needs `cc`), `host/web/test/mod-catalog.test.ts` (no `node_modules` / `semver`), `pnpm typecheck` (no `pnpm` / `node_modules`), `tg dev build --no-cache` and size checks (`radio_hook.bin` 23884/24576, `analog_view` 237888, code size warning 3204975 > 3145728), Linux test suite, and anything on the goggles / in flight.

---

## Findings

### MINOR

1. **MINOR — `fastgain`, `gain_follow`, `signal_db`, and HUD bars still track all four receivers, including excluded ones**
   - **Location:** `mods/analog/hook/hook.c:809-825, 1268-1284`, `mods/analog/view/view.c:745-751, 788, 819, 929`, `mods/analog/view/hud.c:79, 95-102`
   - **Origin:** this change (interaction between preset masking in `mrc4.c` and existing peak/gain reporting)
   - **Detail:** `pk_peak8()` scans all four receivers (all 8 bytes of each `IQ8X4` record).
     - `view.c:788` computes `in->signal_db` from `r->u.h.peak`, and `hud.c:98-100` derives each active antenna's bars as `in->signal_db + 10 * log10(power[a] / max)`. Because `mrc4.c:102` zeroes excluded antennas' `m.p[a]`, `max` is the strongest *preset* receiver, while `in->signal_db` is the strongest of *all four*. If an excluded antenna is +15 dB stronger than the preset's antennas, `signal_db` (on HUD, `analog.status`, and `radio.log`) and every preset antenna's HUD bars are inflated by +15 dB.
     - In `hook.c`, `fastgain` (and `gain_follow` fallback in `view.c:659-683`) writes one shared gain step to all four RF chips (`rf_gain_set()`), so a strong excluded antenna pulls gain down for the preset's receivers as well, pushing them closer to the 8-bit quantization floor (`gain.h:28-29`). At long range where all four receivers are below `FG_LOW` and gain sits at max (`36 dB`), gain is unaffected, but `signal_db`/HUD bars remain biased whenever an excluded antenna is stronger.
   - **Fix:** For this co-developer test build, tell testers to judge range/coverage by picture sync/noise/lines and video rather than `signal_db` or HUD bars, and keep in mind strong side-lobes on unused antennas can lower shared gain. In a follow-up: compute preset-only peak in `view.c` for `signal_db`/HUD bars (no hook change needed), and optionally pass the 4-bit preset mask to `hook.c` so `pk_peak8()` counts only enabled receivers (watch `radio_hook.bin`'s 692-byte headroom).

2. **MINOR — HUD still renders all four antenna rows for 2-antenna presets (two dimmed with 0 bars), contrary to README wording**
   - **Location:** `mods/analog/view/view.c:789-795`, `mods/analog/view/hud.c:84`, `mods/analog/README.md:296-297`
   - **Origin:** this change
   - **Detail:** `view.c:789` sets `in->four = in->ants == 0x0fu` (`1`) before line 793 replaces `in->ants` with `use`. `hud.c:84` therefore sets `out->shown = a23 | r01`, so all four rows (`A2/A3` or `H2/H3`, plus `R0/R1`) remain drawn; only the preset's rows are lit with bars (`g3_analog_hud.h:634-637, 679-683`) and the excluded two sit dimmed at 0.34 alpha with 0 bars. The goggles icon highlights only active antennas correctly. `README.md:295-296` states "The HUD shows only the preset's antennas."
   - **Fix:** Update `mods/analog/README.md:296-297` to say all four rows stay visible with only the preset's antennas lit and showing bars (and `H2`/`H3` on headband presets), or clear/adjust `out->shown` in `hud.c` if hiding excluded rows is actually desired.

3. **MINOR — `ModReview.svelte` labels a sideloaded ZIP as bundled with the site when `OWN_MODS=1`**
   - **Location:** `host/web/src/lib/components/ModReview.svelte:72-73`
   - **Origin:** old fork
   - **Detail:** On a site built with `OWN_MODS=1`, the "Source and verification" disclosure prints `"มากับเว็บนี้"` ("bundled with this site") for every entry with `localSha256`, even a ZIP uploaded from disk. The untrusted-mod warning banner (`reviewWarnings()` in `mod-review.ts:11`) still fires properly.
   - **Fix:** Check `!localIds` / track `fileIds` separately from `ownIds`/`localIds` so uploaded ZIPs display `"ไฟล์ ZIP ในเครื่องนี้"`.

4. **MINOR — Uploading `analog` ZIP while `analog` is also ticked in the catalog throws `duplicate requested mod id analog`**
   - **Location:** `host/web/src/lib/app.svelte.ts:733-737`, `host/core/src/mod/plan.ts:360`, `host/web/src/lib/components/ModCatalog.svelte:116`
   - **Origin:** old fork / upstream
   - **Detail:** When `analog` is already installed, `ownIds` properly excludes `"analog"` when the ZIP provides it (`!fileIds.includes(id)`). However, if the user explicitly selects `analog` in the catalog (`localIds` contains `"analog"`) and also attaches the `analog` ZIP, `plan.ts:360` throws `duplicate requested mod id analog`.
   - **Fix:** Instruct co-developers to leave the catalog checkbox untouched and only attach the ZIP file (or filter `fileIds` out of `localIds` in `app.svelte.ts`).

### NOTE

1. **NOTE — Reverting to `0.3.5` on the live `OWN_MODS=1` site**
   - **Location:** `host/web/src/lib/app.svelte.ts:733-737`, `host/web/src/lib/mod-review.ts:17-20`
   - **Origin:** old fork
   - **Detail:** After installing `0.3.6-1.native` from ZIP, later visiting the live `0.3.5` site and reviewing without re-attaching the ZIP puts `"analog"` back into `ownIds`, queuing replacement with `0.3.5` (labeled `"ถอยรุ่น"` / downgrade). This is expected and lets users revert cleanly without developer mode; `0.3.5` safely treats saved preset names as default `All four`.
   - **Fix:** Tell co-developers to re-attach the ZIP whenever using the live site's install/update page while keeping `0.3.6-1.native`.

2. **NOTE — Thai text for new options and updated `antennas` help won't appear on the existing `0.3.5` core/site**
   - **Location:** `device/lib/ui/lang_th.h:59,62,89,90`, `host/web/src/lib/mod-th.ts:12-15,48`, `host/web/lang/en.json:653-656,689`
   - **Origin:** this change (packaging architecture)
   - **Detail:** `lang_th.h` is built into core and `mod-th.ts`/`en.json` into the website, not into the standalone `analog` mod ZIP. On `0.3.5` core/site, the four new option labels and the changed `antennas` help string (whose English lookup key changed) will show in English — acceptable for a small co-developer test build, and better than showing stale Thai help text.
   - **Fix:** None needed for this test build; deploy updated core/site when presets move into a public release.

3. **NOTE — `IQP_F_HEADBAND` doc comment vs exact `hook.c` condition**
   - **Location:** `mods/analog/view/iq_pack.h:103-105`, `mods/analog/hook/hook.c:135, 1407`
   - **Origin:** this change
   - **Detail:** The comment says "with `IQP_F_FOUR` and without `IQP_F_CP_OFFLOAD`", whereas `hook.c:1407` keys on `fmt == IQP_FMT_IQ8X4` (which also covers `IQP_F_CP_OFFLOAD` set when `!cp_is_ready()`). The code's condition is the right one because CP is not taking looks when `!cp_is_ready()`.
   - **Fix:** Tighten the comment in `iq_pack.h` and `hook.c:629` to say "when not combined on CP (`IQP_FMT_IQ8X4`)".

4. **NOTE — `IQP_F_CONTINUE` switching from `IQ8X4`+`IQP_F_HEADBAND` to `PHASE8`/`PH8X2` leaves switches on the headband**
   - **Location:** `mods/analog/hook/hook.c:1407`
   - **Origin:** this change
   - **Detail:** `view/radio.c` never changes format across `IQP_F_CONTINUE` (changing `antennas` restarts `analog_view` and calls `pk_start()`/`hb_reset()`). An external tool sending `IQP_F_CONTINUE` to switch away from `IQP_FMT_IQ8X4`+`IQP_F_HEADBAND` to `PHASE8`/`PH8X2` would clear `g_hb.fixed` without switching pins back to fold-outs.
   - **Fix:** Optional: if `was_fixed == 2 && !g_hb.fixed && !cp_on`, call `hb_switch(s, 0u)` while held (or document that format changes require a fresh non-`CONTINUE` request).

5. **NOTE — `hb_switch()` reads `HB_PINS` twice per side on every loop round**
   - **Location:** `mods/analog/hook/hook.c:632-639, 658-662`
   - **Origin:** old fork / upstream (`hb_switch`), call rate raised by this change (`hb_fixed`)
   - **Detail:** Reading `REG32(HB_PINS)` into `v` and then calling `hb_pin(side)` issues 4 uncached MMIO reads per loop iteration in `hb_fixed()`. Cost is negligible (`< 0.1%` CPU), and L1C is held, though reading once would halve reads and avoid any theoretical TOCTOU if another peripheral/ISR shares `0x5200c818u`.
   - **Fix:** Optional: test `((v >> side) & 1u) ^ side` directly instead of calling `hb_pin(side)`.

6. **NOTE — `hb_fixed()` is unguarded under `-DHOOK_RAW_TEST`**
   - **Location:** `mods/analog/hook/hook.c:658-662`
   - **Origin:** this change
   - **Detail:** `hb_fixed()` is defined outside `#ifdef HOOK_RAW_TEST` and only called in the `#else` branch (`run_iq_stream_packed`), which will trigger `-Wunused-function` when compiling with `-DHOOK_RAW_TEST`.
   - **Fix:** Wrap `hb_fixed()` in `#ifndef HOOK_RAW_TEST`.

7. **NOTE — `gain_set_gapless` fallback briefly resets switches to fold-outs**
   - **Location:** `mods/analog/view/radio.c:436-442, 488`, `mods/analog/hook/hook.c:1472`
   - **Origin:** old fork + this change
   - **Detail:** Only if `fastgain` fails on the RF bus and falls back to `gain_follow` (`view.c:674`), `gain_set_gapless` reopens a receive window (L1C sets switches to fold-outs) until the next chunk's `hb_fixed()` moves them back to the headband.
   - **Fix:** None required for this test build.

8. **NOTE — `mrc4.c` leaves `m->ref = 0` when all enabled preset receivers are identically zero, and `mrc4_test.c` label typo / coverage**
   - **Location:** `mods/analog/view/mrc4.c:101-108`, `mods/analog/test/mrc4_test.c:89-92`
   - **Origin:** this change
   - **Detail:** If every sampled I/Q of enabled receivers is literally `0` from frame 1 (impossible with real RF thermal noise), `m->p` is all `0` so `m->ref` stays `0` even if bit `0` is clear; weights `W` are still all `0` and any non-zero sample immediately switches `m->ref` into `m->use`. In `mrc4_test.c:91`, the label `"use 0x0c, 0 +6"` actually sets `lv[1] = 6` (antenna 1, not 0). `mrc4_test.c` also does not test `use = 0x0f` or all-zero preset receivers.
   - **Fix:** Fix the label to `"use 0x0c, 1 +6"` and optionally add `0x0f` and all-zero cases.

9. **NOTE — `-r` replay and `-F` fixed flags behavior with presets**
   - **Location:** `mods/analog/view/view.c:1115, 1123-1124, 1191`
   - **Origin:** this change
   - **Detail:** `-r` replay applies `analog.conf`'s preset mask (`g_mrc4_use`) to recorded `IQP_FMT_IQ8X4` files (useful for offline replay). `-F` forces `preset = ANT_PRESET_NONE` and `g_preset_hb = 0` even if `IQP_F_HEADBAND` is included in `-F`, so the HUD won't mark `H2`/`H3` for manual `-F` runs (because `IQP_FMT_IQ8X4` carries no headband status byte; normal preset runs assume `g_preset_hb ? 3u : 0u`). Also `view.c:1191` logs `"antennas: no preset"` when switching from a preset back to `All four` (slightly terse, harmless).
   - **Fix:** Optional: document `-r` preset masking and `-F` HUD behavior; optionally log `"all four combined"` instead of `"no preset"` when `set.preset == 0 && set.combine == 2`.

10. **NOTE — Pre-existing minor items (`settings_test.c` `/tmp`, `mod.json` wording, `radio_hook.bin` headroom)**
    - **Location:** `mods/analog/test/settings_test.c:13-14`, `mods/analog/mod.json:8,118`, `mods/analog/hook/hook.ld:10`
    - **Origin:** upstream / old fork
    - **Detail:** `settings_test.c` hardcodes `/tmp/tg-settings-XXXXXX` (fails unmodified on Windows). `mod.json:8` and `118` still describe `All four` as combining "on the goggles" even though `cp_offload` defaults to `true`. Developer reported `radio_hook.bin` is 23884 / 24576 bytes (692 bytes spare) and a total code size warning (3204975 > 3145728); neither build was re-run in this environment.
    - **Fix:** Optional cleanup; confirm the code size warning matches `0.3.5` when building the ZIP.

---

CONDITIONAL PASS
