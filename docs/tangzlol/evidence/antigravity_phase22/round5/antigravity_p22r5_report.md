# Review: Phase 22 Round 5 — Tangzlol-FPV Mod analog 0.4.0-b2 (`7b462c28`)

Scope: independent, read-only review of the delta from round 4 (`322937d9`) to `7b462c28`. No repository files modified (`git status -s` clean), no packages installed, no `adb`/USB/push/deploy. All builds and tests ran in `C:\Users\thani\.gemini\antigravity\brain\0dfa86c3-e9b2-4429-a7cd-f8db71032438\scratch\p22r5\` using `C:\Users\thani\tools\w64devkit\bin` (GCC), Python, and `C:\Users\thani\tzmod-iq\good_R8_60s.iqp` (read-only). `results_*.txt` and the regenerated numbers in the READMEs were not reviewed per prompt.

## Verification summary

| Check | Status | Result |
|---|---|---|
| `null4_test` (`-O2 -Wall -Wextra -Werror -std=gnu11`) | RUN | `null4: ok` (exit 0) |
| `null4_test` (`-O1 -g -fsanitize=undefined,float-divide-by-zero -fsanitize-undefined-trap-on-error`) | RUN | `null4: ok` (exit 0) |
| `mrc4_test` / `iqlp_test` (with `mrc4.c` linked) | RUN | `checksum 34bd85cb` (`mrc4: ok`) / `checksum e8c2f75e` (`iqlp: ok`) |
| Default-off diff (`view.c`, `mrc4.c`, `iqlp.c`, `mods/analog/tools/`) | RUN | Empty (`git diff 322937d9 7b462c28` = 0 lines) |
| `en.json` key match (`+page.svelte`, `about/+page.svelte`) | RUN | All 6 checked lines match verbatim (`EXACT: True`) |
| `r4_checks_r5` (sections 1–5, 7–10) & `test_d_solo_r5` | RUN | `C`, `D`, `E`, `test_d_solo_r5`, `R3-2` (`10..500 ms` ± repeat), `M1` (`rep=0/1`, `0..250 ms`), `M1b`, `M1d`, `W1`, `W1b`, `null4_gap` all fixed; `S1e` has no burst cuts; `M10` keeps `cam[THEIRS].sight` reset by line-crossing (see **R5-1**) |
| `r5_tips_attacks`, `r5_extra`, `cw_piece` | RUN | `tips()` solid on NTSC/PAL/weak-sync/dark/OSD/CFO-wrap down to `3.1 dB` combined; isolated noise/CW stay `max_tips <= 5` at `n=2048`. Found **R5-1** (`told < PROVEN`), **R5-2** (echo `>= 300 ns`), **R5-3** (`n <= 979` & CW at `n=1960/2952`), **R5-4** (`!m->sure && known == 1` burst inherits `tips[0]`) |
| `nullsim` matrix (`2TX K3 2.5s/0.5s anew`, etc.) | NOT RUN | Skipped per prompt (numbers being regenerated, PC busy with simulations) |
| `iqreplay -x 1 -y 0` vs `-x 0 -y 0` | NOT RUN | Unchanged since round 4 (`git diff` empty) |
| `tsc`, JS/TS test suite, NDK arm64 build, Clang NEON, real goggles, live radio, PAL camera, real Wi-Fi, 6-min wrap, flight | NOT RUN | Not available / not connected |

---

## Check 1: Round 4 findings (`R4-1` to `R4-5`)

| ID | Status | Evidence |
|---|---|---|
| R4-1 | **MOSTLY FIXED** (see **R5-1**) | `M1 rep=0` (`gap = 0..250 ms`): `0/37839 (0.0%)`, `other_end=0, shown_end=0`. `M1 rep=1` (`gap = 0..250 ms`): `0/74452 (0.0%)`, `other_end=0, shown_end=0` (`burst_cuts=59` at `150 ms`, `1` at `250 ms`). `M1d` (`6` seeds, `gap=30 ms, rep=1`): `6/6` `0/59526 (0.0%)`, `worst_dark=0.00 s`. `M1b` (`anew=0/1`, `burst=0/5/10 ms`): `6/6` `0.0%`. `S1e`: `bad=7089/129019`, `worst_dark=0.19 s`, `burst_cuts=0`, ends `other=1, shown=1, told=0,0,3` (`A` remains shown; the `7089` pieces ≈ `0.93 s` are the `SHOW = 1 s` wait after `B` leaves). Remaining sub-cases in **R5-1**. |
| R4-2 | **FIXED** | `C`: `0/91172 (0.00%)`; `D`: `0/89378 (0.00%)`; `E`: `0/149082 (0.00%)`; all `other=0, shown=0, burst_cuts=0`. `test_d_solo_r5` (`rep=0/1`): `0/41714` and `0/40934` (`0.0%`), `other=0, shown=0`. `17`-offset sweep (`b0 = on + 18800..19600`, step `50`): `bad_cases=0, worst_dark=0.00 s`. `null4.c:444` gates `doubt` on `here(m, 1)`; `null4.c:571-572` swaps `silent[]`/`again[]`/`tips[]`/`tip[]` when `known == 1 && h[1]` (after swap). See **R5-4** for the `!h[1]` sub-case. |
| R4-3 | **FIXED** | `null4.c:346` checks every line when `whole == 1`; `null4.c:353` resets `c->run = 0`. `W1`: single turn at `p=1547`, `run0=0, other=1, ours=26.7 dB`. `W1b`: single turn at `p=1680` with `run0=0` (remains `0` until `B` arrives at `p=2048`). `r5_tips_attacks` Sec 7 (`whole=1` with `h[0]=1 && h[1]=1`): `p=1546: run0=0 other=1 sight0=518.4ms ours=30.4dB`. |
| R4-4 | **FIXED** | `R3-2` (`10, 18.4, 20.5, 25, 31.5, 50, 90, 110, 150, 500 ms` post-11 s-`STALE`, both standalone and with repeating `10 ms` bursts): all `other_at_end=0, bad=0, worst_dark=0.00 s`. `m->moved` removed from `null4_t`; `null4_gap()` (`null4.c:657-659`) advances `m->without`, resets `tips[0] = tips[1] = 0` after `MOMENT`, and clears `doubt`/`trying`/`tried`/`other` after `GONE` (see **R5-5** for `cam[k].seen`). |
| R4-5 | NOT RUN | `seat`/`moved` removed; `nullsim` `2TX K3 2.5s/0.5s anew` matrix not re-run per prompt. Known `1/16` case at `0.5 s anew` remains documented by the developer. |

---

## Check 2: `tips()` / `here()`, solo lockouts, and strong echoes

### What held up in testing
- **Synthetic NTSC and realistic PAL 625i** (`983.04` samples/line, `312.5` lines/field, 3 broad + 2 post-eq + 3 pre-eq lines, and `+100 ppm`, `n=2048`, true post-MRC combined SNR = antenna SNR + 6 dB):
  - `10.0 / 6.0 / 4.6 dB`: `100.0%` seen (`1.7–2.3 ms` to first `tips >= 24`).
  - `3.1 dB`: `99.4%` NTSC (`4.5 ms`), `99.9%` PAL (`3.3 ms`).
  - `2.0 dB`: sharp cliff to `0.0%` (`max = 9..11`).
- **Weak sync, dark scene, OSD blacker-than-black** (`n=2048`):
  - `sync = 0.25` rad/sample (half of Air65's `0.513`): `100.0%` at `>= 6 dB`, `99.9%` at `4.6 dB`, `28.8%` at `3.1 dB` (`first = 93.9 ms`); `sync = 0.15` at `20 dB` per antenna: `100.0%`.
  - Dark scene and OSD black outlines (`blank - 0.3 * sync`): `100.0%` at `4.6 dB` per antenna (`10.6 dB` combined). (Dark scene / OSD at true `3.1 dB` combined: NOT RUN.)
- **Real recording `good_R8_60s.iqp`** (`16`-sample `level()` range `[-1.314, 1.245]` rad/sample, `-3.21` to `+3.04 MHz`):
  - Combined SNR (`+6 dB` MRC): `10.0 dB` `100.0%` (`2.3 ms`), `6.0 dB` `100.0%` (`6.4 ms`), `4.6 dB` `100.0%` (`first = 221.7 ms`, then `100.0%`), `3.1 dB` `68.2%` (`273.1 ms`), `2.0 dB` `34.7%` (`424.5 ms`), `1.0 dB` `9.7%`, `0.0 dB` `0.0%`.
  - CFO sweep `-5.5` to `+5.0 MHz` (including `atan2f` wrap past `-pi`): `99.9–100.0%` (`1.7–2.1 ms`). Even when sync tip wraps to `+pi`, the blank porch adjacent to it becomes the recurring line-rate minimum.
  - Periodic fades (`20 dB`): `0.5/0.5 ms` `100.0%`, `1.1/1.1 ms` `99.8%`, `2.1/2.1 ms` `99.4%`, `5.3/5.3 ms` `75.2%`, `2.1/5.3 ms` `21.2%`.
- **Isolated false positives** (`la = 0, n = 2048`): pure FM noise, narrowband FM noise, AM-pulsed 15.68 kHz noise, and unmodulated CW (`10..60 dB` and zero-noise) all stayed `max_tips <= 5` (`0.0%`). An FM tone at `15.68 kHz` (even `0.1 rad/sample`) naturally hits `max_tips = 48` (`100.0%`).
  *(Note: an initial run without `null4_lines` let `m.edge` swap the real camera into slot 1, falsely attributing slot 1's `tips` to noise; re-running isolated confirmed `max_tips <= 5`.)*

### Findings

### R5-1 — MINOR: `null4.c:433` overwrites `cam[THEIRS]` when `told < PROVEN`, and `M10` phase-crossing keeps `cam[THEIRS].sight` below `LOST`
- **Where:** `mods/analog/view/null4.c:365`, `398`, `431-436`
- **What happens:**
  1. When `m->shown == 1 && m->other == 1` and `B` has only decoded `1–2` fields (`cam[THEIRS].told < PROVEN`, ~50 ms window right after `shown` starts), if `B` leaves and `A` returns `anew` within `0..15 ms` (before `silent[1] > MISSED` calls `not_known()`), `null4.c:433` calls `tells(theirs, ...)`. Because `theirs->told < PROVEN`, `null4.c:398` calls `forget(theirs)` and returns `1`, silently training `cam[THEIRS]` on our own camera `A` with `m->other = 1`.
     - Measured (`r5_tips_attacks` Sec 4): `gap = 0, 5, 10, 15 ms` with `b_extra = 1` (`told2@boff = 2`) all give **`14726/14726 (100.0%)` bad** after `B` returns (`other_end=1, shown_end=0, told=3,0,3`). `gap >= 20 ms` recovers cleanly via `not_known()`.
  2. In `M10` (`r4_checks_r5` Sec 8, `B` at `976.25` instantly replaced by `C` at `976.80` with `0 ms` gap while `shown=1, other=1`), `C`'s lines drift across `B`'s widening `misfit()` window every `~113 ms` (`< LOST = 125 ms`), resetting `cam[THEIRS].sight` to `0` repeatedly (`sight = 10, 4, 48 ms` at `swap+1000, +2000, +15237`). `null4.c:433` therefore never forgets `theirs` or clears `other` over the entire `2 s` run. (For two cameras within `±50 ppm` starting near-aligned, overlap can last seconds.)
- **Fix:** In `null4.c:433`, if `m->other` is true and `theirs->told` is `1..2`, do not let `tells()` silently call `forget(theirs)` and re-seed onto a mismatched field — instead drop `m->other = 0; forget(theirs);` on mismatch (or track whether `theirs` was already mismatched while `shown == 1`). For the `M10` crossing case, require `tells(theirs, ...)` to match within `LOST` (or decrement `theirs->told` on mismatch without relying solely on `theirs->sight > LOST`).

### R5-2 — MINOR: Strong echo `>= 300 ns` (`>= 5` samples) is marked `other = 1` and actively nulled for `0.30–1.00 s` during a direct-path fade
- **Where:** `mods/analog/view/null4.c:306-314`, `618-619`, `624-625`, `639`
- **What happens:** Because `FEW = 8` (`0.5 ms`) replaces `b1`'s `8 ms` delay (root cause pre-existed in `b1`), a solo pilot's own strong echo delayed by `>= 300 ns` fails `misfit()` against `cam[OURS]` and sets `m->other = 1` immediately. If the direct path then fades or is blocked behind an obstacle, `m->stays` is inhibited while `other == 1` and `null4.c:639` nulls the echo until `slack` widens enough or `m->without` hits `SHOW = 1.0 s`.
- **Measured** (`r5_tips_attacks` Sec 5, solo pilot, `0 dB` echo, `0.8 s` / `1.5 s` direct fade):
  - `100 ns` (`2` samples): `other=0`, `0.00 s` dark during fade.
  - `300 ns` (`5` samples): `other=1`, `0.30 s` dark during fade (`2259/6000` at `0.8 s`; `2250/11250` at `1.5 s`).
  - `600 ns` (`9` samples): `other=1`, `0.80 s` / `0.83 s` dark during fade (+ `540..576` pieces ≈ `75 ms` after direct returns).
  - `1000..5000 ns` (`15..77` samples): `other=1`, full `1.00 s` (`SHOW`) dark during `1.5 s` fade (+ `15..588` pieces after direct returns).
- **Note:** Capped at `1.00 s` per fade and harmless while the direct path stays present (nulling the echo even reduces ghosting). Repeated `0.8–1.0 s` dropouts behind obstacles would repeatedly black out a clean echo.
- **Fix:** If `m->shown == 0 && !h[0] && h[1] && m->other`, consider checking `misfit()` at a small positive lag range (`+5..+80` samples) before treating a lone delayed copy of our own sync as another pilot, or shorten the lone-slot-1 blackout cap when `cam[THEIRS].told == 0`.

### R5-3 — MINOR: `tips()` does nothing for `n <= 979`, and strict `< low` tie-breaking saturates on constant zero-noise input at aligned `n`
- **Where:** `mods/analog/view/null4.c:294`, `296`
- **What happens:**
  1. `for (int at = 0; at + (int)A_LINE < n; at += (int)A_LINE)` executes 0 iterations when `n <= 979` (`(int)A_LINE`). In `r5_tips_attacks` Sec 1 (`n = 976, 900`) and Sec 9 (`n = 768`), `max_tips = 0` and `seen = 0.0%` permanently. Normal goggles `IQ8X4` frames are larger (up to `IQLP_MAX = 8192`, split into `2048`-sample pieces; `null4_iq` merges tails `< 3072`), so only repeated short frames `512..979` would trigger this.
  2. In `cw_piece.c` (`dc = 0`, exact constant `I=50, Q=20`), `if (v < low)` always picks `k = at` on ties. When `n` aligns with `A_LINE` modulo `NEXT` (`n = 1960` or `2952`, e.g., a frame tail piece in `null4_iq`), `tips` climbs to `48` (`n = 2016` and `2048` stay at `max_tips = 2` because `2048 - 979 - 979.6 = 89.4 >= NEXT`). Real CW with noise (`10..60 dB`) stayed `max_tips <= 4` at `n = 2048` (`n = 1960` with noise: NOT RUN).
- **Fix:** Add a check requiring a non-flat dip (e.g., `max_v - low > min_dip`, say `0.15f`) in `tips()`, and document/guard `n > (int)A_LINE` (or buffer across short frames if `IQ8X4` can ever emit `< 980`-sample frames repeatedly).

### R5-4 — MINOR: `null4.c:571` skips swapping `tips[]`/`tip[]`/`silent[]`/`again[]` when `known == 1 && !h[1]` (after swap)
- **Where:** `mods/analog/view/null4.c:541-542`, `568`, `571-572`
- **What happens:** Before `m->sure` is set, if `known == 1`, `A` drops out (`!h[0]`) on the same piece a pure FM noise burst arrives (`h[1]`), line `542` sets `turn = 1`, line `568` swaps the burst into slot 0 (`h[0]=1, h[1]=0`), and line `571` computes `long_ = h[1] = 0`, skipping the swap. The burst inherits `A`'s `tips[0] = 48` and `silent[0] = 0` (`r5_tips_attacks` Sec 6: stays `tips=48, sil=0.0 ms` through `p=70+` until `gone` turns `1` at `MISSED = 20 ms`).
- **Fix:** At `null4.c:571`, swap when `known == 1` unconditionally (`const int long_ = known > 1 ? like(p[0], was1) > like(p[0], was0) : 1;`), since the surviving transmitter came from slot 1.

### R5-5 — NOTE: Residual minor items (`tips()` CPU load, `null4_gap()` `seen`, `null4.c:574`)
- **Where:** `mods/analog/view/null4.c:574`, `600`, `658`
- When `h[q]` is 1 and either `gone == 1` or `tips[q] < 48` (e.g., during Wi-Fi bursts or weak/fading signal), `tips()` runs `42` calls to `level(..., 16)` = `672` samples of `mrc4_sum` + `42` `atan2f` per `2048`-sample piece (~33% extra `mrc4_sum` work per active slot). Benchmark on goggles.
- `null4_gap()` (`null4.c:658`) does not clear `m->cam[k].seen` after `MOMENT` (`r4_checks_r5` Sec 8: `seen0 = 3` after `100 ms` and `1000 ms` gaps). Low impact because resetting `sight = 0` still requires a fitting line and `!h` decrements `seen`.
- `null4.c:574` (`m->other = c == OURS && h[1];`) does not gate on `here(m, 1)` (e.g., if `whole == 1` turns while a burst is in slot 1). Safe in practice because `m->shown` requires `here(m, 1)` and `not_known()` clears `other` when the burst ends.

---

## Check 3: Default-off behavior
- `git diff 322937d9 7b462c28 -- mods/analog/view/view.c mods/analog/view/mrc4.c mods/analog/view/iqlp.c mods/analog/tools/` is empty.
- `mrc4_test` (`checksum 34bd85cb`) and `iqlp_test` (`checksum e8c2f75e`) pass unchanged.
- `iqreplay -x 1 -y 0` vs `-x 0 -y 0`: NOT RUN this round (code unchanged since round 4).

---

## Check 4: Website new sentences (Thai & English)
Verified exact matches in `host/web/src/routes/+page.svelte:96, 98`, `host/web/src/routes/about/+page.svelte:41, 43`, and `host/web/lang/en.json:922, 924, 1015, 1017`.

1. Appended to "ภาพไหนคือของคุณ" / "Which picture is yours":
   - TH: `ถ้าภาพของคุณเองหายไปหลายวินาทีทั้งที่โดรนเปิดอยู่ ให้ทำแบบเดียวกัน`
   - EN: `If your own picture stays away for some seconds although your drone is on, do the same.`
   - **TRUE** — toggling off/on calls `null4_reset()` and clears any latched state.
2. New bullet "แก้จาก 0.4.0-b1" / "Fixed since 0.4.0-b1":
   - TH: `ตอนนี้แว่นนับเฉพาะสัญญาณที่มีภาพจากกล้องเป็นโดรนอีกลำ ในการจำลองอาการนี้ไม่เกิดอีก แต่ยังไม่ได้ลองบนแว่น`
   - EN: `The goggles now count only a signal with a camera's picture in it as another drone. In the simulation this no longer happens; it has not been tried on goggles.`
   - **MOSTLY TRUE** — the b1 solo-restart + frequent-bursts blackout is fixed in all simulations run here (`C`, `D`, `E`, `test_d_solo_r5`, `R3-2` up to `500 ms`, `17`-offset sweep, `M1`/`M1b`/`M1d`). Technically, `tips()` checks for periodic ~15.7 kHz FM dips rather than a decoded camera picture (a `15.68 kHz` FM tone or zero-noise CW at `n = 1960/2952` triggers it, and `null4.c:574` does not check `here(m, 1)`), so phrasing it as "line syncs from a camera" would be slightly more exact. Fine as-is for the experimental test page.

