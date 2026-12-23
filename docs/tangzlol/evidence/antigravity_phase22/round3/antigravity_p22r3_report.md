# Review: Phase 22 Round 3 — Tangzlol-FPV Mod analog 0.4.0-b1 (`17443357`)

Scope: independent, read-only review of `17443357` vs round 2 (`6b542543`). No repository files modified, no packages installed, no `adb`/USB/push/deploy. All builds and tests ran in `C:\Users\thani\.gemini\antigravity\brain\ca0cd9d7-d3dd-4719-a60b-1bb6ce489b73\scratch\p22r3\` using `C:\Users\thani\tools\w64devkit\bin` (GCC), Python `3.14.2`, and `C:\Users\thani\tzmod-iq\good_R8_60s.iqp` (read-only). Numbers in `README.md` / `results_*.txt` were not reviewed per prompt.

## Verification summary

| Check | Status | Result |
|---|---|---|
| `null4_test` (`-O2 -Wall -Wextra -Werror -std=gnu11`) | RUN | `null4: ok` (exit 0) |
| `null4_test` (`-O1 -g -fsanitize=undefined,float-divide-by-zero -fsanitize-undefined-trap-on-error`) | RUN | `null4: ok` (exit 0) |
| `6b542543` `null4.c` + `17443357` `null4_test.c` | RUN | Exit 1: failed `null4_test.c:233` (`back after 11 s, seed 1: 704/768`) and `:274` (`a long gap leaves something`) |
| `mrc4_test` / `iqlp_test` | RUN | `checksum 34bd85cb` / `e8c2f75e` (unchanged from base) |
| `iqreplay` build + synthetic `>UINT32_MAX` gap (`0xFFFFFFFF + 0x10 = 4294967311`) | RUN | Built ok; `biggap.iqp -x 1 -q` exited 0 cleanly |
| `r3_ub` (`-fsanitize=undefined,float-divide-by-zero` trap mode) | RUN | `N5` (`heard=1,1 told=0`) no trap; `N4` (`told=0,0,0`); `null4_gap` thresholds ok (`tried` stays 1 until `null4_weights`) |
| `r3_edge` / `r3_targeted2` / `r3_verify_c` / `r3_2c_fixed` | RUN | Confirmed `N1` (10/18.4 ms, `R5c`), `N2`, `N3`, `N4`, `N5`, 2TX place-swaps; found **R3-1** (`shown=1`/`cam[THEIRS]`/`other=1`/`since_other=0` self-lock) and **R3-2** (>=20 ms stationary burst post-`STALE`) |
| `nullsim` & `nullsim_nofw` matrix | RUN | `2TX 5s anew+bursts`: `16/16` (`99.6%`); `2TX 12s anew+bursts`: `9/10` (seed `8` failed); `NOFW solo bursts+0 3.8s anew`: `4/4` (no crash); `N7` seed `20002`: `1/1` (`22.6 dB`, `59/59`) |
| `toggle_test` (`null_set` / `cp_set` truth table) & `check_texts.py` | RUN | `24/24` transitions ok; `0` missing `en.json` keys; `flight_log` worst realistic `778` chars (`780` B incl. `\n\0` in `800`) |
| `tsc`, full 441-test suite, NDK arm64 build, Clang NEON | NOT RUN | No Node/NDK toolchain in this environment |
| Real goggles, live radio, PAL camera, real Wi-Fi, 6-min wrap, flight | NOT RUN | Not connected |

---

## Check 1: Status of Round 2 findings (N1–N8)

| ID | Status | Evidence |
|---|---|---|
| N1 | **PARTIAL** (see **R3-1**, **R3-2**) | `null4_gap()` (`null4.c:610-612`) clears `again[]`/`stays`/`came` after `MOMENT` (`3 ms`) and `doubt`/`trying`/`other` after `GONE` (`0.2 s`), verified by `r3_ub`. `R5c` (11 s gap + 1 ms/13 ms bursts): `0/4` locked out. `R5` with pure FM noise bursts (`sure==1`, post-11 s `STALE`): `11.8 ms` and `18.4 ms` recovered in `20 ms` (`152/2048`), but **`>= 20.5 ms`** (`again[0] > 150`) still sets `other=1` and locks out (**R3-2** -> **R3-1**). |
| N2 | **FIXED** | `null4.c:533` clears `m->other = 0; m->stays = 0;` on `turn`; `r3_edge` (`turn` via `doubt`): `other=0 stays=0 trying=1 tried=1`. |
| N3 | **FIXED** (minor gap in `null4_gap`, **R3-3**) | `null4.c:577` clears `m->tried = 0` on `two -> 0`; `r3_edge`: `known=1 tried=0 doubt=0 trying=0 other=0`. `null4_gap()` (`null4.c:612`) does not clear `tried` directly (it clears on the next `null4_weights` piece when `known==2` and `silent[1] > GONE`), and `null4_test.c:263` omits `!m.tried`. |
| N4 | **FIXED** | `null4.c:423-426` loops `k = THEIRS; k >= OURS; k--`, expiring `THEIRS` and `NOW` before `anew()`. `r3_edge` & `r3_ub` (all 3 cams 11 s stale): `told=0,0,0`. |
| N5 | **FIXED** | `null4.c:581` guards with `(!turn && m->cam[OURS].told >= PROVEN && ...)`. Both `null4_test` and `r3_ub` (`heard=1,1 told=0`) pass `-fsanitize=undefined,float-divide-by-zero -fsanitize-undefined-trap-on-error`. |
| N6 | **FIXED** | `later.h:24` (`text[800]`) and `view.c:996` (`line[800]`) match. Realistic worst-case `flight_log` line is `778` chars (`780` bytes with `\n\0`, `share=203/231`), safe via `vsnprintf`. |
| N7 | **FIXED** | `iqreplay.c:200` clamps `lost > UINT32_MAX ? UINT32_MAX : (uint32_t)lost` (exits 0 on `biggap.iqp`). `nullsim.c:93` guards `r->fields >= r->maxf` (`NOFW solo bursts+0 3.8s anew`: `4/4` ok, `89.9%`, no crash). `nullsim.c:195` requires `best > 0.95f && best > bo`. (Minor: `iqreplay.c:202` ignores `flywheel == 0` with `-x 1`, see **R3-4**.) |
| N8 | **PARTIAL** (see **R3-4**) | `mod.json:132`, `mod-th.ts:63`, `en.json:772`, `README.md:467, 505-506, 524`, `null4.h:18` (`rms`) are updated, `0` missing `en.json` keys. `+page.svelte:95`, `about/+page.svelte:40`, and `en.json:921, 1013` still omit the `Sync flywheel` requirement. |

### `nullsim` two-pilot & solo re-check (vs round 2)

| Case | Result (`17443357`) |
|---|---|
| `2TX 5s anew+bursts` (`seeds 1..12` + `20001..20004`, `n=16`) | `16/16` right, med `22.5 dB`, 10% `19.1 dB`, ours `99.6%` (worst `94%`), theirs `0.2%` |
| `2TX 12s anew+bursts` (`seeds 1..10`, `n=10`) | `9/10` right, med `17.1 dB`, ours `89.8%` (seed `8`: `-29.4 dB`, `ours=0/59`, `theirs=58/59`, `turned=0`) |
| `2TX 2.5s anew+bursts` (`20001..20004`) | `4/4` right, med `19.7 dB`, ours `91.5%` (worst `89%`) |
| `2TX K3 2.5s anew` (`20001..20004`) | `4/4` right, med `19.1 dB`, ours `95.8%` (worst `94%`) |
| `2TX K3 0.5s anew` (`20001..20004`) | `3/4` right (seed `20003`: `-29.8 dB`, `ours=0/52`, `theirs=51/52`, unchanged) |
| `solo bursts+0 3.8s anew` / `+10 3.8s anew` / `+0 12s anew` | `4/4` each (`99.4%` / `91.2%` / `98.7%`) |
| `NOFW solo bursts+0 3.8s anew` (`20001..20004`) | `4/4` ok (no SIGSEGV), `89.9%` (worst `88%`) |
| `N7 2TX 12s+bursts` seed `20002` | `1/1` right (`22.6 dB`, `ours=59/59`, `theirs=0`) |

---

## Check 2: Findings on `since_other` and new changes

### R3-1 — MAJOR: `since_other` + `shown = 1` + `cam[THEIRS]` self-locking loop traps a solo pilot indefinitely
- **Where:** `mods/analog/view/null4.c:340`, `396`, `515-517`, `575-576` (and `578`)
- **What happens:**
  1. When a lone transmitter is in slot 1 while `m->since_other <= (uint32_t)STALE` (10 s) — e.g., pilot B left 1 s ago and pilot A restarts `0.5 s` later during a `10 ms` pure-noise burst (`r3_targeted2` test `C`, `r3_verify_c`), or after a `>= 20.5 ms` stationary burst post-`STALE` (`r3_targeted2` test `B`), or after pilot B leaves while A is in slot 1 (`r3_edge` `S1e`) — `null4.c:517` blocks `stays` from turning slot 1 into slot 0.
  2. After `SHOW` (`1 s`), `m->shown` turns `1`. At `null4.c:396`, `null4_lines()` trains `m->cam[THEIRS]` on **the solo transmitter in slot 1** (`m->deaf = DEAF`).
  3. Within `~90 ms` (`r3_verify_c`: `+1.00s: shown=1 other=0 since_other=1.31s told=3,0,0` -> `+1.09s: shown=1 other=1 since_other=0.00s told=3,0,3 sight2=2016`), `by_the_lines()` (`null4.c:340`) sees `cam[THEIRS]` in slot 1 and resets `m->cam[THEIRS].sight = 0`.
  4. `null4.c:575` (`if (m->again[1] >= AGAIN_LONG && (... || m->cam[THEIRS].sight < LOST)) m->other = 1;`) then sets `m->other = 1` and `null4.c:576` pins `m->since_other = 0` on every piece **forever** — even with **zero later bursts** (`r3_verify_c`, still stuck at `+15.00s`, `told=0,0,3`), and even when the lone TX moves to an orthogonal place (`r3_edge` `S1e` and `r3_targeted2` `B` at `+8 s`).
  5. While stuck: the pilot sees video via `shown = 1`, **except** `null4.c:578` drops `m->shown` at `m->again[0] >= AGAIN` (3 pieces / 0.4 ms), so a single `1 ms` burst cuts the picture (`burst_cut = 6/8`, `-24.5` to `-41.8 dB`). If `10 ms` pure-noise bursts repeat every `0.5 s`, `silent[0]` keeps resetting before `SHOW`, so the solo pilot gets **`100.0%` loss** (`r3_targeted2` `D`: `22474/22474`, `other=0 shown=0`, until `since_other` passes 10 s; `E`: `22474/22474`, `other=1 shown=0`, indefinitely).
- **Other Check 2 cases (clean):**
  - `2a` (`B` left `1/5/11 s` earlier, non-overlapping burst): `0.00 s` bad.
  - `2b` (`B` left `2 s` earlier, `0.5 s` or `11 s` gap + `10 ms` burst + `anew`): `0.00 s` bad.
  - `2c` (`r3_2c_fixed`, two pilots swapping places with `sure == 1`): `100 ms` cross (`500/500` ours), `0.5 s` swap keep (`500/500`), `0.5 s` swap anew (`496/500`).
- **Fix:**
  1. At `null4.c:575`, do not let `m->cam[THEIRS].sight < LOST` set `m->other = 1` (or pin `m->since_other = 0`) when `!h[0]` or while `m->shown` is `1` (while `shown == 1`, `cam[THEIRS]` only tracks slot 1). Also consider refreshing `m->since_other = 0` only when `m->other && h[0]`.
  2. At `null4.c:578`, while `m->shown == 1` and `m->cam[OURS].sight > MISSED`, consider requiring `m->again[0] < AGAIN_LONG` instead of `AGAIN` so brief bursts do not drop `m->shown` and cut out the displayed picture.

### R3-2 — MINOR: `ours_there` still misclassifies a `>= 20 ms` stationary pure-noise burst post-`STALE` (and counts pieces, not samples)
- **Where:** `mods/analog/view/null4.c:574`
- **What happens:** With `m->cam[OURS].told < PROVEN` (after `STALE`), `m->again[0] > (int)(STAYS / PIECE)` (`150` pieces ≈ `20 ms` at `PIECE=2048`) triggers `m->other = 1`. In `r3_targeted2` test `A` (`sure == 1`, 11 s `STALE`, pure FM noise burst overlapping solo return): `11.8 ms` and `18.4 ms` recover in `20 ms`, but `20.5 ms`, `21.0 ms`, `26.2 ms`, and `31.5 ms` all set `other=1` at piece `150/179/219` and fall straight into **R3-1**. Because it compares piece count `m->again[0]` against `STAYS / PIECE`, shorter frames lower the time threshold.
- **Fix:** Track consecutive samples rather than pieces, and fix **R3-1** so that even if a `>= 20 ms` burst temporarily sets `m->other = 1`, the solo pilot exits slot 1 promptly once the burst stops.

### R3-3 — MINOR: `null4_gap()` does not clear `m->tried`
- **Where:** `mods/analog/view/null4.c:612`, `mods/analog/test/null4_test.c:263`
- **What happens:** `null4_gap(m, lost)` clears `doubt`, `trying`, `other` when `lost > GONE`, leaving `m->tried = 1` until the next `null4_weights()` call clears it via line `577` (verified in `r3_ub` and `r3_edge`). `null4_test.c:263` does not assert `!m.tried`.
- **Fix:** Add `m->tried = 0;` at `null4.c:612` and check `!m.tried` in `null4_test.c:263`.

### R3-4 — MINOR: test-page texts omit `Sync flywheel` requirement; `iqreplay` ignores `flywheel == 0`
- **Where:** `host/web/src/routes/+page.svelte:95`, `host/web/src/routes/about/+page.svelte:40`, `host/web/lang/en.json:921, 1013`, `mods/analog/test/iqreplay.c:202`
- **What happens:** `mod.json:132`, `mod-th.ts:63`, `en.json:772`, and `mods/analog/README.md:467` now state `Sync flywheel` must be on, while `+page.svelte:95` and `about/+page.svelte:40` (and their `en.json` entries) still say only `"Antennas has to be at All four."` (`ต้องตั้งเสาอากาศเป็นรวมทั้งสี่ต้น`). Also `iqreplay.c:202` still runs `null4_iq` under `-x 1 -y 0` (`flywheel == 0`), unlike `view.c:1238`.
- **Fix:** Add `"and Sync flywheel on"` (`และเปิดซิงก์ฟลายวีล`) to `+page.svelte:95`, `about/+page.svelte:40`, and `en.json:921, 1013`. Optionally gate `null` on `flywheel` in `iqreplay.c` or note the difference in `iqreplay.c:16`.

### R3-5 — NOTE: `2TX 12s anew+bursts` claim variance
- Developer reported `10 of 10` on `gone 12 s, anew, with bursts`. On seeds `1..10`, we saw **`9/10`** (`seed 8`: `-29.4 dB`, `bad=100.00%`, `taken=99.99%`, `ours=0/59`, `theirs=58/59`, `turned=0`). Trace of seed `8` confirms why: at `12075 ms` (past `STALE = 10 s`), `cam[OURS]` was already promoted to the other pilot (`told 3, heard 1 0`), so our returning drone at `12.4 s` stayed in slot 1 (`heard 1 1, turned 0`). The page already warns that >10 s absences or restarting while another VTX is on may stay on the other picture until toggled off and on.

---

## Check 3: `null_set()` / `cp_set()` and default-off behavior
- `view.c:1238-1239` (`null_set` requires `combine == 2 && block_others && flywheel`; `cp_set` requires `combine == 2 && cp_offload && !null_set(s)`) and `view.c:1386-1398` handle all 24 `(combine, block_others, flywheel, cp_offload)` states and `flywheel` toggles (`toggle_test`: `24/24` ok):
  - `combine == 2 && block_others && cp_offload`: toggling `flywheel` triggers `VIEW_RESTART` at `view.c:1397` with accurate `radio.log` wording.
  - `combine == 2 && block_others && !cp_offload`: toggling `flywheel` flips `g_null` live at `view.c:1398` (`clean()` resets `null4` on `0 -> 1` via `begin = null_want && !null_on`).
  - `block_others == 0`: `null_set()` is always `0`, `cp_set()` and `g_null` are unchanged, `mrc4_test` (`34bd85cb`) and `iqlp_test` (`e8c2f75e`) match base.
- Minor carried-over note: `view.c:1398` still flips `g_null` under `file` or `fixed_flags`.

---

## Check 4: Is it good enough for the test page?

Yes, **with conditions**, for a standalone experimental test page that keeps `block_others` off by default and states `"simulated only, bench first, do not fly with it yet"`. Round 2's N2–N7 fixes are verified, `R5` (10 ms / 18.4 ms) and `R5c` are fixed, `2TX 5s anew+bursts` jumped to `16/16`, and `block_others` off (and `sync_flywheel` off) leaves `0.3.9-b5` untouched.

**Conditions before recommending flight or removing the experimental warning:**
1. Fix **R3-1** (break the `shown=1 -> cam[THEIRS] -> other=1 -> since_other=0` self-lock in `null4.c:575-576`, and consider `AGAIN_LONG` for dropping `shown` at `null4.c:578`).
2. Address **R3-2** (sample-based duration in `ours_there` at `null4.c:574`), **R3-3** (`tried = 0` in `null4_gap()` at `null4.c:612`), and **R3-4** (`Sync flywheel` wording on `+page.svelte`/`about/+page.svelte`/`en.json`, `iqreplay.c` note/gate).
3. Complete the real-goggles 5-step bench test in `mods/analog/README.md:520-531` (unclipped `record_iq`/`beside`, CPU load/lost/late past 280 s wrap, solo Wi-Fi/weak/multipath, PAL if applicable, two-TX `iqreplay`).

CONDITIONAL PASS
