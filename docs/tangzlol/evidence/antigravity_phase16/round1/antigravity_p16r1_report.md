# Antigravity Review — Phase 16 Round 1: Tangzlol-FPV Mod analog 0.3.8 (`ea0cfb0f`)

Independent read-only review of `repo/` at `ea0cfb0f` (parent `8eb5e32f`, analog 0.3.7) against `upstream_v0.7.0/` and `upstream_analog_v0.6.0_to_v0.7.0.diff`. No repository files were modified.

## Checks Executed vs NOT RUN

- Executed (read-only):
  - `git log`, `git diff --stat 8eb5e32f ea0cfb0f`, `git diff --no-index` comparing `upstream_v0.7.0/` vs `repo/mods/analog/`.
  - Python file-list parity check between `upstream_analog_v0.6.0_to_v0.7.0.diff` (41 files) and `changes_8eb5e32f_to_ea0cfb0f.diff` (46 files).
  - Python parity check of `mods/analog/mod.json` vs `host/web/src/lib/mod-th.ts`, `host/web/lang/en.json`, `device/lib/ui/lang/th.txt`, and `device/lib/ui/lang_th.h`.
  - Full read/audit of `view/view.c`, `view/radio.c`, `view/radio.h`, `view/pace.h`, `view/trim.c`, `view/iq_pack.h`, `view/iqrec.h`, `view/gfsk.c`, `view/later.h`, `view/iqlp.h`, `view/picture.c`, `view/service.c` (lines 250–342), `view/fm_cvbs_demod.c` (relevant hunks and lines 1250–1500), `test/gfsk_test.c`, `test/iqrec_test.c`, `test/iqreplay.c`, `README.md`, `NOTICE`, `THIRD-PARTY-NOTICES`, and diffs of `mod.json`, `channels.c`, `contract.json`, `gen/tg_analog_contract.h`, `test/pace_test.c`, `test/service_test.c`, `test/settings_test.c`, `test/sync_test.c`, `test/picture_test.c`, `test/colour_test.c`, `test/iqlp_test.c`, `test/offset_test.c`, `test/chain.test.ts`, `test/ram_free.test.ts`.