---

## Check 5: Verdict for the test page & prerequisites before flight

**Yes — good enough for the standalone experimental test page** (`block_others` off by default, marked simulated-only / bench first / do not fly). All round 4 `MAJOR` blackouts (`R4-1` main paths, `R4-2`) and both `MINOR` code bugs (`R4-3`, `R4-4`) are fixed; zero `BLOCKER` and zero `MAJOR` findings remain; `null4_test` passes `-Werror` and UBSan trap mode; default-off code is untouched.

**Before recommending flight or promoting to the live site:**
1. Fix **R5-1** (`tells(theirs, ...)` mismatch when `told < PROVEN` at `null4.c:433`, plus `M10` crossing reset of `theirs->sight`).
2. Address or document **R5-2** (solo pilot with `>= 300 ns` strong echo losing the lone echo for `0.30–1.00 s` during direct-path fades).
3. Fix **R5-3** (add a minimum dip check in `tips()` to prevent constant-signal ties at aligned `n`; guard or confirm `IQ8X4` never repeatedly sends `n <= 979`) and **R5-4** (`null4.c:571` swap when `known == 1`).
4. Finish regenerating b2 `results_*.txt`/README numbers and run the full test suite (`tsc`, JS/TS tests, NDK arm64 build).
5. Complete real-goggles bench tests: CPU load with `tips()` active during bursts and `gone == 1`, past the 280 s `pos` wrap, unclipped four-antenna recording, solo Wi-Fi/weak/strong-echo/PAL cameras, and two-VTX `iqreplay`.

PASS
