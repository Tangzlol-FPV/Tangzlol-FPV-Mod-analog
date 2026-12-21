# Antigravity Review — Phase 16 Round 5: Tangzlol-FPV Mod 0.3.8 (`dfcda6a0`)

Independent read-only review of `repo/` at `dfcda6a0082ea9a2f5fd25d40dbd0631d99d9ee5` (`dfcda6a0`), `changes_ef5d927a_to_dfcda6a0.diff`, and `flight_2026-12-21_excerpts.txt`. No repository files were modified (`git status --short` clean), nothing was installed, and no device/USB/deploy commands were run.

## Checks Executed vs NOT RUN

- **Executed (read-only)**:
  - Verified `git diff --stat 988be8fc..ef5d927a` (3 evidence files under `docs/tangzlol/evidence/antigravity_phase16/round4/` only; mod code identical to `988be8fc`) and `git diff --stat ef5d927a..dfcda6a0` (matches `changes_ef5d927a_to_dfcda6a0.diff`: 3 files, +4/-4).
  - Read `host/web/src/routes/+page.svelte`, `host/web/src/routes/about/+page.svelte`, `host/web/src/routes/+layout.svelte`, `host/web/lang/en.json`, `host/web/lang-overlay.ts`, `host/web/build-tangzlol.sh`, `host/web/build-tangzlol-test.sh`, `host/web/wrangler.tangzlol.jsonc`, `host/web/src/lib/site.ts`, `host/web/vite.config.ts`, `mods/analog/mod.json`, `mods/analog/README.md`, `device/lib/ui/draw.c` (lines 1-120, 1295-1330), `device/lib/ui/test/fork_version.test.ts`, `device/runtime/tgd/clock.c`, `mods/analog/view/view.c` (lines 1-520, 690-780, 970-1060), `mods/analog/view/pace.h`, `mods/analog/view/gfsk.c`, `mods/analog/view/service.c`, `mods/analog/view/dclock.h`, `mods/analog/view/dclock.c`, `mods/analog/view/fm_cvbs_demod.c` (lines 595-715, 1450-1480), `NOTICE`, `THIRD-PARTY-NOTICES`, `package.json`, `docs/tangzlol/DEPLOY.md`, and Round 4's report.
  - Verified `en.json` across all 100 source files and 48 file sections with Node `v24.20.0` (0 missing, 0 stale, 0 indentation/tag/expression/leftover-Thai errors).
  - Ran `node --test --test-force-exit host/web/test/lang-overlay.test.ts device/lib/ui/test/fork_version.test.ts`: **4/4 pass, 0 fail, 0 skipped**.
  - Verified every numeric claim in `flight_2026-12-21_excerpts.txt` with a Node script.
- **NOT RUN**:
  - `host/web/test/site.test.ts` (attempted; fails with `ERR_MODULE_NOT_FOUND: Cannot find package 'fflate'` because `node_modules/` is absent).
  - `tsc --noEmit` / `pnpm typecheck`, full `host/web` suite (75 tests reported by developer), and `./tg web --build` (`node_modules/` absent; nothing installed).
  - Linux C tests (Windows host only).
  - Any hardware / goggles / adb / live-site test.

---

## 1. New Wording (Thai and English)

Files changed in `dfcda6a0`: `host/web/src/routes/+page.svelte:98`, `host/web/src/routes/about/+page.svelte:41`, `host/web/lang/en.json:903,978`.

- **Thai** (both `.svelte` files match identically after trimming):
  > `ยังไม่รู้: รุ่น 0.3.8 บินทดสอบบนแว่นแล้ว 1 เที่ยว ราว 3 นาทีครึ่ง เมื่อ 21 ธันวาคม 2026 กับแว่น กล้อง NTSC และ VTX ชุดเดียว log ของแว่นแสดงว่าภาพจับจังหวะได้ตลอดเที่ยว และวันที่ของคลิปถูกต้อง การตั้งวันที่กลับเข้าโมดูลยังไม่เคยเห็นทำงานบนแว่นจริง (ในรอบที่ตรวจ โมดูล 2.4 GHz หลับได้ตามปกติ) และกล้อง PAL ยังไม่ได้ทดสอบ`
- **English** (`en.json:903` and `en.json:978` match identically after trimming):
  > `Not known yet: our 0.3.8 has been flown on goggles once, about three and a half minutes, on 21 December 2026, with one set of goggles, NTSC camera and VTX. The goggles' log shows the picture in sync for the whole flight, and the clip's date is right. Setting the date back into the module has still never been seen to run on real goggles (in the session we checked, the 2.4 GHz module went to sleep as usual), and a PAL camera has not been tested.`

