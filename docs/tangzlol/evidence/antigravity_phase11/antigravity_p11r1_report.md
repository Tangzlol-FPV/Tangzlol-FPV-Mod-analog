# Antigravity Review — Phase 11 Round 1 (`0.3.4-nohb`, commit `27b6a605`)

- **Reviewed commit**: `27b6a605` (diff `d59b3e6d..27b6a605`, `changes_d59b3e6d_27b6a605.diff`)
- **Scope**: Read-only code review of `TZ_NO_HEADBAND=1`, antenna/combiner parity with `0.3.3`, `mod.json` help texts, public-release readiness of the `TZ_HOLD_NOISY_LINES=1` + `TZ_CLOCK_FOLLOW=1` + `TZ_NO_HEADBAND=1` combination, and independent C unit test execution via w64devkit `gcc`.

---

## Summary of Findings

### RAM Test Flight (`0.3.4-nohb`)
**No BLOCKER or MAJOR findings** for a RAM test flight. The `TZ_NO_HEADBAND=1` guard in `mods/analog/view/view.c:597` cleanly keeps both antenna switches on the fold-outs and prevents every headband look across all states without disturbing CP MRC4 weights, `radio.log`, or the HUD.

### Public Release Readiness (separate from RAM test flight)
The following items **block a normal public release on the website** and must be updated before publishing:

1. **[MAJOR — Release Blocker]** `mods/analog/mod.json:6` — `version` is `"0.3.4-nohb"` (origin: this change).
   - **Impact**: `host/web/src/lib/mod-catalog.ts:23` (`!prerelease(mod.version)`) and `:45` (`!prerelease(choice.version) && gt(choice.version, mod.version)`) use `semver.prerelease()`. Any hyphenated version (`0.3.4-nohb`) is treated as a prerelease, excluded from `latest` and from automatic update offers, and sorts *below* `0.3.4`.
   - **Fix**: Set `"version": "0.3.5"` (or next clean `X.Y.Z` > `0.3.4`).

2. **[MAJOR — Release Blocker]** `mods/analog/mod.json:29` — `capabilities` entry still says `"(this test build only)"` (origin: old fork / `9bc18fa8`).
   - **Impact**: Displayed verbatim to users during install and in the catalog; inaccurate for a normal release.
   - **Fix**: Remove ` (this test build only)` from line 29.

3. **[MAJOR — Release Blocker]** `mods/analog/mod.json:114`, `197`, `225` — Setting help texts claim the headband antennas are used (origin: upstream `2b9ea75` / `887eb125`).
   - `config.antennas.help` (`:114`): `"With all four and CP offload, the left and the right one each come from the fold-out antenna or the one in the headband, whichever adds more. "`
   - `config.sync_flywheel.help` (`:197`): `", and the antennas in the headband are not used"`
   - `config.cp_offload.help` (`:225`): `"Off: the antennas in the headband are not used. "`
   - **Fix**: Remove those three headband clauses. Bonus: doing so restores exact string matches with the existing Thai translations in `host/web/src/lib/mod-th.ts:44`, `:52`, and `:56`, which still carry the pre-headband English keys.

4. **[MAJOR — Release Blocker]** `mods/analog/README.md:48` and `:289-303` — Outdated / contradictory documentation (origin: upstream `887eb125` + this change + `9bc18fa8`).
   - Line 48 still states: `Antennas | four of the goggles' six at a time, combined; the left and the right one each from the fold-out or the headband`.
   - Lines 289–303 still describe `0.3.4` as not touching the clock (`"it has not been tried on the goggles in this fork"`), `0.3.4-holdclock` as `"has not been tried on the goggles yet"`, and `0.3.4-nohb` / `-holdclock` / `-hold` as RAM-only test builds.
   - **Fix**: Update line 48 to reflect fold-out antennas only (four antennas combined), and collapse the four RAM-test bullets (`:289-303`) into a single accurate `0.3.5` release note describing the shipped flags (`TZ_HOLD_NOISY_LINES=1`, `TZ_CLOCK_FOLLOW=1`, `TZ_NO_HEADBAND=1`).

5. **[MINOR — Release Polish]** `host/web/src/lib/mod-th.ts:42`, `host/web/src/routes/+page.svelte:110`, `host/web/src/routes/about/+page.svelte:51` (origin: old fork).
   - `mod-th.ts:42` has an older English `description` key (ending in `Beta:`) that no longer matches `mod.json:8` (`Stable:`), and `mod-th.ts` has no Thai entry for the `/dev/mem` clock capability (`mod.json:29`), so the Thai web UI falls back to English for those strings.
   - The web home/about "latest update" and version history still reference `0.3.3`.
   - **Fix**: Update `mod-th.ts` keys and the web site's latest-update / version-history copy when publishing `0.3.5`.

