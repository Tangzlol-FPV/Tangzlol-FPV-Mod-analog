# Review: Phase 22 Round 2 — Tangzlol-FPV Mod analog 0.4.0-b1 (`6b542543`)

Scope: independent, read-only review of commit `6b542543` vs round 1 (`b2152be2`) and base `534c1901` (`0.3.9-b5`).
No repo files modified, no packages installed, no `adb`/USB/push/deploy. All builds and tests ran in `C:\Users\thani\.gemini\antigravity\brain\8f46dadf-7566-4e96-b2a3-e268247d0e2d\scratch\p22r2\` using `C:\Users\thani\tools\w64devkit\bin` (GCC 16.2.0, gdb, Python) and `C:\Users\thani\tzmod-iq\good_R8_60s.iqp` (read-only).

## Verification summary

| Check | Status | Result |
|---|---|---|
| `null4_test` (`-O2 -Wall -Wextra -Werror -std=gnu11`) | RUN | `null4: ok` (exit 0) |
| `null4_test` (`-fsanitize=undefined -fsanitize-undefined-trap-on-error`) | RUN | `null4: ok` (exit 0) |
| `mrc4_test` | RUN | `checksum 34bd85cb`, `mrc4: ok` (matches base `534c1901`) |
| `iqlp_test` (with `mrc4.c`) | RUN | `checksum e8c2f75e`, `iqlp: ok` (matches base `534c1901`) |
| `iqreplay` build, no-arg usage, `-x 0`/`-x 1` on `test2tx.iqp` & 1 s gap `test2tx_gap.iqp` | RUN | Exit 2 usage; `-x 0`: 17/49 clear (2.24% noise); `-x 1`: 47/48 clear (0.04% noise); gap `-x 1`: 46/49 clear, `turned 2` |
| Custom edge tests (`edge_test_r2`, `edge_test_r3`, `edge_test_r4`, `trace_r5_r6`, `gap_and_stale`, normal + UBSan + `gdb`) | RUN | Verified F2, F4, F6, F7, F8(`share`), F9 fixes; found new issues N1–N5 below |
| `nullsim` fresh-seed matrix (49 cases, seeds `9001..9004` + `20001..20004`, incl. `nullsim_nofw` & `nullsim_lag`) | RUN | Verified F1 & F3 fixes; reproduced 2TX `anew`/burst failures & `nullsim.c:194` static-scene misattribution |
| `en.json` key check, `mod.json`, `mod-th.ts`, `th.txt` UTF-8, SPDX, `README.md` vs `results_*.txt` | RUN | 0 missing keys; clean UTF-8; SPDX present; table numbers match |
| `b2152be2` baseline re-run of new `null4_test` | NOT RUN | Only `changes_b2152be2_to_6b542543.diff` was provided (not a git checkout) |
| `settings_test`, `tsc`, full 441-test suite / `pnpm test` | NOT RUN | No Linux headers / Node / pnpm in this environment |
| NDK arm64 build, Clang NEON execution, CPU cost measurement | NOT RUN | No Android NDK / goggles in this environment |
| Real goggles, live radio, PAL camera, real Wi-Fi, 6-min wrap run, flight | NOT RUN | Goggles not connected |

---

## Round 1 findings status

| R1 ID | Status | Evidence |
|---|---|---|
| F1 (solo + bursts + >3.3 s anew) | **FIXED** (see N1 for gap/`STALE` edge) | 8 seeds (`9001..9004`, `20001..20004`): `99.0%` (worst `99%`, med `24.3 dB`, 10% `21.1 dB`) vs MRC `78.1%` (`69%`); harder solo cases below all beat MRC decisively |
| F2 (`m->doubt` after `two -> 0`) | **FIXED** (see N3 for `m->tried`) | `T1`: `doubt=0 trying=0 tried=0 known=1` |
| F3 (30 ns receiver skew) | **IMPROVED** (hardware still unmeasured) | 8 seeds, orig meas: `16.6 -> 14.5 dB` (`-2.1 dB` vs `-4.3 dB` in R1), `99.8%` (`98%`); fractional-delay meas (`nullsim_lag`): `10 ns` `+0.1 dB`, `20 ns` `-0.3 dB`, `30 ns` `-0.7 dB` med / `-1.3 dB` 10% (`99.8%`), `40 ns K3` `+0.1 dB` |
| F4 (`cam[1]`/`cam[2]` wrap zombie) | **FIXED** (see N4 ordering nit) | `T3a` (11 s): `told=3,0,0`; `T18` (stepped 285 s): `told=0,0,0`; `R2` (2^32 wrap, ours first): `bad9=0/1276` |
| F5 (stale `g_our_lines` on live toggle) | **FIXED** | `view.c:580, 656-659`: `begin = null_want && !null_on` resets `nl` and sets `told = ln.n` |
| F6 (`to_bytes` subnormal overflow, `dc=0`) | **FIXED** | `null4.c:254` (`sum > 1e-30f`); `T5`: `bad_w=0 W=127,0,0,0,0,0,0,0` |
| F7 (`m->trying` stuck on non-video carrier) | **FIXED** | `null4.c:520` (`DOUBT = RATE / 3`); `T6`: ended at `333.4 ms`, `trying=0 tried=1` |
| F8 (`share[160]` & `line[640]`) | **PARTIAL** | `share[232]` fits worst case `201/232` (`T14`); `flight_log` `line[640]` / `later.h:24` `text[640]` still truncates (~766 B worst case, ~673 B without `set`) |
| F9 (`sight` gap, `iqreplay` gap, `beside` clamp, `replay` round) | **FIXED** (see N1 & N7) | `null4_gap()` used in `view.c:582` and `iqreplay.c:200`; `fmax(M[k][k], 0)` at `iqreplay.c:101`; `round++` at `view.c:831, 842` |
| F10 (texts, README, evidence, SPDX) | **MOSTLY FIXED** (see N8) | `mod.json`, `mod-th.ts`, `+page.svelte`, `about/+page.svelte`, `en.json` (0 missing keys), `th.txt` UTF-8, `README.md` tables & 5-step bench plan updated |
| F12 (sim gaps: `-dc 3`, `mrc4.c`, disclosures) | **FIXED** | `nullsim.c:118` defaults `dcq = 3`; `mode 0` uses `mrc4_iq()`; `docs/tangzlol/evidence/null4/README.md:46-51` discloses remaining gaps |

---

## Findings

### N1 — MAJOR (solo-pilot lockout edge): `null4_gap()` does not reset `again[]`/`stays`/`came`, and `ours_there` treats `cam[OURS].told < PROVEN` as "ours is there"
- **Where:** `mods/analog/view/null4.c:557`, `575-576`, `605-610`
- **What happens:**
  1. `null4_gap()` (`null4.c:605-610`) advances `silent[0..1]` and `cam[0..2].sight`, but leaves `again[0..1]`, `stays`, and `came` intact. Verified in `gap_and_stale.c`: after a 1 s gap, `silent0=15360000 sight0=15360000 again0=500 stays=200000 came=1`. On the very first 0.13 ms piece after a USB drop, `m->again[0] + 1 >= AGAIN_LONG` immediately bypasses `AGAIN_LONG` and resets `silent[0] = 0`.
  2. When `m->cam[OURS].told < PROVEN` (e.g., after a `STALE = 10 s` absence where `anew()` cleared `cam[OURS]` while leaving `m->sure == 1`), `ours_there` at `null4.c:575` is `h[0] && (m->cam[OURS].told < PROVEN || m->cam[OURS].sight < LOST)` — true for *any* signal in slot 0, including a burst.
  3. Combined (`R5c` in `edge_test_r4_tr.c`, 11 s `null4_gap` + stationary 1 ms burst every 13 ms, no initial 10 ms burst): the first burst piece passes `AGAIN_LONG` via stale `again[0]=1280`, keeps `silent[0] < MISSED` (187k < 307k) every 13 ms, puts the returning solo drone in slot 1, sets `m->other = 1` at `i=100`, and **actively nulls the solo pilot's drone at `-28 dB` indefinitely** (`bad=2352/2560` non-burst pieces, `shown=0`, `other=1`).
  4. Even *without* `null4_gap()`, if a >= 8 ms stationary burst hits slot 0 while `cam[OURS].told < PROVEN` (`R5` in `edge_test_r3.c`, 10 ms burst + 3% every 13 ms after `STALE`), `null4` sets `m->other = 1` and locks out the solo drone indefinitely (`bad=2482/2560`, `-23.0 dB`, `first_ok=-1`, `other=1`). (By contrast, without `null4_gap()` and with only 1 ms / 4 ms bursts, `gap_and_stale.c` passed 16/16 seeds with `bad=0`, and `nullsim` `solo bursts+0, 12s anew` passed 4/4 seeds at `99.2%`.)
- **Fix:**
  1. In `null4_gap()`, when `lost > MOMENT`, clear `m->again[0] = m->again[1] = 0; m->came = 0; m->stays = 0;` (and when `lost > GONE`, also clear `m->doubt = m->trying = m->other = 0;`).
  2. At `null4.c:575`, do not set `m->other = 1` solely because `m->cam[OURS].told < PROVEN` while `m->sure == 1` (require `m->cam[OURS].told >= PROVEN && m->cam[OURS].sight < LOST`, or track whether slot 0 actually stayed continuously for `AGAIN_LONG` since `STALE`).

### N2 — MINOR: `m->other` (and `m->stays`) are not cleared when `turn == 1` swaps slots
- **Where:** `mods/analog/view/null4.c:528-535`
- **What happens:** `m->other` describes slot 1 ("the one in the other one's name is known to be another one"), and `m->stays` accumulates time slot 1 was heard alone. When `turn == 1` swaps slots 0 and 1 (via `edge`, `by_the_lines`, `STAYS`, or `doubt`), `m->other` and `m->stays` are not cleared. Verified in `R7` (`edge_test_r3.c`): after `turn` via `doubt`, `other_after_turn=1` remained set on the swapped slot 1 (in `R7`, `near(p[1], was1) < 0.5f` at line 574 cleared it later, losing ~153 pieces / 20 ms, though if `m->again[1]` or `near` does not trigger, `m->stays` stays blocked).
- **Fix:** In `if (turn)` (`null4.c:528-535`), clear `m->other = 0; m->stays = 0;` (or swap/re-evaluate `m->other` cleanly; clearing `m->other` is safe because `AGAIN_LONG` re-sets it within 8 ms if ours is actually present beside a real second TX).

### N3 — MINOR: `m->tried` is not cleared when `two -> 0`
- **Where:** `mods/analog/view/null4.c:577`
- **What happens:** Line 577 clears `m->doubt = m->trying = m->other = 0`, but leaves `m->tried == 1`. Verified in `T2a` and `R6` (`trace_r5_r6.c`): after `two -> 0` (`known=1 tried=1`), when our restarted camera (`anew`) returns while the other TX holds slot 0, `m->tried == 1` blocks both `null4.c:406` and `null4.c:569`, so ours gets `a_ok=0/1792` (never tried) vs `176/1792` when `tried=0`.
- **Fix:** Decide intentionally: clear `m->tried = 0` at `null4.c:577` (or after e.g. `GONE` silence of the second source) so a later return after an intervening disappearance can be tried once more; otherwise document that a failed trial stays suppressed until `OURS` decodes or `STALE` (10 s).

### N4 — MINOR: `anew(m)` runs before expiring stale `NOW` and `THEIRS`
- **Where:** `mods/analog/view/null4.c:423-428`
- **What happens:** Line 424 calls `anew(m)` (which copies `cam[NOW]` into `cam[OURS]` and clears `cam[NOW]`) *before* lines 425-428 expire stale `NOW` and `THEIRS`. Verified in `T3b` (`edge_test_r2.c`): when both `OURS` and `NOW` are 11 s stale, `OURS` retains the stale `NOW` (`ours.told=3 ours.line0=100000`) for one piece until the next call expires it.
- **Fix:** Move the `for (int k = NOW; k <= THEIRS; k++)` expiration loop above line 423 (`if (m->cam[OURS].told ...)`).

### N5 — MINOR: `0.0f / 0.0f` at `null4.c:581` (traps under `-fsanitize=float-divide-by-zero`)
- **Where:** `mods/analog/view/null4.c:581`
- **What happens:** `else if (h[0] && (!h[1] || m->cam[OURS].run > m->cam[OURS].field / m->cam[OURS].line))` divides `0.0f / 0.0f` whenever `h[0] && h[1]` and `m->cam[OURS].told == 0`. Confirmed with `gdb` on `-fsanitize=undefined,float-divide-by-zero -fsanitize-undefined-trap-on-error` (`SIGILL` directly at `null4.c:581`). Does not trap in standard IEEE-754 builds (`0 > NaN` is `false`), and passes `-fsanitize=undefined` without `float-divide-by-zero`. Also, when `turn == 1` just swapped slots on this piece, `m->cam[OURS].run` is stale by one piece.
- **Fix:** Guard with `(!h[1] || (!turn && m->cam[OURS].told >= PROVEN && m->cam[OURS].run > m->cam[OURS].field / m->cam[OURS].line))`.

### N6 — MINOR (carried over from R1 F8): `flight_log` `line[640]` / `later.h:24` `text[640]` truncation
- **Where:** `mods/analog/view/view.c:996`, `mods/analog/view/later.h:24`
- **What happens:** `share[232]` now fits (`201/232` in `T14`), but worst-case `flight_log` line reaches `766/640` bytes (`~673/640` even without `set`), silently truncating the tail. Safe (no overflow), and rare unless `headband`, `another one`, `panel`, `alarms`, `late`, and `set` all fire on the same 10 s tick.
- **Fix:** Acceptable as-is for the test build; before merging long-term, either grow `later.h`'s `text` buffer or emit `another one` on a separate line when long.

### N7 — MINOR: `iqreplay.c` / `view.c` / `nullsim.c` small discrepancies
- **`mods/analog/test/iqreplay.c:200`**: `null4_gap(&others, (uint32_t)lost)` truncates `uint64_t lost` without clamping `> UINT32_MAX` (unreachable in real files, easy to clamp).
- **`mods/analog/view/view.c:1398`**: live toggle still flips `g_null` even when `file` or `fixed_flags` is set (same harmless note as R1).
- **`docs/tangzlol/evidence/null4/nullsim.c:194`**: `if (best > 0.95f) good++; else if (bo > 0.95f) theirs++;` does not check `best > bo` (and `good_R8_60s.iqp` is a static bench view). In `2TX equal, gone 12s + bursts+0` seed `20002` (`task-137`), `sinr` was `-29.7 dB` (`taken 99.96%`, `bad 100.00%`, `theirs` locked in slot 0), yet `nullsim` printed `ours 94 theirs 1`! **Fix:** require `best > 0.95f && best > bo` (and verify `taken %` alongside `fields` in long `12s` runs).
- **`docs/tangzlol/evidence/null4/nullsim.c:95, 135`**: `maxf = (int)(secs * 62) + 8` overflows `rx.thumb` (`SIGSEGV` at `nullsim_nofw.c:95`) when `flywheel=0` emits extra false fields during a 3.8 s absence with bursts (`NOFW solo bursts+0, 3.8s anew`, 4/4 seeds). Harness bug only, not `null4.c` or `view.c`. **Fix:** guard `if (r->fields >= r->maxf) return;` in `rx_field()`.

### N8 — NOTE: texts, README, and evidence precision
- **Thai = English & `en.json`:** 0 missing keys across `mod-th.ts` (124), `+page.svelte` (96), `about/+page.svelte` (91). `device/lib/ui/lang/th.txt:475-476` is clean UTF-8 matching `mod-th.ts` (`Block other drones` = `ตัดสัญญาณเครื่องอื่น`). All new files carry `SPDX-License-Identifier: AGPL-3.0-or-later`.
- **`host/web/src/routes/+page.svelte:95` & `about/+page.svelte:40` (and `en.json`):** bullet 1 still says `"so that it cancels out and your picture stays"` (slightly firmer than `mod.json:132`'s `"tries to cancel out"`), though bullet 4 says `"On real goggles it may do less, or nothing."` Bullet 2 accurately warns about >10 s absences and restarting near another VTX. Both Thai and English match accurately.
- **`mods/analog/README.md`:** table numbers match `docs/tangzlol/evidence/null4/results_*.txt` verbatim, and the 5-step "Trying it out" order now covers round 1's gaps. Minor omissions to consider adding:
  - `results_alone.txt:17` (`bursts +10 dB, gone 3.8 s, anew`: `93.9%`, worst `88%`), `results_alone.txt:12` (`receivers 40 ns apart, K3`: worst-10% drops `13.0 -> 10.0 dB`, `-3.0 dB`), and `results_clocks.txt:7-8` (`gone 2.5 s, K3, ±50 ppm`: `96.8–97.2%`, worst `89%`).
  - With `sync_flywheel` off, `null4` in 2TX degrades to picking the stronger one (`14.2%` vs MRC `0.5%`, not `100%`) because `m->sure` never becomes `1`.
  - Bench step 2: explicitly check `iqreplay`'s reported peak level is well below `127` (unclipped) when reading `beside`.
  - `mods/analog/view/null4.h:18` still says `(measured: 1.7 samples after 2.5 s)` without `"rms"`.

### N9 — NOTE: remaining Check 2, Check 3, Check 4 results (clean)
- **Check 3 (`null4.c` OOB/numerics with lines looked at with ours alone):** `by_the_lines()` (`null4.c:334-342`) only reads initialized `W[q]` / `V[!q]` entries (`h[0]` vs `h[1]`). `lines_say()` (`null4.c:317-331`), `only_there()` (`null4.c:344-351`), `walk()`/`step()`/`misfit()` keep all sample indices within `[0, n-6]` and lengths within `[12, 62] = LONG` (same safe bounds as R1). `R4` (10,000-field Kalman run) stayed finite and converged (`v=(8.353e-2, 1.387e-5, 4.712e-9) line=976.189967 told=3`). `R2` (`uint32_t` wrap with ours first) gave `bad9=0/1276`. `R3` (synthetic PAL `983.04 / 312.5`, ours first) recovered in 3 pieces on swap (`turned=2`, though 91 pieces lost right when TX2 came on — real PAL cameras & `fm_cvbs` remain untried). `R8b` (aligned syncs, ours `+10/+15/+20 dB`) kept `24.4 / 24.5 / 22.0 dB` mean SINR (`ALIKE = 0.003` prevented MRC from degrading it). `T8a/b` (`null4_gap(UINT32_MAX)`) clamped cleanly to `INT32_MAX` and saturated without wrapping.
- **Check 4 (`view.c` default-off unchanged):** Verified across `settings.c:39, 64`, `mod.json:130`, `view.c:569, 655-666, 713, 1075, 1238-1239, 1301, 1319, 1386-1398`; `mrc4_test` and `iqlp_test` checksums match `534c1901`.
- **Two-pilot absence/restart stress (independent seeds `20001..20004`):**

| Case | MRC (`med / 10% / fields% / worst`) | `null4` (`med / 10% / fields% / worst / theirs%`) |
|---|---|---|
| `R1 F1: solo bursts+0, 3.8s anew` (8 seeds) | `23.9 / 1.0 / 78.1% / 69%` | `24.3 / 21.1 / 99.0% / 99% / 0.0%` |
| `solo bursts+10, 3.8s anew` | `22.0 / -16.9 / 0.6% / 0%` | `23.9 / 11.5 / 91.2% / 84% / 0.0%` |
| `solo bursts+0, 0.1s` | `23.7 / 2.4 / 84.1% / 79%` | `24.2 / 21.8 / 100.0% / 100% / 0.0%` |
| `solo bursts+0, 0.5s anew` | `23.3 / 1.2 / 78.4% / 69%` | `23.8 / 21.4 / 98.1% / 96% / 0.0%` |
| `solo bursts+0, 2.5s anew` | `23.2 / 1.1 / 65.9% / 58%` | `23.6 / 10.0 / 92.2% / 88% / 0.0%` |
| `solo bursts+0, 12s anew` | `23.4 / 1.4 / 68.4% / 55%` | `23.9 / 21.8 / 99.2% / 99% / 0.0%` |
| `solo bursts+0 duty=0.5, 12s anew` | `5.8 / -5.4 / 7.9% / 0%` | `23.1 / 20.8 / 98.7% / 98% / 0.0%` |
| `solo bursts+0 STILL AP, 3.8s anew` | `25.3 / 3.5 / 86.7% / 75%` | `25.5 / 23.2 / 99.0% / 99% / 0.0%` |
| `solo bursts+0 duty=0.5 STILL AP, 3.8s` | `6.8 / -2.2 / 31.8% / 1%` | `24.2 / 22.3 / 99.0% / 99% / 0.0%` |
| `solo no burst, gone 12s anew` | `24.1 / 22.5 / 98.9% / 99%` | `24.2 / 22.7 / 99.2% / 99% / 0.0%` |
| `solo no burst, gone 20s anew` (2 seeds) | `26.1 / 23.4 / 98.9% / 99%` | `26.2 / 23.4 / 98.9% / 99% / 0.0%` |
| `R1 F3: solo ns=30 (orig meas)` (8 seeds) | `16.6 / 14.0 / 100.0% / 100%` | `14.5 / 10.0 / 99.8% / 98% / 0.0%` |
| `R1 F3: solo ns=30 (delay meas)` (8 seeds) | `23.0 / 21.1 / 100.0% / 100%` | `22.3 / 19.8 / 99.8% / 98% / 0.0%` |
| `solo ns=10 (delay meas)` | `24.3 / 22.6 / 100.0% / 100%` | `24.4 / 22.7 / 100.0% / 100% / 0.0%` |
| `solo ns=20 (delay meas)` | `23.9 / 22.2 / 100.0% / 100%` | `23.6 / 21.7 / 100.0% / 100% / 0.0%` |
| `solo ns=40 K3 (delay meas)` | `22.6 / 19.6 / 100.0% / 100%` | `22.7 / 19.6 / 100.0% / 100% / 0.0%` |
| `equal K3 ns=30 (orig meas)` | `1.5 / -6.8 / 2.4% / 2%` | `14.8 / 11.2 / 98.6% / 94% / 0.0%` |
| `NOFW solo nobody / bursts+0 / bursts+10` | `100% / 46.2% / 0.0%` | `100% / 97.2% / 77.8%` |
| `NOFW solo weak -3dB / echo 0dB 300ns` | `23.6% / 100% (5.5 dB)` | `42.9% / 100% (21.5 dB)` |
| `NOFW 2TX equal K3 / ours gone 0.5s` | `0.5% / 1.4%` | `14.2% (6%) / 10.4% (4%, th 6.6%)` |
| `solo weak -3dB K0 / +bursts / gone 4s` | `20.8% / 31.6% / 34.4%` | `68.4% / 69.8% / 60.1%` |
| `solo weak -6dB K10 200Hz` | `-1.9 / -4.9 / 1.4% / 0%` | `0.0 / -2.0 / 8.0% / 6% / 0.0%` |
| `2TX equal, gone 0.1s` | `1.1 / -3.5 / 6.2% / 0%` | `23.0 / 21.0 / 100.0% / 100% / 0.0%` |
| `2TX equal, gone 0.5s + bursts+0` | `-1.1 / -6.6 / 0.9% / 0%` | `22.2 / 19.5 / 100.0% / 100% / 0.0%` |
| `2TX equal, gone 2.5s + bursts+0` | `-2.1 / -9.3 / 0.0% / 0%` | `19.4 / 7.4 / 93.2% / 87% / 1.9%` |
| `2TX equal, gone 5s + bursts+0` | `0.4 / -8.5 / 2.1% / 0%` | `22.3 / 17.8 / 99.7% / 99% / 0.0%` |
| `2TX equal, K3, 0.5s anew` | `0.3 / -8.1 / 0.0% / 0%` | `9.3 / 4.4 / 75.0% / 0% / 25.0%` |
| `2TX equal, K3, 2.5s anew` | `-0.5 / -10.2 / 0.5% / 0%` | `7.4 / -1.9 / 74.5% / 9% / 21.2%` |
| `2TX equal, gone 2.5s anew + bursts+0` | `-2.0 / -12.2 / 0.0% / 0%` | `6.2 / -5.8 / 58.8% / 6% / 22.7%` |
| `2TX equal, gone 5s anew + bursts+0` | `0.3 / -8.6 / 0.6% / 0%` | `-15.8 / -23.6 / 29.5% / 6% / 68.1%` |
| `equal K3 200Hz / 500Hz / ours -10dB K3` | `4.2% / 1.4% / 0.0%` | `100.0% / 97.6% / 100.0%` |
| `ours +10dB syncs aligned / +6dB start` | `100% / 84.2%` | `100.0% / 92.6% (86%)` |
| `a third one -6dB` | `0.5 / -4.2 / 6.6% / 2%` | `21.2 / -24.8 / 68.4% / 60% / 1.9%` |
| `2TX equal, dc=0 / 0 deg` | `4.2% / 9.9%` | `100.0% / 100.0%` |
| `solo echo 0dB 2000ns` | `3.8 / 0.7 / 33.5% / 21%` | `22.8 / 18.1 / 100.0% / 100% / 0.0%` |

*(Per-seed check on the weak 2TX restart cases: `0.5s anew` lost seed `20003` (`-29.9 dB`, `0/52 ours`, `52/52 theirs`); `5s anew + bursts+0` lost 3/4 seeds (`20002..20004`, `-28.5..-28.8 dB`, `5/83 ours`, `75/83 theirs`). The site already warns that restarting a drone while another VTX is on may stay on the other picture until toggled off and on. `12s` and `12s + bursts+0` are omitted from the field-% comparison because of the `nullsim.c:194` static-scene misattribution noted in N7; `2TX equal, gone 12s + bursts+0` lost 3/4 seeds on SINR, `-29.4..-29.7 dB`.)*

---

## Verdict for an experimental bench-test page

Good enough for a standalone experimental test page that keeps `block_others` **off by default**, states **"simulated only, try it on the bench first, do not fly with it yet"**, and follows the 5-step bench test in `mods/analog/README.md:520-530` (with a check that `record_iq` is unclipped). Round 1's blocking solo-pilot F1 bug is resolved, F2/F4/F5/F6/F7/F8(`share`)/F9/F12 are fixed, F3 is substantially improved, and setting-off behavior matches `0.3.9-b5`.

**Conditions before recommending flight or moving past experimental:**
1. Fix **N1** (`null4_gap()` clearing `again[]`/`stays`/`came`, and `null4.c:575` `ours_there` after `STALE`).
2. Fix **N2** (`m->other`/`m->stays` on `turn`), **N3** (`m->tried` on `two -> 0`), **N4** (expire `NOW`/`THEIRS` before `anew`), and **N5** (`null4.c:581` `0/0` guard).
3. Complete the real-goggles bench measurements in `mods/analog/README.md:520-530` (receiver match `beside` while unclipped, CPU load/lost/late past the 280 s wrap, solo Wi-Fi/weak/multipath, PAL if applicable, two TX `iqreplay`).
4. Fix `nullsim.c:95, 135, 194` (**N7**) and tighten the minor doc/text items (**N8**, **N6** when convenient).

CONDITIONAL PASS