**Statement-by-statement verification against `flight_2026-12-21_excerpts.txt`**:
- **"0.3.8 ... flown on goggles once"**: `session` shows `mode=boot healthy=1 dir=v0.5.0-dev-ef5d927a-f4e0fa9b` (line 3), and `ef5d927a` has identical mod/UI code to `dfcda6a0`. Note that the `session` snippet itself is undated, so attribution to the flight boot relies on the developer's report.
- **"about three and a half minutes"**: `DJI_0549.MOV` ran `10:33:08.642Z` to `10:36:41.082Z` (`212.440 s` wall; `12719` frames at `60000/1001` = `212.20 s`, `mvhd` duration `212.2 s`) — 3 min 32 s. Meanwhile `radio.log` shows `synced=100%` from `17:32:20` to `17:36:20` (25 ten-second windows, ~4 min 10 s). Not overstated.
- **"on 21 December 2026, with one set of goggles, NTSC camera and VTX"**: Supported (`60000/1001` in `tinkerglass.log:60`, `fields/s=59.9-60.0`).
- **"The goggles' log shows the picture in sync for the whole flight"**: Supported across `17:32:20`-`17:36:20` (25 windows: `synced=100%`, `noise=0.1%` except `0.2%` at `17:33:30`, `decoder 0.00%`, `ring 0.00%`, `pauses 0`, `restarts 0`, `missed 0.0%`). Small precision caveat: recording continued until `17:36:41`, ~20 s after the abrupt `-38 -> -92 dB` drop at `~17:36:20.6` (`17:36:30`: `synced=6%`, `17:36:40`: `synced=0%`). That abrupt drop strongly indicates VTX unplug/power-off after landing, though the excerpts alone cannot prove it was not a 20 s signal loss before stopping recording.
- **"and the clip's date is right"**: Supported for `DJI_0549.MOV` (`mvhd` creation `2026-12-21 10:33:09 UTC`, file time `2026-12-21 17:36 local`, no `clock: was` lines on either boot of `2026-12-21`; last one was `2026-12-18T10:28:28Z`). It does **not** overstate the `dclock` fix.
- **"Setting the date back into the module has still never been seen to run on real goggles (in the session we checked, the 2.4 GHz module went to sleep as usual)"**: Accurately scoped to "in the session we checked" (the `20:15` boot, not the overwritten `17:30` flight boot). Note the caveat in Finding 6: `service: the 2.4 GHz module is quiet` is printed for both sleep and held-reset (`service.c:287`, `gfsk.c:123,129`), so identifying the sleep path relies on the absence of `gfsk: the module ...; held in reset` in an untruncated `service.log`. Independently, the `20:15` boot (`13:15:08Z`) started 2 h 44 m after `17:36:41` with no `clock: was` line, corroborating that the module's clock kept running across the power-off after the flight.
- **"and a PAL camera has not been tested"**: Supported.
- **No overstatement on reception, sync, or delay**: No new claims were added about reception quality, measured latency, or `dclock` working. The preceding "Result" bullet still attributes the `~2 ms` / `~27 ms` figures to tinkerglass and says we have not measured them ourselves.
- **Thai/English parity**: Identical meaning clause for clause (`รุ่น 0.3.8` / `our 0.3.8` matches the prior wording convention).
- **Exact `en.json` keys**: Verified — every Thai line in both `.svelte` files (and across all 100 scanned source files) has its exact key in `host/web/lang/en.json`; `lang-overlay.test.ts` passes 3/3.

---

## 2. The Flight Excerpts (`flight_2026-12-21_excerpts.txt`)

Nothing in the excerpts argues against putting 0.3.8 on the live site:

1. **Panel peaks of `17.9`-`18.0 ms` and `late at the panel`**:
   - Mechanism verified in `mods/analog/view/view.c:287-292` and `mods/analog/view/pace.h:116-125`: when a row group misses the `0.4 ms` (`PACE_AHEAD_SMALL`) deadline (`over > 0`), `pace_wait()` wraps by one NTSC field period (`1001/60000 = 16.683 ms`), turning `1.3 ms` into `1.3 + 16.68 ≈ 17.98 ms` (`17.9` or `18.0`).
   - Exact correlation: all 6 synced windows with `0` late clear fields have `max <= 1.4 ms`; all 14 synced windows with `1`-`2` late clear fields have `max` in `{17.9, 18.0}`.
   - Totals: `18 / 14985 = 0.120%` of clear fields across all 25 synced windows (`17:32:20`-`17:36:20`), or `18 / 11988 = 0.150%` across the 20 recording windows (`17:33:10`-`17:36:20`), `67` row groups total, worst lateness `0.62 ms` (`17:35:10`), most groups `24` (`17:34:30`). This sits right inside upstream's documented expectation (`mods/analog/README.md:220`: 1-3 fields in 1000, i.e., `0.1%`-`0.3%`). `missed 0.0%` rounds `67` groups over tens of thousands of row groups (`view.c:289`: `w > pace_period(&G.p) - 2000`).
   - Worth watching (not blocking): all 18 late clear fields occurred during recording (`17:33:10`-`17:36:20`), versus `0 / 2997` pre-recording (`17:32:20`-`17:33:00`). Could be SD-card recording load, gain changes/flight motion, or small sample size (50 s pre-record).