6. **[NOTE — Upstream / Old Fork]** `mods/analog/hook/cp_mrc4.h:145-146` — GCC `-Wmisleading-indentation` warnings on `if (vr > 127) vr = 127; if (vr < -127) vr = -127;` (and `vi`) when compiled with w64devkit `gcc -Wall -Wextra` (origin: upstream).
   - Behavior is correct (both statements are intended to execute unconditionally in sequence), purely cosmetic.
   - **Fix**: Optional; split onto separate lines or ignore to stay close to upstream.

7. **[NOTE — This Change]** `mods/analog/view/view.c:587-599` — `fields_tell()` still computes `fm_cvbs_field()` and maintains `unknown` even when `TZ_NO_HEADBAND=1` unconditionally overwrites `len16 = HB_HOME` (origin: this change).
   - Harmless (trivial cost once per field, and `radio_fields()` receives `HB_HOME` as intended). Keeping the `if (TZ_NO_HEADBAND) len16 = HB_HOME;` one-liner keeps the fork diff minimal.

8. **[NOTE — Release Trade-off]** `mods/analog/test/torn_test.c` — Tests the default `TZ_HOLD_NOISY_LINES=0` behavior (origin: upstream + `46beb6ed`).
   - Because `torn_test.c` includes `fm_cvbs_demod.c` directly without `-DTZ_HOLD_NOISY_LINES=1`, it validates upstream's blanking-gated path rather than the shipped `TZ_HOLD_NOISY_LINES=1` path. Documented in `README.md:302-303`; not a bug, just worth remembering when reading test results.

---

## Detailed Check-by-Check Analysis

### 1. Does always sending `HB_HOME` keep both switches on the fold-outs and stop every look in all states?

**Yes.** Traced across every state and code path:

- **Stream start (`!resumed`)**: `run_iq_stream_packed()` (`hook/hook.c:1373-1390`) calls `pk_start()` (`hook/hook.c:1140-1141`), which calls `search_hold(600u)` and then `hb_reset()` (`hook/hook.c:641-651`). `hb_reset()` checks `REG32(L1C_SEARCH_BR) == L1C_SEARCH_HOLD` and calls `hb_switch(s, 0u)` for both sides, resetting `g_hb.h.on[0..1] = 0`, `g_hb.armed = 0`, `g_hb.looked = 0`, and `g_hb.m.fresh/from/to = 0`. Meanwhile `radio.c:535` sets `R.first.a[0] = CHUNK`, so the first request carries `a0 >> 16 == 0` (`HB_NONE`).
- **Before first field / no picture at startup / after stream restart (`g_fields.run != R.run`)**: `with_fields()` (`view/radio.c:457-463`) sends `HB_NONE` (0). In `hook/hook.c:952`, `hb_arm()` returns immediately on `g_hb.len16 == HB_NONE`.
- **Gapless gain change (`gain_set_gapless`)**: `view/radio.c:488` sends `ask(&more)` with `a[0] == CHUNK` (`HB_NONE`); L1C's new receive window selects fold-outs anyway (`hook/hook.c:613-614`), and the next chunk resumes sending `HB_HOME`.
- **Locked picture, flywheel off, flywheel unlocked, picture lost (`HB_FREE` path)**: `fields_tell()` (`view/view.c:597`) executes `if (TZ_NO_HEADBAND) len16 = HB_HOME;` *after* all branches (including `g_bad >= LOST_AFTER` which would otherwise set `HB_FREE`), so `radio_fields()` only ever receives `HB_HOME` (1).
- **CP offload off (`cp_on == 0`)**: `hook/hook.c:1395` forces `g_hb.len16 = HB_NONE`, and `hook/hook.c:1458` only calls `hb_arm()` when `cp_on` is true.
- **`stale` handling (`hook/hook.c:1396-1399`)**:
  ```c
  if (g_hb.stale) {
      g_hb.stale--;
      if (g_hb.len16 != HB_HOME && g_hb.len16 != HB_FREE) g_hb.len16 = HB_NONE;
  }
  ```
  `HB_HOME` is preserved through the `stale` countdown; `HB_NONE` remains `HB_NONE`. Neither arms a look.