- **NOT RUN**:
  - C unit tests (no Linux toolchain; `wsl.exe` has no distro installed, no `gcc`/`clang` on host).
  - `tsc` (`repo/node_modules` is not present in this checkout).
  - TS tests (not re-run; developer's output noted, not independently verified).
  - `./tg dev build` (not re-run).
  - Any runtime test on DJI Goggles 3 hardware (including sleep/wake, CP offload small pieces + `/dev/mem` twin mapping, `radio_direct` + `iqrec_parts`, 250 ppm clock trim, `TZ_HOLD_NOISY_LINES=1` with `steady_black`, and the 0.3.7/0.3.8 `dclock` reset fallback date set).

---

## Findings

### MAJOR

1. **[MAJOR] `iqrec_parts()` bounds check is bypassed and `radio.c` checks sample count instead of byte count**
   - **Location**: `mods/analog/view/view.c:835`, `mods/analog/view/iqrec.h:178`, `mods/analog/view/radio.c:460`, `mods/analog/view/radio.h:27-28`
   - **Origin**: merge / fork (`view.c:835`, `radio.h`) + upstream (`radio.c:460`)
   - **Detail**:
     - `view.c:835` calls `iqrec_parts(&r->u.h, r->body, iqrec_payload(&r->u.h))`. Passing the *computed* payload size as `have` turns `iqrec.h:178` (`len - (uint32_t)sizeof h <= have`) into a tautology, so `iqrec_parts()` trusts `r->u.h.n` unconditionally.
     - Upstream `radio.c:460` validates `f->u.h.n + sizeof f->u.h > bytes` (sample count) instead of byte count (`iqrec_payload(&f->u.h) + sizeof f->u.h > bytes`).
       - In `R.small` (CP offload, `IQP_FMT_IQ8_MRC4`, `bytes = IQP_SMALL_BYTES = 4096`, `IQP_SMALL_N = 2016`), `radio.c:460` allows `h.n` up to `4080`, for which `iqrec_payload(&h)` is `16 + 2 * 4080 = 8176` bytes — up to `4096` bytes past the end of the 4096-byte piece (and past the 32 KiB `R.twin[i]` mapping on the 8th piece of a URB when `take` is active).
       - In non-small mode (`IQP_FMT_IQ8X4`, `bytes = 32768`), `h.n` in `3967..8190` passes `radio.c:460` and gives `len <= IQREC_FRAME (65536)`, reading past `sizeof r->u.bytes` (32768). (`IQP_FMT_PH8X2` has the same shape: `4 + 2*n` vs `n`.)
     - **Lifetime check (separate from bounds)**: For well-formed frames, `r->body` lifetime under `radio_direct` IS valid during `view.c:835`: `radio.c:455` calls `lines_drop(c, IQP_SMALL_BYTES)` before `take(f)` at line 479, and `piece_done()` (which reaps and resubmits the URB at the 8th piece) runs at line 480 only after `take(f)` returns. When `!take` or `!c`, `r->body` points into `f->u.bytes + sizeof f->u.h`.
     - Triggering the out-of-bounds read requires a corrupted/malformed `h.n` from the radio USB link (on a healthy link, the hook emits `h.n <= 2016` / `3966` / `8182`) while `record_iq` / `-o` is active.
   - **Fix**:
     - Add `uint32_t body_len;` to `radio_frame_t` (`radio.h`), set in `take_frame()` (`radio.c`): for `R.small`, `IQP_SMALL_BYTES - sizeof(struct iqp_frame_hdr) - 32` (or `IQP_SMALL_BYTES - sizeof(struct iqp_frame_hdr)`); for non-small, `bytes - sizeof(struct iqp_frame_hdr)`.
     - Tighten `radio.c:460` to check the format's byte length (`iqrec_payload(&f->u.h) + sizeof f->u.h > bytes`, and `f->u.h.n <= IQP_SMALL_N` when `R.small`).
     - Pass `r->body_len` instead of `iqrec_payload(&r->u.h)` at `view.c:835`.

### MINOR

2. **[MINOR] `mod.json` capability and `README.md` understate the clock trim limit and step size**
   - **Location**: `mods/analog/mod.json:30`, `mods/analog/README.md:327,331,332`
   - **Origin**: upstream (`mod.json:30`, carried over) / merge (`README.md`)
   - **Detail**: Upstream v0.7.0 raised `TG_CLOCK_MOST_PPM` from `100` to `250` (`contract.json:39`, `gen/tg_analog_contract.h:32`, `view/pace.h:56`, `view/trim.h:11`) and `PACE_STEP` from `1.0` to `10.0` ppm/refresh (`view/pace.h:62`). `README.md:218` was updated to `250`, but `mod.json:30` (the user-facing capability disclosure) and `README.md:327,332` still say `100 millionths`, and `README.md:331` still says `one millionth a refresh at most`.
   - **Fix**: Update `mod.json:30` and `README.md:327,332` to `250` millionths, and `README.md:331` to `10` millionths a refresh.

3. **[MINOR] `TZ_HOLD_NOISY_LINES=1` also blocks `steady_black`'s level learning on bright/far-deviating clean-blanking lines**
   - **Location**: `mods/analog/view/fm_cvbs_demod.c:1376,1433`
   - **Origin**: fork + upstream interaction
   - **Detail**: With `TZ_HOLD_NOISY_LINES=1`, `blank_steps()` no longer caps `d->line_noise[y]` to `CLEAN_MOST` (2). Besides making `picture.c:839` hold those lines (intended), it leaves `d->line_noise[y]` at the raw `noise_stretch()` value, which can be `>= LEVEL_CLEAN_NOISE` (5). At `fm_cvbs_demod.c:1433`, `steady_black` requires `d->line_noise[y] < LEVEL_CLEAN_NOISE`, so bright-sky or high-deviation lines with clean blanking cannot teach `lv_sync`/`lv_blank`. If fewer than 26 of 525 lines pass, `lv_n` resets to 0 and falls back to `sync_h_ema`/`blank_ref`. Neither PR #14's `weak_field()` (uses `tip_noise[y]`, lines 1465–1466) nor PR #29's NTSC black (`SETUP` removed, lines 1643, 1647, 1673) is affected, and there is no double handling.
   - **Fix**: Acceptable trade-off if you want exact 0.3.3 holding behavior; otherwise store the uncapped noise separately (or pass a `blank_clean` bit) so `steady_black` can still learn from clean-blanking lines while `picture.c` holds them. Document this interaction in `README.md` if kept.

4. **[MINOR] `iqrec_parts()` now runs on the `RADIO_PRIO` (40) reader thread with small pieces**
   - **Location**: `mods/analog/view/view.c:835,840-853`, `mods/analog/view/radio.c:479`
   - **Origin**: merge
   - **Detail**: Previously `iqrec_frame()` ran on the `cleaner` thread (`PRIO_WORK = 36`). Under `cp_offload` + `radio_direct`, `iqrec_parts()` runs directly on the `radio` thread (`RADIO_PRIO = 40`), performing a 4064-byte copy into the 32 MiB pre-faulted ring (~31 MB/s) per small piece (every ~131 µs) while a recording is requested. `iqrec_parts()` itself is lock-free, allocation-free, and `iqrec_writer` is still spawned at normal priority (`view.c:1245-1246` runs before `first_in_line(PRIO_WORK)` at `view.c:1266`). Good design, but untested on goggles under the new cadence.
   - **Fix**: Verify `record_iq` with `cp_offload=1` on goggles (check `radio.log` for `lost`, `left_out`, and `late at the panel`).

5. **[MINOR] `gfsk_quiet()` failure paths call `gfsk_back(1)`**
   - **Location**: `mods/analog/view/gfsk.c:128-131`, `mods/analog/test/gfsk_test.c:175-180`
   - **Origin**: merge
   - **Detail**:
     - If `dji.gfsk_agent_service=0` fails or `agent_gone()` times out (`g_stubborn`), `gfsk_quiet()` returns `-1` after calling `gfsk_back(1)`, which invokes `dclock_after_gfsk()`. If a stale `date.pending` exists from 0.3.7, it triggers a detached `set-date --wait` even though `gfsk_quiet()` failed to quiet the module. (Harmless if the system clock is right, slightly surprising; `gfsk_test.c:175-180` asserts `g_pending == 0` but not `g_after`.)
     - If `dclock_pending()` runs at line 128 and `pin(TG_GFSK_RESET, "0")` fails at line 129, `date.pending` was already written even though the reset pin write failed, so `gfsk_back(1)` runs `set-date --wait` unnecessarily (safe unless the system clock is stale).
   - **Fix**: On the `agent_gone()` failure path, pass `0` (or keep `1` intentionally and document it as clearing a prior mark). If `pin(TG_GFSK_RESET, "0")` fails, leave `date.pending` only if reset might have occurred (or accept the extra set and note it).

6. **[MINOR] `flight_log()` 640-byte buffer can truncate `set` if headband logging is ever enabled**
   - **Location**: `mods/analog/view/view.c:949,1013-1048`, `mods/analog/view/later.h:24`
   - **Origin**: fork
   - **Detail**: Worst-case length of timestamp + base fields + `share` (with `headband` + `weak`) + `lat` + `late` + `set` is ~641 bytes, slightly above `line[640]` / `later.h`'s `text[640]`. With `-DTZ_NO_HEADBAND=1`, `looks == 0` so the headband substring is omitted (~115 bytes saved) and the line fits comfortably today.
   - **Fix**: Shorten wording slightly or widen `line` / `g_later.f[].text` if `TZ_NO_HEADBAND` is ever turned off.

7. **[MINOR] `iqrec_parts()` lacks direct unit coverage for split buffers and malformed headers**
   - **Location**: `mods/analog/test/iqrec_test.c`
   - **Origin**: fork
   - **Detail**: `iqrec_test.c` only calls `iqrec_frame()`, which passes a contiguous buffer. It does not directly test `iqrec_parts()` with separate `hdr` and `body` buffers or with `h.n` larger than `have` for `IQP_FMT_IQ8_MRC4` / `IQP_FMT_IQ8X4`.
   - **Fix**: Add a test block calling `iqrec_parts()` directly with non-adjacent buffers and truncated `have`.

8. **[MINOR] Minor SPDX / attribution gaps in pre-existing fork `dclock` files**
   - **Location**: `mods/analog/view/dclock.c:2-4`, `mods/analog/test/dclock_test.c`, `mods/analog/test/dclock.test.ts`
   - **Origin**: fork (pre-existing)
   - **Detail**: `view/dclock.c:3` says "changed for this fork in December 2026" without naming `Tangzlol_FPV` (though `view/dclock.h:2` and root `NOTICE` do). `test/dclock_test.c` and `test/dclock.test.ts` omit SPDX headers (unlike `test/iqrec_test.c` and `test/iqrec.test.ts`). All other fork-changed/added C/H files carry proper SPDX headers or follow upstream's convention (`channels.c`, `test/gfsk_test.c`, `test/service_test.c`).
   - **Fix**: Add `Tangzlol_FPV` to `dclock.c:3` and `// SPDX-License-Identifier: AGPL-3.0-or-later` to `test/dclock_test.c` and `test/dclock.test.ts` when convenient.

### NOTE

9. **[NOTE] `view/radio.c:490` omits `IQP_FMT_IQ8_MRC4` in non-small byte-length formula**
   - **Location**: `mods/analog/view/radio.c:490`
   - **Origin**: upstream
   - **Detail**: `(f == IQP_FMT_IQ8X4 ? n * 8u : f == IQP_FMT_PH8X2 ? n * 2u + IQP_PH8X2_PRELUDE : n)` falls through to `n` for `IQP_FMT_IQ8_MRC4`. Harmless while the hook only sends `IQ8_MRC4` in `R.small` mode, but should be added alongside the `radio.c:460` fix.

10. **[NOTE] Stale `date.pending` from 0.3.7 behaves safely, with the documented stale-clock caveat**
    - **Location**: `mods/analog/view/gfsk.c:120-142`, `mods/analog/view/dclock.h:60-61`
    - **Origin**: fork
    - **Detail**:
      - If 0.3.7 was killed leaving `RESET=0`, `pin_is(TG_GFSK_RESET, '1')` is false at `gfsk.c:125`, so 0.3.8 re-marks `date.pending` and runs `set-date --wait` on exit.
      - If 0.3.7 left `date.pending` across a normal sleep-path run in 0.3.8, `gfsk_quiet()` does not clear it, and `gfsk_back(1)` runs `set-date --wait` once on exit to apply the current system clock and clear the mark (if that stale mark followed a power-off in 0.3.7 analog where the goggles' clock was already wrong, the wrong system clock gets written — same documented limitation as `dclock.h:60-61`, not a regression).
      - On `wake fails` (`__system_property_set(AGENT, "1") != 0` or agent/module unresponsive), `date.pending` stays on disk for the next exit/host.
      - On viewer/service stop (`*stop != 0`), `service.c:327` calls `gfsk_back(0)`, keeping `date.pending` on disk.

11. **[NOTE] Pre-existing minor translation clutter in `host/web/src/lib/mod-th.ts`**
    - **Location**: `host/web/src/lib/mod-th.ts:43,81`
    - **Origin**: fork (pre-existing)
    - **Detail**: `mod-th.ts:43` is an old unused `analog` description string (line 59 holds the current one matching `mod.json`). `mod-th.ts:81` (`"5 GHz hotspot": "hotspot 5 GHz",`, network mod) is absent from `host/web/lang/en.json`. All new/changed 0.3.8 strings (`Calm weak picture`, `Steady black level` help, `Calm weak picture` help, `Temporal filter` help) match `mod.json`, `en.json`, `th.txt`, and `lang_th.h` exactly, with zero stale `en.json` entries and zero bad English values. `th.txt` and `lang_th.h` both have 248 matching pairs (`|` compiled to `\u200b`). `channels.c:369` `"Live"` matches `lang_th.h:77` `{ "Live", "สด" }` and avoids colliding with `lang_th.h:226` `{ "live", "มีผลทันที" }`.

12. **[NOTE] `test/torn_test.c` fails by design under `-DTZ_HOLD_NOISY_LINES=1`; `chain.test.ts` runs default**
    - **Location**: `mods/analog/README.md:321-322`, `mods/analog/test/chain.test.ts`
    - **Origin**: fork (documented)
    - **Detail**: Matches README documentation. Note also that `test/chain.test.ts` compiles without `-DTZ_HOLD_NOISY_LINES=1`.

13. **[NOTE] `view/pace.h` + `view/trim.c` + `G.gen` guard fit together cleanly**
    - **Location**: `mods/analog/view/view.c:106-138,354,440`, `mods/analog/view/trim.c:40-84`, `mods/analog/view/pace.h:56,62,198,231-245`
    - **Origin**: merge / upstream
    - **Detail**: `trim.c` derives all bounds from `TRIM_MOST` (`TG_CLOCK_MOST_PPM = 250`, no hardcoded `100`). In `pace_now()`, the `G.gen == gen` guard prevents a stale setting from calling `pace_set()`/`pace_started()` after `camera_rate()` or `field_end()` calls `pace_new()`, while the `else` branch keeps `G.p.h`/`G.p.v` accurate and resets `G.p.vsync = 0`. `G.p.lock` is set once before worker threads start. `G.p.trim`/`G.p.clock` are not cleared on `pace_new()`, matching upstream.

14. **[NOTE] `IQP_PROTO 3u` / `IQP_SMALL_*` compatibility**
    - **Location**: `mods/analog/view/iq_pack.h:36,107-109`, `mods/analog/view/iqrec.h:36-37`, `mods/analog/test/iqreplay.c:117-155`
    - **Origin**: upstream + fork
    - **Detail**: `.iqp` records `struct iqp_frame_hdr` + payload only (not `iqp_stats`), so the file format is unchanged by `IQP_PROTO 3u` / `iqp_stats.lat`. `IQP_SMALL_BYTES` (4096) and `IQP_SMALL_N` (2016) fit inside `IQREC_FRAME` (65536), `IQLP_MAX` (8192), and `iqreplay.c`'s buffer checks. No `host/` tool assumes the old layout or checks `IQP_PROTO`.

---

## Summary by Review Checklist

1. **Merge correctness**: All 41 files in `upstream_analog_v0.6.0_to_v0.7.0.diff` are present in `ea0cfb0f`. Comparing `repo/mods/analog/` to `upstream_v0.7.0/`, only 19 non-root files differ and every difference is an intentional fork change (`channels.c`, `mod.json`, `README.md`, `dclock.*`, `iqrec.h`, `iqreplay.c`, `gfsk.*`, `service.c`, `trim.c`, `fm_cvbs_demod.c`, `view.c`, and their tests). The 5 absent files (`.github/workflows/ci.yml`, `.gitignore`, `LICENSE`, `NOTICE`, `THIRD-PARTY-NOTICES`) live at monorepo root. `hook/*`, `view/radio.c`, `view/pace.h`, `view/iq_pack.h`, `view/picture.c`, `view/iqlp.c`, `view/offset.c`, `contract.json`, and `gen/tg_analog_contract.h` are byte-for-byte identical to `upstream_v0.7.0/`. No upstream lines were lost, doubled, or mis-merged in `view/view.c`, `view/gfsk.c`, `view/radio.c`, `view/pace.h`, `view/iq_pack.h`, or `hook/`.
2. **`view/view.c` (`r->body`, `gen`, RT threads, `trim.c`)**: `r->body` lifetime is valid during `iqrec_parts()`, but its bounds check is bypassed and `radio.c:460` checks samples instead of bytes (MAJOR #1). `G.gen` + `pace_started`/`pace_bound` and `trim.c` fit upstream cleanly (NOTE #13). `iqrec_parts()` now runs at `RADIO_PRIO` (40) during active recordings (MINOR #4).
3. **`TZ_HOLD_NOISY_LINES` vs PR #14 and PR #29**: No conflict or double handling with weak picture (`weak_field` uses `tip_noise`) or NTSC black (`SETUP` removed); minor interaction with `steady_black`'s `LEVEL_CLEAN_NOISE` check (MINOR #3).
4. **`view/gfsk.c` + `view/dclock.c`**: Sleep OK skips `dclock_pending()` and `set-date`; sleep fail -> reset marks before reset and sets after; wake fail leaves `date.pending`; killed in between leaves `date.pending` (atomic fsync+rename) and `gfsk_back(0)` preserves it; stale 0.3.7 mark handled safely (NOTE #10). Minor quirk on `gfsk_quiet()` failure calling `gfsk_back(1)` (MINOR #5).
5. **`IQP_PROTO 3` / sample constants**: No fork code or host tool assumes the old layout (NOTE #14).
6. **C tests / `tsc`**: **NOT RUN** (no Linux `gcc`/WSL, no `node_modules`). Reading the diffs shows no obvious compile blockers in `gfsk_test.c`, `service_test.c` (`gfsk_back(int)` matches `gfsk.h`), `pace_test.c`, `settings_test.c`, `sync_test.c`, `picture_test.c`, `colour_test.c`, `iqlp_test.c`, `offset_test.c`, `ram_free_test.c`, or `chain_test.c`. `torn_test.c` fails by design with `-DTZ_HOLD_NOISY_LINES=1` (README). `iqrec_test.c` does not directly cover split `iqrec_parts()` calls (MINOR #7).
7. **Web/Thai strings**: Exact match for all new/changed 0.3.8 entries across `mod.json`, `mod-th.ts`, `en.json`, `th.txt`, and `lang_th.h`; `channels.c` `"Live"` matches `lang_th.h`. Pre-existing clutter noted (NOTE #11).
8. **License / credit**: Root `LICENSE`, `NOTICE`, and `THIRD-PARTY-NOTICES` (incl. OpenDJI and Noto Sans Thai) intact; `README.md` credits upstream v0.7.0 and all contributors including `tinkerglass-mod-clock`. Minor SPDX/name gaps in pre-existing `dclock` files (MINOR #8).
9. **Release readiness**:
   - **(a) Test page for a hardware test**: **Nothing stops it.** On a healthy USB link, MAJOR #1 will not trigger; deploy to a test page and verify v0.7.0 sleep/wake, CP offload small pieces + `/dev/mem` twins, `radio_direct` + `record_iq`, `TZ_CLOCK_FOLLOW=1` at up to 250 ppm, `TZ_HOLD_NOISY_LINES=1` with `steady_black`, and (if reproducible) the `dclock` reset fallback.
   - **(b) Live site**: **STOP / do not push to live yet.** Fix MAJOR #1 (`view.c:835` + `radio.c:460` + `radio.h` `body_len`), update `mod.json:30` and `README.md:327,331-332` (MINOR #2), run the Linux C tests and `tsc`, and complete the goggles hardware test first.

CONDITIONAL PASS