2. **Lines from `17:36:30` to `17:39:10` (after signal ends)**:
   - `17:36:30` (`t=320`): signal ended ~`0.6 s` into the window (`35` clear fields, then `30` noisy fields before `g_learn` turned off at `g_bad == 30`, `view.c:448`).
   - `17:36:40`-`17:39:10`: pure snow (`signal_db=-90..-93`, `noise=28.2%-28.6%`, `fields/s=56.6-56.7`). Because free-run noise fields (`~17.64 ms`) drift continuously against the `59.94 Hz` (`16.68 ms`) panel refresh, `w` samples `[0, 16.68 ms]` uniformly: mean `8.9-9.0 ms`, max `17.4-17.7 ms`, and `missed 11.7%-12.3%` (matching `2.0 / 16.68 = 11.99%`). Visually meaningless static; `decoder 0.00%`, `ring 0.00%`, `pauses 0`, `restarts 0`, `hook 4.8`, `usb 0.0` all stayed clean for 3 minutes of no signal.
3. **`weak=` counts**:
   - `weak=254` after `17:36:30` is simply the saturated maximum histogram bin (`b=63`, `4*63+2=254`, `fm_cvbs_demod.c:619-620`) during no signal.
   - Four synced lines had nonzero `weak`: `17:33:50` (`weak=10`, `-76 dB`, `gain=35`), `17:35:10` (`weak=14`, `-73 dB`, `gain=35`), `17:36:00` (`weak=14`, `-50 dB`, `gain=13`, `gain changes 128`), `17:36:20` (`weak=10`, `-38 dB`, `gain=3`, `gain changes 55`).
   - `WEAK_ON` is `14` and hysteresis holds down to `14 * 3 / 4 = 10` (`fm_cvbs_demod.c:610,623`). At `10`-`14`, `comb_fir` stays equal to `comb_eq`, `wk_core` is `0` (C truncation toward 0), `wk_tip` is `256`, and only minimal `weak_chroma` smoothing (`wk_across=2, wk_down=1`) runs. At `-50` / `-38 dB` (`signal_db` is only the single last frame's peak), a brief multipath dip or AGC step on the prior field likely tripped the threshold. Benign; worth keeping an eye on.
4. **Other positives**:
   - `panel set 3365x1178 clock follows, 3 tries, off -0.1 ms, warm 0.0 ppm` locked cleanly and never reset or fell back to `whole fields`.
   - Zero `headband` telemetry lines appear anywhere in `radio.log`, confirming `TZ_NO_HEADBAND=1` kept the headband switches off on real hardware (`view.c:1027`).
   - `movtime` corrected `DJI_0549.MOV` cleanly (`212.20 s, was 216.20`).
   - `fastgain` handled up to `204` gain changes/10 s (`17:34:50`) with `0` restarts and `0.00%` sample loss.

**Developer summary discrepancies** (see Finding 3): the summary said `radio.log` in `17:33:08`-`17:36:41` had `synced 100%, noise 0.1%`, whereas `17:33:30` had `noise=0.2%`, and `17:36:30`-`17:36:40` (last ~20 s of the recording) were post-signal snow.

---

## 3. Flight-Test Gate and Open Items for the Live Site

- **Lift the flight-test gate?** **Yes**, for the primary NTSC + 2.4 GHz-sleep path. One clean 212 s recording (~4 min 10 s synced, 0 loss/pauses/restarts, clean clock-follow lock, clean clip date, headband switches off, 2 h 44 m power-off clock continuity) matches or exceeds the evidence bar used when 0.3.5 went live (`docs/tangzlol/DEPLOY.md:106-112`).
- **Open items and whether each should block the live site or be stated on it**:
  1. **Linux C tests — still NOT RUN (Round 4 live-site gate)**: **Should remain an open gate before live deploy (run once on Linux/WSL/CI without pushing tags or `main`, or have the Owner explicitly waive it)** — `dclock_test.c`, `gfsk_test.c`, `service_test.c`, and the analog C tests have never been run for 0.3.8.
  2. **`dclock` held-reset + set-date fallback never observed on real goggles**: **State on live site** (already done). Should **not** block live deploy because the primary sleep path works.
  3. **PAL camera untested**: **State on live site** (already done). Should **not** block live deploy (same as 0.3.5).
  4. **Single short flight (~3.5 min rec / ~4 min 10 s synced), one hardware set, no weak-signal edge flight below `-76 dB`, no `10 MHz` / `Native 2x` / `16:9` / `cp_offload=off` / O4 switch-back check in the excerpts**: **State on live site** (single flight, duration, and single NTSC set are already stated). Should **not** block live deploy.
  5. **Heading still says `(รุ่นทดสอบ)` / `(test version)`**: **Keep it.** It matches the fork's convention (`0.3.5`, `0.3.3`, and the top banner) and is accurate while items 1-4 remain open.

---

## 4. Live-Build Readiness Check (`repo/` at `dfcda6a0`)

- **`host/web/build-tangzlol.sh`**: Clean for live builds. Enforces `VITE_TZ_REPO` (AGPL) and clean working tree; builds Thai at `/TinkerGlassModTangzlolFPV` and English at `/TinkerGlassModTangzlolFPV/en` from the identical `tinkerglass.zip` (`cmp` at line 33); keeps `VITE_TZ_API` enabled for the tester count; leaves `VITE_TZ_TEST` empty so no test banner or `noindex` tag is emitted. Remember to push `dfcda6a0` (or the final commit) to `tangzlol/main` first (see Finding 7).
- **Versions**: `mods/analog/mod.json:6` (`"0.3.8"`) and `device/lib/ui/draw.c:700` (`TZ_FORK_VERSION "0.3.8"`) match and pass `fork_version.test.ts`; `package.json:4` is `"0.5.0"` (matches the `"บนฐาน tinkerglass 0.5.0"` copy).
- **`NOTICE`, `THIRD-PARTY-NOTICES`, credits**: `NOTICE:1-35` preserves Tangzlol_FPV, tinkerglass/Zuim, `toolya — https://toolya.dev`, and `natartos` notices; `THIRD-PARTY-NOTICES:479-603` includes OpenDJI (MIT) and Noto Sans Thai (SIL OFL 1.1); `about/+page.svelte:86-95` credits Zuim, MacieGx, yi5, LAP87, grom-labs (`toolya — https://toolya.dev`, `natartos`), and references `NOTICE` and `THIRD-PARTY-NOTICES`. (See Findings 2 and 6 for minor polish items.)

---

## 5. Findings

**Counts: 0 BLOCKER, 0 MAJOR, 2 MINOR, 6 NOTE.**

1. **[MINOR] Stale "not yet flown" statement in `mods/analog/README.md`**
   - **Location**: `mods/analog/README.md:315`
   - **Detail**: Still reads `(0.3.8 on upstream's v0.7.0, not yet flown)`. Does not affect web builds, but is stale in the shipped source/docs after the 2026-12-21 flight.
   - **Fix**: Update to note the single 2026-12-21 NTSC flight (leaving `README.md:349` noting the reset/set-date path is still untested on goggles).

2. **[MINOR] Footer `toolya` attribution uses ASCII hyphen instead of em-dash (pre-existing)**
   - **Location**: `host/web/src/routes/+layout.svelte:164`, `host/web/lang/en.json:813`
   - **Detail**: Renders `toolya - https://toolya.dev` rather than the exact `"toolya — https://toolya.dev"` quoted in `NOTICE:21` (which `about/+page.svelte:91` matches).
   - **Fix**: Change `-` to `—` in both `+layout.svelte:164` and `lang/en.json:813`.

3. **[NOTE] Developer summary slightly misstated the `17:33:08`-`17:36:41` radio.log span**
   - **Location**: `flight_2026-12-21_excerpts.txt:19,37-38` (summary vs excerpts)
   - **Detail**: Inside the recording window, `17:33:30` had `noise=0.2%` (not `0.1%`), and `17:36:30`-`17:36:40` were post-signal snow (`synced=6%`/`0%`, `-92`/`-93 dB`). The website wording itself (`+page.svelte:98`, `about/+page.svelte:41`, `en.json:903,978`) is defensible assuming the VTX was unplugged after landing at `~17:36:20.6`.
   - **Fix**: None required; optionally verify/record that the VTX was unplugged after landing, or clarify "ตลอดช่วงที่มีสัญญาณ" ("while the signal was on") if wanted.

4. **[NOTE] `panel max 17.9-18.0 ms` happened in 14 of 20 recording windows (0 of 5 pre-recording)**
   - **Location**: `flight_2026-12-21_excerpts.txt:12-36`, `mods/analog/view/view.c:287-292`, `mods/analog/view/pace.h:39-40,116-125`
   - **Detail**: `18 / 11988 = 0.150%` of clear fields during recording (`0.120%` across all 25 synced windows), max `0.62 ms` late, `24` row groups at `17:34:30`. Expected single-refresh wrap (`+16.68 ms`), within `README.md:220`'s `0.1%`-`0.3%`.
   - **Fix**: No change required; compare with a non-recording flight if investigating whether SD-card writes contribute to late rows.

5. **[NOTE] `weak=10` / `14` triggered briefly at `-50 dB` and `-38 dB`**
   - **Location**: `flight_2026-12-21_excerpts.txt:21,29,34,36`, `mods/analog/view/fm_cvbs_demod.c:610,623,632-657`
   - **Detail**: `weak=14` (`17:36:00`, `-50 dB`, `gain changes 128`) and `weak=10` (`17:36:20`, `-38 dB`, `gain changes 55`) are right at `WEAK_ON=14` / hysteresis `10`, causing at most mild `weak_chroma` (`wk_across=2, wk_down=1`).
   - **Fix**: No blocker; keep in mind when evaluating `weak_picture` sensitivity on future flights.

6. **[NOTE] `service.log` evidence is indirect for the sleep path, and flight boot's log was overwritten**
   - **Location**: `flight_2026-12-21_excerpts.txt:77-78`, `mods/analog/view/service.c:287`, `mods/analog/view/gfsk.c:123-129`
   - **Detail**: `"service: the 2.4 GHz module is quiet"` is printed on both sleep and held-reset paths; only the absence of `"gfsk: the module ...; held in reset"` in an untruncated `service.log` distinguishes them. `date.pending` / `date.status` were not included. The `20:15` boot occurring 2 h 44 m after `17:36` without a `clock: was` line strongly corroborates sleep keeping the clock alive.
   - **Fix**: On future tests, check `date.pending` / `date.status` as well, and copy `service.log` before rebooting if verifying a specific flight boot.

7. **[NOTE] `build-tangzlol.sh` does not check that `HEAD` is pushed; minor credit/metadata notes**
   - **Location**: `host/web/build-tangzlol.sh:4,15-16`, `mods/analog/mod.json:19`, `host/web/src/routes/about/+page.svelte:88`, `host/web/src/routes/+layout.svelte:62`
   - **Detail**: Unlike `build-tangzlol-test.sh:22`, `build-tangzlol.sh` does not enforce `git branch -r --contains "$HEAD"` (must push `tangzlol/main` — not `main` or `v*` tags — before deploying for AGPL §13). Also: `mod.json:19` carries upstream's `"maturity": "stable"` alongside the web's `(รุ่นทดสอบ)` heading; `about/+page.svelte:88` omits `dmitrii-galantsev` (properly credited in `README.md:445`, `dclock.c:2-4`, `dclock.h:11-14`); and `+layout.svelte:62` (test-page banner only, not rendered on live site) still says `"ยังไม่ได้ลองบนแว่นและยังไม่ได้บินทดสอบ"`.
   - **Fix**: Verify `HEAD` is pushed before running `build-tangzlol.sh`; other items optional.

8. **[NOTE] Open verification items not executed in this review**
   - **Location**: Round 4 gate & review environment
   - **Detail**: Linux C tests, `tsc --noEmit`, `site.test.ts` / full `host/web` suite, `./tg web --build`, and post-analog O4 switch-back on `0.3.8` were NOT RUN / not present in the excerpts.
   - **Fix**: Run Linux C tests (and host checks on a workspace with `node_modules/` installed) before unconditional live release, or obtain explicit Owner acceptance of the open Linux C test gate for a `(test version)` live deploy.

---

## 6. Verdict

The `dfcda6a0` wording is accurate and matched across Thai, English, and `en.json`, and the 2026-12-21 flight lifts the Round 4 flight-test gate for the primary NTSC / 2.4 GHz-sleep path (with `dclock`, PAL, and single-flight limits clearly stated on the site and `(รุ่นทดสอบ)` retained). Verdict is `CONDITIONAL PASS` because Round 4's Linux C test gate remains NOT RUN (and `tsc --noEmit`, `site.test.ts`/full `host/web` tests, and `./tg web --build` could not be run in this environment).

CONDITIONAL PASS