- **`hb_arm()` (`hook/hook.c:949-970`) and `hb_switch()` / `fresh_from`**:
  - Because `g_hb.len16` is always `HB_NONE` or `HB_HOME`, `hb_arm()` always returns at line 952 or line 958 and **never reaches line 969 (`g_hb.armed = 1u`)**. Therefore `hb_tick()` (`hook/hook.c:1010`) always returns immediately and `hb_take()` / `hb_sum()` / `hb_look()` are completely unreachable.
  - Inside the `HB_HOME` branch (`hook/hook.c:953-959`), both switches are already on the fold-outs (`hb_pin(s) == 0`), so `if (hb_pin(s))` is **false**: `hb_switch(s, 0u)` is **not** called, `HB_PINS` is **not** written, no `dsb sy` runs, and `g_hb.m.fresh_from` / `g_hb.m.fresh` are **not** set. `hb_how()` (`view/headband.h:159-167`) always returns `HB_SMOOTH` (`CP_W_SMOOTH`), so no samples are dropped and CP MRC4 weights are never reset or frozen. (If anything external ever left a switch on the headband, `HB_HOME` would flip it back once and set `fresh` once, which is the right self-healing behavior.)
  - `hb_found(&g_hb.h, (int)s, 0u)` (`view/headband.h:134-138`) returns immediately on `if (h->on[side] == on) return;`.
- **`radio.log` headband fields**: `g_hb.looked` is always `0` and `g_hb.h.on` stays `{0, 0}`. `headband_heard()` (`view/view.c:511-525`) returns early at line 517 (`if (!r->looked && !changed) return;`), so `looks == 0` and `flight_report()` (`view/view.c:908`) cleanly omits the `| headband ...` clause.
- **HUD**: `heard()` (`view/view.c:720`) sets the headband bits to `0`. `g3h_ant_name()` (`view/g3_analog_hud.h:433`) always labels `A2`, `A3`, `R0`, `R1` (never `H2`/`H3`), and `g3h_draw_design4_goggles()` highlights `A2`/`A3` while leaving the headband arc dimmed.
- **CPU cost**: Because `g_hb.armed` remains `0`, `hb_arm()` is actually invoked on **every iteration** of `run_iq_stream_packed`'s `while (st.frames < frames)` loop (`hook/hook.c:1458`), not just once per field. However, the `HB_HOME` fast-return path is only 1 RAM read (`L1C_SEARCH_BR`), 2 MMIO reads (`HB_PINS`), 2 byte comparisons (`h.on[s] == 0`), and a return (~20–40 cycles per loop iteration, <0.01 cycles/sample at 8192 samples/frame). This is negligible and identical to upstream whenever `sync_flywheel` is off or unlocked.

### 2. Parity with `0.3.3` for antennas and antenna combiner

**Yes, functionally identical to `0.3.3`**, with one minor safety improvement:
- `git diff 887eb125~1..HEAD` confirms `view/antenna.h`, `view/mrc4.c`, and `view/pair.c` are completely untouched since `0.3.3`.
- In `hook/cp_mrc4.h`, the only change since `0.3.3` is `m->how` (`CP_W_SMOOTH` / `CP_W_KEEP` / `CP_W_FRESH`). With `TZ_NO_HEADBAND=1`, `how` is always `CP_W_SMOOTH` (0), executing the exact `0.3.3` weight-smoothing and combining path.
- All four modes — **Best one** (`IQP_FMT_PHASE8`), **Two combined** (`IQP_FMT_PH8X2`), **All four on ARM** (`IQP_FMT_IQ8X4`), and **All four on CP** (`IQP_FMT_IQ8_MRC4`) — behave identically to `0.3.3`.
- Improvement over `0.3.3`: `hb_reset()` (`hook/hook.c:1141`) explicitly forces both switches onto the fold-outs after `search_hold(600u)` in case O4's search left a switch on the headband.

### 3. Setting help texts in `mod.json`
Covered in Release Blocker #3 above (`mods/analog/mod.json:114`, `:197`, `:225`).

### 4. Release readiness & risk assessment of `TZ_HOLD_NOISY_LINES=1` + `TZ_CLOCK_FOLLOW=1` + `TZ_NO_HEADBAND=1`

- **Manifest & catalog checks** (`host/core/src/mod/manifest.ts`, `host/web/src/lib/mod-catalog.ts`):
  - `schema: 3`, `sdk: "^1.0.0"`, `platforms: { "zv902": "1.0.1600" }`, `maturity: "stable"`, config limits (14 fields, 0 string fields), and `home` fields all pass `validateManifest`.
  - **Must fix before release**: `version` (`"0.3.4-nohb"` -> `"0.3.5"`), `capabilities` line 29 (drop `"(this test build only)"`), `config` help texts (`:114`, `:197`, `:225`), `mods/analog/README.md` (`:48`, `:289-303`), and ideally `host/web/src/lib/mod-th.ts` + web site latest-update pages.
