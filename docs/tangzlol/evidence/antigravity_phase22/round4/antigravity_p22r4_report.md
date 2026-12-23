# Review: Phase 22 Round 4 — Tangzlol-FPV Mod analog 0.4.0-b1 (`322937d9`)

Scope: independent, read-only review of `322937d9` vs round 3 (`17443357`). No repository files modified (`git status -s` clean), no packages installed, no `adb`/USB/push/deploy. All builds and tests ran in `C:\Users\thani\.gemini\antigravity\brain\9bbdaf88-381a-496d-b5a2-c9b7b6273b32\scratch\p22r4\` using `C:\Users\thani\tools\w64devkit\bin` (GCC), Python `3.14.2`, and `C:\Users\thani\tzmod-iq\good_R8_60s.iqp` (read-only). Numbers in `README.md` / `results_*.txt` were not reviewed per prompt.

## Verification summary

| Check | Status | Result |
|---|---|---|
| `null4_test` (`-O2 -Wall -Wextra -Werror -std=gnu11`) | RUN | `null4: ok` (exit 0) |
| `null4_test` (`-O1 -g -fsanitize=undefined,float-divide-by-zero -fsanitize-undefined-trap-on-error`) | RUN | `null4: ok` (exit 0) |
| `17443357` `null4.c`/`null4.h` + `322937d9` `null4_test.c` | RUN | Exit 1: failed `the other pilot left` on 5/6 seeds (`0,1,2,4,5`: `744..2384` of `2556` lost) and `null4_test.c:292` (`a long gap leaves something`) |
| `mrc4_test` / `iqlp_test` | RUN | `checksum 34bd85cb` / `e8c2f75e` (unchanged); `git diff 17443357 322937d9 -- mods/analog/view/view.c mods/analog/view/mrc4.c mods/analog/view/iqlp.c` empty |
| `iqreplay` `-x 1 -y 0` vs `-x 0 -y 0` vs `-x 1 -y 1` (0.5 s `IQ8X4` clip) | RUN | `-x 1 -y 0` prints `block_others needs sync_flywheel, as in the viewer: by strength` and matches `-x 0 -y 0` hashes (`luma 543e92ffda48af14`, `chroma c53af5d591e4f9b2`, `line_noise 7180ca25928f3b35`); `-x 1 -y 1` runs nulling (`clear 29/30`, `with 77.4%`) |
| `en.json` key check (`+page.svelte:95`, `about/+page.svelte:40`) | RUN | Both exact Svelte lines present in their per-file `en.json` maps with `Sync flywheel` / `ซิงก์ฟลายวีล` |
| `r4_checks` (sections 1–10: `C`, `D`, `E`, `S1e`, `R3-2`, `M1`/`M1b`/`M1c`/`M1d`/`M10`, `W1`/`W1b`, `null4_gap`), `trace_d`, `test_d_solo` | RUN | `C` and `R3-2` (`10..90 ms`) fixed; **`D`, `E`, `S1e`, `M1`/`M1b`/`M1d`/`M10`, `test_d_solo`, `W1b`, `R3-2` (`110/150 ms`)** reproduced (see **R4-1**–**R4-4**) |
| `nullsim` focused matrix (`322937d9`) + `OLD` vs `NEW` `2TX K3 2.5s anew` (`12` seeds) | RUN | `2TX 5s anew+bursts`: `12/12` (`98.4%`); `solo bursts+0/+10 3.8s anew`: `6/6` each; **`2TX K3 2.5s anew`**: `12/12` (`17443357`) -> `10/12` (`322937d9`, **R4-5**) |
| `tsc`, 441-test JS/TS suite, NDK arm64 build, Clang NEON, `toggle_test` | NOT RUN | No Node/NDK toolchain (`view.c` unchanged since round 3) |
| Real goggles, live radio, PAL camera, real Wi-Fi, 6-min wrap, flight | NOT RUN | Not connected |

---

## Check 1: Status of Round 3 findings (R3-1 to R3-4)

| ID | Status | Evidence |
|---|---|---|
| R3-1 | **PARTIAL** (see **R4-1**, **R4-2**) | `C` (no repeat) is **FIXED** (`0/91172`, `other=0 shown=0`). `D` (`70786/89378`, `79.20%` dark), `E` (`130490/149082`, `87.53%` dark, still `other=1` at `t=21.75 s` even with `told=0,0,0`), and `S1e` (`other=1 shown=1 told=0,0,3 sight=-1,-1,0ms` at `t=18.00 s`) **all still lock out** via two distinct paths (**R4-1** and **R4-2**). `shown` no longer drops for bursts `< AGAIN_LONG` (`8 ms`). |
| R3-2 | **FIXED** for `< 100 ms` (see **R4-4**) | Lengths are now in samples (`AGAIN=5000`, `AGAIN_LONG=RATE/125` = 8 ms, `THERE=RATE/10` = 100 ms). Post-11 s-`STALE` stationary pure FM noise bursts at `10, 18.4, 20.5, 25, 31.5, 50, 90 ms` all give `other_at_end=0` and `0` bad (with or without repeating 10 ms bursts). At `110 ms` and `150 ms` (`> THERE`), `other=1` still latches (`100.0%` dark / `9.66 s` with repeating 10 ms bursts). |
| R3-3 | **FIXED** (minor note on `moved`, **R4-4**) | `null4_gap()` (`null4.c:623`) clears `m->tried = 0` when `lost > GONE`, and `null4_test.c:292` asserts `!m.tried` (fails on `17443357`). |
| R3-4 | **FIXED** | `+page.svelte:95`, `about/+page.svelte:40`, `en.json:921, 1013` now state `Sync flywheel` / `ซิงก์ฟลายวีล` (both `en.json` keys match). `iqreplay.c:157` warns and falls back to by-strength when `-x 1 -y 0` (hashes match `-x 0 -y 0`). |

### `nullsim` matrix (`322937d9`)

| Case | Result |
|---|---|
| `2TX 5s anew+bursts` (`1..12`) | `12/12` ok, med `22.5 dB`, ours `98.4%` (worst `94%`), theirs `0.2%` |
| `2TX 12s anew+bursts` (`1..10`) | `9/10` ok, med `17.1 dB`, ours `89.8%` (seed `8`: `-29.4 dB`, `0/59`, `theirs=58/59`, unchanged from R3-5) |
| `2TX 2.5s anew+bursts` (`20001..20004`) | `4/4` ok, med `19.3 dB`, ours `89.6%` (worst `87%`) |
| `2TX K3 2.5s anew` (`20001..20004`) | **`3/4` ok**, med `7.1 dB`, ours `73.1%` (seed `20003`: `-28.4 dB`, `5/53`, `theirs=45/53`, **R4-5**) |
| `2TX K3 0.5s anew` (`20001..20004`) | `3/4` ok, med `9.3 dB`, ours `75.0%` (seed `20003`: `-29.8 dB`, `0/52`, `theirs=51/52`, unchanged) |
| `2TX 1.5s syncs together` (`1..4`) / `2TX K3 5s` (`1..4`) / `2TX 1.5s` (`1..6`) / `2TX 2.5s` (`1..6`) / `2TX 0.5s -10dB K3` (`1..4`) / `2TX K3 200Hz 0dB` (`1..6`) | All `100.0%` ours, `0.0%` theirs |
| `solo bursts+0 3.8s anew` (`1..6`) / `+10` (`1..6`) / `half bursts` (`1..4`) / `+0 0.5s anew` (`1..4`) / `echo 0dB 300ns` (`1..4`) | All passed (`99.1%` / `91.1%` / `99.0%` / `99.0%` / `100.0%`) |

---

## Check 2: Findings on `seat`, `moved`, `whole`, `THEIRS`, and solo lockouts

### R4-1 — MAJOR: `moved` and `silent[1] > MISSED` clear `other`, then `cam[THEIRS].sight < LOST` immediately re-sets `other = 1` and `null4_lines` overwrites `THEIRS` with the solo pilot
- **Where:** `mods/analog/view/null4.c:376`, `405`, `571`, `585-587`
- **What happens:**
  1. When `m->shown == 1 && m->other == 1` (`A` absent > 1 s, `B` proven in `cam[THEIRS]` with `sight < LOST = 125 ms`) and `B` leaves while `A` (switched on anew **or not**) or a new camera `C` takes slot 1 within `< 125 ms`:
     - If `gap < MISSED` (`20 ms`, e.g. `M10` `0 ms` orthogonal swap): at `swap+61` (`moved = 8.0 ms > AGAIN_LONG`), `null4.c:585` clears `m->other = 0`. One piece later (`swap+62`, `0.13 ms`), `null4.c:586` runs `m->moved = 0; copy(m->seat, p[1]);`, and `null4.c:587` sees `m->again[1] >= AGAIN_LONG && !m->moved && m->cam[THEIRS].sight < LOST` (`5 ms < 125 ms`) and **immediately re-sets `m->other = 1` with `m->seat` moved to `C`**.
     - If `20 ms < gap < 125 ms` (e.g. `M1c` `30 ms`): `whose()` puts returning `A` into slot 1; at `dp=+60` (`again[1] = 8.0 ms`), `null4.c:571` clears `m->other = 0`, then on the **same piece** `null4.c:586` sets `m->moved = 0; copy(m->seat, p[1]);` and `null4.c:587` re-sets `m->other = 1` (`38 ms < 125 ms`).
  2. With `m->shown == 1 && m->other == 1` now pinned on the new pilot, `null4.c:405` passes its decoded fields to `tells(theirs, ...)`. Field 1 decrements `theirs->told` (`3 -> 2`); fields 2–4 (~67 ms < 125 ms) call `forget(theirs)` (`null4.c:376`) and train `cam[THEIRS]` on our **own** solo pilot (`M1c` `dp=+503..+887`, `M10` `swap+128..+1000`).
  3. **Measured impact:**
     - `S1e`: still permanently stuck (`other=1 shown=1 told=0,0,3 sight=-1,-1,0ms` at `t=18.00 s`, 10 s after orthogonal move; `bad=7089/129019`, `burst_cuts=0`).
     - `M1 rep=1` (`10 ms` bursts every `0.5 s`): `gap = 0, 5, 15, 30, 60, 100 ms` all give **`70868/74452` (`95.2%`) dark, `worst_dark = 9.30 s`**, `other_end=1 shown_end=0 told=0,0,3`. (`gap = 150, 250 ms > LOST` recover cleanly: `3.3%`, `worst_dark=0.02 s`, `other_end=0`.)
     - `M1b` (`gap = 30 ms`, `10 ms` bursts): both `anew=0` and `anew=1` give **`70887/74471` (`95.2%`) dark, `worst_dark = 9.30 s`**.
     - `M1d` (`6` seeds, `gap = 30 ms`, `rep=1`): **`6/6` trapped at `94.0%` dark (`worst_dark = 7.34 s`)**.
     - Without repeating `>= 8 ms` bursts, `shown=1` keeps outputting `A`'s picture (`0.0%` dark), until any `>= 8 ms` burst drops `shown=0` for 1 s.
- **Fix:** When `null4.c:571` (`silent[1] > MISSED`) or `null4.c:585` (`moved > AGAIN_LONG`) clears `m->other`, also invalidate `m->cam[THEIRS].sight` (or `forget(&m->cam[THEIRS])`) so `null4.c:587` cannot re-latch `other = 1` onto a different transmitter during the next `125 ms`. In `null4.c:405`, do not let `tells(theirs, ...)` call `forget()` and learn a new camera while `m->shown == 1`: when `theirs->told >= PROVEN && !tells(theirs, ...)`, drop `m->other = 0` (or stop feeding `theirs`).

### R4-2 — MAJOR: `doubt` with `known == 1` gets wiped immediately by `null4.c:589`, trapping a pure solo pilot (`D`, `E`, `test_d_solo`) in `other = 1, shown = 0` permanently
- **Where:** `mods/analog/view/null4.c:413`, `529-532`, `540-541`, `587`, `589`
- **What happens:** Verified by `trace_d.c` (`D`/`E`) and `test_d_solo.c` (**zero prior second pilot `B` ever**):
  1. Solo pilot `A` restarts `anew` with repeating `10 ms` FM noise bursts every `0.5 s`. At `~2.52 s` post-`anew` (`dp=+19199` in `trace_d`), `lost(m, line0)` turns true while `m->known == 1`, `m->silent[1] = 499 ms (> GONE = 200 ms)`, `m->cam[NOW]` holds `A` (`told=3`), and a burst is at `again[1] = 5.2 ms` (`heard=1,1`). `null4.c:413` sets `m->doubt = 1`.
  2. Next piece (`dp=+19200`): `null4.c:531` copies **`cam[NOW]` (our own solo pilot `A`) into `cam[THEIRS]`**; `null4.c:532` sets `m->trying = 1; m->tried = 1;`; `null4.c:537` swaps the burst into slot 0 and `A` into slot 1.
  3. Because `known == 1`, `null4.c:540` sets `long_ = 0`, so `m->silent[1]` stays `499.1 ms > GONE`. On the **same piece**, `null4.c:589` (`if (two && m->silent[1] > GONE) { two = 0; m->doubt = m->trying = m->tried = m->other = 0; }`) **cancels the trial immediately**, clears `trying=0, tried=0`, drops `two=0`, and leaves the burst in slot 0 and `A`'s own camera in `cam[THEIRS]` (`sight = 0`).
  4. `2.6 ms` later (`dp=+19220`), `A` re-enters slot 1 (`again[1] = 8.0 ms`), matches `cam[THEIRS]` (itself!), and `null4.c:587` sets `m->other = 1` with `m->seat = A`.
  5. **Measured impact:**
     - `D` (`12 s`): `70786/89378` (`79.20%`) dark (`other=72309`).
     - `E` (`20 s`): `130490/149082` (`87.53%`) dark; at `t=21.75 s`, **even after `cam[THEIRS]` expired at `STALE = 10 s` (`told=0,0,0`)**, `m->other` remains `1` forever because `A` stays at `m->seat` and `silent[1] == 0`.
     - `test_d_solo` (pure solo, **no `B` ever**): `rep=1` gives **`30107/40934` (`73.6%`) dark, `worst_dark = 3.89 s`** (`other=1 shown=0 told=3,0,3 trying=0 tried=0`).
- **Fix:** Inside `if (turn)` (`null4.c:540-541`), when `m->doubt` swaps slot 0 into slot 1 (or whenever `h[1]`), swap `m->silent[0]`/`m->silent[1]` and `m->again[0]`/`m->again[1]` (or clear `m->silent[1] = 0` when `h[1]`) even when `known == 1`, so `null4.c:589` cannot cancel a freshly started trial on the same piece. Also clear `m->cam[THEIRS]` when `m->silent[1] > GONE` at `null4.c:589` (and consider guarding `null4.c:587` with `!m->trying`).

### R4-3 — MINOR: `lines_say()` (`null4.c:331`) does not reset `c->run = 0`, causing spurious follow-up turns (`W1b`) and wiping `m->other`
- **Where:** `mods/analog/view/null4.c:325`, `331`, `392`, `543`, `588`, `593`
- **What happens:** Unlike `null4.c:330`, line `331` (`if ((!h[0] || whole) && c->run > t.last) { c->votes = -1; return 1; }`) leaves `c->run > t.last`.
  - Verified in `r4_checks` Section 8 (`W1b`): when `A` returned alone in slot 1 (`h[0]=0`) and `whole` turned at `p=1680` (`run0=260`), `p=1681` and `p=1682` fired two extra spurious turns (`run0=260, 261`), and `run0=261` remained armed for `365` pieces (`48 ms`) until `B` turned on at `p=2048`.
  - By inspection (not hit in `W1`, which turned via `votes`), when `whole == 1` returns via `null4.c:331` with `h[0] && h[1]`, `ours_too(m)` (`null4.c:392`) immediately evaluates true at `null4.c:588` on the same piece, wiping the `m->other = 1` that `null4.c:543` just set. Also note `null4.c:325` skips odd lines when `c->votes < 0 && h[0]`, so `whole == 1` with `h[0] == 1` takes ~2 fields (~33 ms) instead of 1 field.
- **Fix:** Add `c->run = 0;` at `null4.c:331` (track echo detection separately if needed), and optionally add `&& !whole` to `null4.c:325`.

### R4-4 — MINOR: Residual `>= 100 ms` stationary burst post-`STALE` and `m->moved` not cleared in `null4_gap()`
- **Where:** `mods/analog/view/null4.c:35`, `584`, `587`, `622-623`
- **What happens:**
  - `110 ms` and `150 ms` stationary pure FM noise bursts post-11 s-`STALE` exceed `THERE` (`100 ms`) and set `other = 1` (`bad=7363/37000` ≈ 0.97 s without repeating bursts; `100.0%` dark / `9.66 s` with repeating 10 ms bursts, latched by the same `seat` persistence as `E`). Much less likely than Round 3's `20.5 ms`, since Wi-Fi bursts are typically shorter than `100 ms`.
  - `null4_gap()` (`null4.c:622-623`) clears `m->tried = 0` after `GONE` (verified), leaving `m->moved` uncleared (`gap 100ms: moved=50000`, `gap 1000ms: other=0, moved=50000`; harmless after `GONE` since `other == 0` resets `moved` on the next `h[1]`).
- **Fix:** Add `m->moved = 0;` at `null4.c:623` (or `622`).

### R4-5 — NOTE: `2TX K3 2.5s anew` slipped from `12/12` (`17443357`) to `10/12` (`322937d9`)
- **Where:** `mods/analog/view/null4.c:525-527`, `585-586`, `590`
- **What happens:** Comparing `17443357` vs `322937d9` on `2TX K3 2.5s anew` (seeds `1..8, 20001..20004`): `17443357` passed `12/12` (`48..52/53` ours, `0` theirs), while `322937d9` passed `10/12` — **`seed 7` (`5/53` ours, `46/53` theirs, `-29.0 dB`)** and **`seed 20003` (`5/53` ours, `45/53` theirs, `-28.4 dB`)** failed, and the other 10 seeds each dropped 1 field (`theirs: 0 -> 1`, expected from `m->shown` waiting `8 ms` instead of `0.4 ms`). Trace confirms why: without `since_other`, once `K3 200 Hz` Doppler cleared `m->other`, `m->stays` turned `B` into slot 0 early (`1289 ms` on seed `7`, `568 ms` on seed `20003`) while `m->shown == 0` (`m->deaf == 0`). When `A` returned `anew` at `2.9 s`, `trying` put `A` into slot 0 at `2921 ms`, `cam[NOW]` learned `A` (no `DEAF`), and `doubt` kicked `A` back to slot 1 at `3021 ms`. Non-`anew` `2TX 2.5s` (`6/6`) and `2TX K3 5s` (`4/4`) remained `100.0%` ours, and the page already warns that restarting a drone while another VTX is on air may stay on the other picture.

---

## Check 3: Default-off behavior
- `view.c`, `mrc4.c`, and `iqlp.c` are completely unchanged from `17443357`.
- `mrc4_test` (`checksum 34bd85cb`) and `iqlp_test` (`checksum e8c2f75e`) pass unchanged.
- `iqreplay -x 1 -y 0` matches `-x 0 -y 0` field hashes bit-for-bit.

---

## Check 4: Is it good enough for the test page?

Yes, **with conditions**, for a standalone experimental test page where `block_others` is off by default and explicitly says `"simulated only, bench first, do not fly with it yet"`. `C`, `R3-2` (`20.5–90 ms`), `R3-3`, and `R3-4` are cleanly fixed, and setting-off behavior is untouched. The remaining solo lockouts (**R4-1**, **R4-2**) require fairly specific timing (`B` leaving within `125 ms` of `A` returning, or a burst hitting `~2.5 s` post-`anew`, both paired with repeating `>= 8 ms` bursts to produce sustained blackout).

**Conditions before recommending flight, promoting to the live site, or removing the experimental warning:**
1. Fix **R4-1** (invalidate `cam[THEIRS]` on `moved` / `silent[1] > MISSED`, and stop `null4.c:405` from forgetting and re-learning `THEIRS` while `m->shown == 1`).
2. Fix **R4-2** (preserve/swap `silent[]`/`again[]` on `turn` from `doubt` when `known == 1` so `null4.c:589` doesn't cancel the trial on the same piece; clear `cam[THEIRS]` on `GONE`).
3. Fix **R4-3** (`c->run = 0;` at `null4.c:331`) and **R4-4** (`m->moved = 0;` in `null4_gap()`).
4. Complete the real-goggles bench test (unclipped recording, CPU load past 280 s wrap, solo Wi-Fi/weak/multipath, PAL if applicable, two-TX `iqreplay`).

CONDITIONAL PASS