- **Risks of shipping this combination to everyone**:
  - **Clock follow (`TZ_CLOCK_FOLLOW=1`, `view/trim.c`)**:
    - *Protections*: Strictly gated on device-tree checks (`dji,clk-version`, `dji,no-change-rate`, register geometry, `FRACTION_ON`, current PLL frequency within `±200 ppm` of `dji,def-rate`), clamped to `±100 ppm` (`TRIM_MOST`), slewed at ≤1 ppm/refresh, restored on normal exit (`trim_close`) and on crash recovery / switch-to-digital (`service.c:157` `trim_back()`), and falls back cleanly if `/dev/mem` or DT validation fails.
    - *Residual risks*: `media0_pll` is shared with the DSI link reference, front camera clock, and second display path (`trim.c:4-5`). If the service itself is killed/crashes while analog is active, the PLL remains shifted (within ±100 ppm) until the next analog start or reboot. In this fork it has only been flight-tested on one NTSC setup so far (PAL and higher-drift cameras rely on `pace_test` and upstream testing).
    - *Maturity*: `"stable"` is consistent with upstream `0.6.0` (which ships `trim.c` as `stable`), provided the `0.3.4-nohb` RAM test flight is also clean.
  - **Held noisy lines (`TZ_HOLD_NOISY_LINES=1`, `view/fm_cvbs_demod.c:1218`)**:
    - *Benefit*: Materially reduced grain in the Owner's `0.3.4-holdclock` flight (p50 5.15 / p99 8.61 vs 6.04 / 11.69 on `0.3.4`).
    - *Residual risk*: On transmitters with unusually high FM deviation, bright skies or bright lamps can trigger `noise_stretch > 2` and briefly hold 1–2-frame-old horizontal strips (the reason upstream added `blank_steps` gating). Acceptable and already documented in `README.md:302-303`.
  - **No headband (`TZ_NO_HEADBAND=1`, `view/view.c:597`)**:
    - *Benefit*: Eliminates 60 looks/s and 4–13 switch changes per 10 s (which showed ~0.0 dB median gain in `radio_0.3.4-holdclock_flight.log`) and isolates whether headband switching caused the clustered 1-frame noise spikes.
    - *Residual risk*: Low; matches `0.3.3` antenna behavior. Users do not get rear-headband diversity when facing away from the quad.

### 5. Independent C Test Results (w64devkit `gcc`, built in scratch folder outside repo)

All 12 compiled C tests **PASSED** (exit code 0):
- `headband_test.c` — `headband: ok`
- `pace_test.c` — `ok` (NTSC/PAL + window NTSC/PAL, clock follows)
- `video_test.c` — `video: ok`
- `cp_mrc4_test.c` — `cp_mrc4: ok (4-ant gain 6.85 dB)` (with `-Wmisleading-indentation` warnings in `cp_mrc4.h:145-146`)
- `antenna_test.c` — `ok`
- `torn_test.c` — `ok` (compiled with default `TZ_HOLD_NOISY_LINES=0`)
- `gain_test.c` — exit 0
- `fastgain_test.c` — `ok`
- `despike_test.c` — exit 0
- `iqlp_test.c` (+ `view/iqlp.c`, `view/mrc4.c`) — `iqlp: ok`
- `mrc4_test.c` (+ `view/mrc4.c`) — `mrc4: ok`
- `pair_test.c` (+ `view/pair.c`) — `pair: ok`

**NOT RUN**:
- `./tg dev build` / Android NDK cross-compilation of `analog_view`, `radio_hook.bin`, `cp_hook.bin` (read-only review; did not modify repo or run build scripts).
- TypeScript test suites (`mods/analog/test/*.test.ts`, `host/web/test/*.test.ts`, `host/cli/test/*.test.ts`).
- Linux/POSIX-dependent C tests (`hud_test.c`, `service_test.c`, `settings_test.c`, `picture_test.c`, `capture_test.c`, `clip_poll_test.c`, `entry_test.c`, `aircraft_switch_test.c`, `gfsk_test.c`, `later_test.c`, `movtime_test.c`, `spectrum_test.c`, `sync_test.c`, `colour_test.c`, `burst_gain_test.c`, `iqrec_test.c`, `offset_test.c`).
- On-device / ADB / USB / RAM-install flight tests.

---

PASS
