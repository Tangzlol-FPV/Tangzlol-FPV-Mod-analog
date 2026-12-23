# Review: Phase 22 Round 1 — Tangzlol-FPV Mod analog 0.4.0-b1 (`b2152be2`)

Scope: read-only review of commit `b2152be2` vs base `534c1901` (`0.3.9-b5`).
No repo files modified, no packages installed, no `adb`/USB/deploy. All builds and tests ran in `C:\Users\thani\tzmod-review\p22r1-ag-scratch\` using `C:\Users\thani\tools\w64devkit\bin` (GCC 16.2.0, Python 3.14.2) and `C:\Users\thani\tzmod-iq\good_R8_60s.iqp` (read-only).

## Summary of verification

| Check | Status | Result |
|---|---|---|
| `mrc4_test` base (`534c1901`) vs head (`b2152be2`) | RUN | Identical output, `checksum 34bd85cb`, `mrc4: ok` |
| `iqlp_test` base (`534c1901`) vs head (`b2152be2`) | RUN | Identical output, `checksum e8c2f75e`, `iqlp: ok` |
| `null4_test` (`-O2 -Wall -Wextra -Werror -std=gnu11`) | RUN | `null4: ok` (exit 0) |
| `null4_test` with `-fsanitize=undefined -fsanitize-undefined-trap-on-error` | RUN | `null4: ok` (exit 0) |
| `iqreplay` build + no-arg invocation | RUN | Compiles cleanly with `-O1 -Wall -Wextra`, exits 2 with `usage: iqreplay` |
| Custom edge/wrap/state tests (`edge_test`..`edge_test4`, normal + UBSan trap) | RUN | Reproduced 3 real bugs (see F2, F4, F6 below) |
| `nullsim` independent runs (`seeds 9001..9004`, 20 cases incl. solo stress & rx skew) | RUN | Reproduced major solo-pilot regressions (see F1, F3 below) |
| `en.json` key check + SPDX check + Thai/English comparison | RUN | 0 missing keys; text/wording issues in F10 below |
| `settings_test` | RUN (Windows limit) | Exits 3 (`mkstemp("/tmp/tg-settings-XXXXXX")` fails on Windows, pre-existing) |
| `tsc`, full 441-test suite, `pnpm test`, NDK arm64 build/UB/NEON/cost | NOT RUN | No Linux headers, Node/pnpm, or Android NDK in this environment |
| Goggles / live radio / PAL / Wi-Fi / flight | NOT RUN | Goggles not connected |

**Default-off safety:** When `block_others` is `0` (default in `mod.json:130` and `settings.c:39`), `null_set()` is `0`, `cp_set()` matches `534c1901`, `flags` in `view.c:1315-1318` are unchanged, `clean()` takes the exact `mrc4_iq`/`mrc4_phase` path, `fields_tell()` skips the mutex lock and `g_our_lines` write, `flight_report()` skips the `other one` suffix, and `mrc4_test`/`iqlp_test` checksums are identical.

**Why `HOLD`:** Although setting-off behavior matches `0.3.9-b5`, the new `null4.c` tracker has reproducible bugs — most critically **F1**, where a **solo pilot** with only Wi-Fi-like noise bursts loses signal / restarts for ~4 s and `null4.c` **actively nulls the pilot's real drone** for >= 1 s (dropping median SINR from `+24.2 dB` to `-3.7 dB` and fields from `76.0%` to `41.2%`, worst seed `21%`) — plus `m->doubt` staying armed after `two -> 0` (F2), a `uint32_t` wrap zombie at ~4 m 40 s (F4), stale `g_our_lines` injection on live toggle (F5), `to_bytes` subnormal overflow with `dc=0` (F6), and log truncation / doc overstatements. Fix F1, F2, F4, F5, F6, F8, F10 and re-verify on the bench before handing `0.4.0-b1` to testers.

---

## Findings

### F1 — MAJOR (solo-pilot regression): after a >3.3 s absence or camera restart with Wi-Fi-like bursts, `null4` locks onto bursts in slot 0 and actively nulls the solo pilot's drone
- **Where:** `mods/analog/view/null4.c:470-472`, `483`, `496`, `547`, `554`
- **What happens:**
  - Verified with `nullsim` (`-sir 200 -burst 0 -secs 5.5 -away 0.4 -until 4.2 -anew 100300`, seeds `9001..9004`, **no second VTX**):
    - MRC (`-mode 0`): median `+24.2 dB`, 10% `-0.1 dB`, **`76.0%` fields ours (worst `68%`)**.
    - `null4` (`-mode 1`): median **`-3.7 dB`**, 10% **`-12.0 dB`**, **`41.2%` fields ours (worst `21%`)**.
    - Per-seed `null4` results: seed 9001: `76/77`; seed 9002: **`18/77`** (med `-10.6 dB`); seed 9003: **`16/77`** (med `-15.8 dB`); seed 9004: **`17/77`** (med `-13.1 dB`).
  - Trace of seed 9002 (`-trace 500`):
    - At `3937.50 ms` (during the dropout), slot 0 latched onto a burst (`own 88491 -> 41950`, `heard 1 0`), resetting `m->silent[0] = 0` because `AGAIN = 3` (0.4 ms) is shorter than a 0.1–1.3 ms burst.
    - When the solo pilot's drone returned at `4200 ms`, it was placed in slot 1 (`heard 0 1`).
    - Because `m->sure == 1` (`null4.c:496` skipped) and `m->cam[OURS].told == 3` (`null4.c:483` skipped), and the restarted camera no longer matched the stale `cam[OURS]` line phase (`lines_say` skipped), `null4` **kept the dead burst direction in slot 0 and actively nulled the solo pilot's real drone (`-6.0` to `-21.5 dB` SINR) for a full `SHOW = 1.0 s`** (`4200 ms -> 5184 ms`), until `m->silent[0] > SHOW` finally set `shown = 1`. Because `null4` was nulling the drone, `fm_cvbs_field` never decoded it during that second either.
    - Worse, if bursts keep landing in slot 0's frozen direction every `< 1 s`, `m->silent[0]` resets each time and the drone stays nulled indefinitely.
  - Note: without `-anew`, seed 9001 recovered (`76/77`, `turned 2`) because `cam[OURS]` still matched, though past `CLOSE` (~3.3 s) even a non-restarted camera loses `lines_say`.
- **Fix:**
  1. Do not let brief non-video bursts hold slot 0 when `lost(m, pos)` is true (or `m->cam[OURS].told == 0`): require more persistence (or reset `m->silent[0]` only after sustained energy/video rather than `AGAIN = 3` = 0.4 ms) when `m->cam[OURS].sight > LOST`.
  2. When `h[1]` is continuously heard (`m->again[1]`, say `> 50 ms`) while `h[0] == 0` and `lost(m, pos)` is true (so `cam[OURS]` can no longer identify the old camera by lines anyway), switch `m->shown = 1` (or promote `p[1]` to `NOW` to test whether it decodes as video) instead of nulling `p[1]` for a full `SHOW = 1.0 s`.

### F2 — MAJOR: `m->doubt` stays armed at `1` after the other transmitter disappears (`two -> 0`), causing an immediate false swap on a later unrelated burst
- **Where:** `mods/analog/view/null4.c:400`, `403`, `510-516`, `552-553`
- **What happens:**
  - `m->doubt` is cleared only in `anew()` (line 386), `tells(ours)` (line 396), or line 513 when `h[1] && (h[0] || m->trying)`. It is **not** cleared when `m->silent[1] > GONE` (`two = 0`) at line 553.
  - Reproduced in `edge_test4`:
    ```
    test6 before weights: doubt=1 trying=3 tried=0 now.told=3 known=2
    test6 after weights (other gone, two->0): doubt=1 trying=3 tried=0 known=1
    test6 after burst: doubt=0 trying=1 tried=1 known=1 turned=1 heard=1,0 p0=(21.7,23.1) p1=(0.0,0.0)
    ```
    When the other source vanished, `doubt` remained `1`; a subsequent burst in a completely different direction (`p1=(21.7,23.1)`) immediately triggered `turned=1` and swapped slot 0 off the pilot's drone onto the burst.
- **Fix:** Clear `m->doubt = 0` when `m->silent[1] > GONE` (at line 553, right where `two = 0`), and when `m->trying` and `m->silent[1] > GONE`, also clear `m->trying = 0` (since there is no longer a second transmitter to fall back to).

### F3 — MAJOR (contingent on real goggles hardware): 30 ns receiver timing skew causes `null4` to degrade a solo pilot by 4.3 dB median / 6.6 dB worst-10% vs MRC
- **Where:** `mods/analog/view/null4.c:473-474`, `docs/tangzlol/evidence/null4/README.md:42`
- **What happens:**
  - Independent `nullsim` run with **nobody else on the channel** (`-sir 200 -ns 30`, seeds `9001..9004`):
    - MRC: median `15.4 dB`, 10% `12.4 dB`, `100.0%` fields.
    - `null4`: median **`11.1 dB`** (`-4.3 dB`), 10% **`5.8 dB`** (`-6.6 dB`), `100.0%` fields.
  - Trace of seed 9001: `null4` misinterprets the time-skewed copy of our own FM signal across antennas as a second transmitter (`other 5047`, `known 2`, `turned 6`, `flips 6`, `bad 12.94%`, 1% SINR `-4.4 dB`) and nulls part of our own signal.
  - Note: at `10 ns` skew with an equal interferer, `null4` still scored `19.4 dB / 100%`; even at `30 ns` with an equal interferer, it scored `13.5 dB / 96.7%` vs MRC `0.7 dB / 0.5%`. So this matters specifically if the goggles' four receivers differ significantly in delay/phase response — which is currently unmeasured.
- **Fix:** Measure on real goggles first (Step 1 of bench test below: check both `beside` and `other one %` in `radio.log` with a single strong transmitter). If real goggles show `other one %` elevated when alone, raise `STANDS`/`BESIDE` or require `like`/line-mismatch evidence before treating a weak second eigenvalue as another transmitter. (Also mention this explicitly in README "Trying it out" step 1.)

### F4 — MAJOR: `m->cam[THEIRS]` (and `m->cam[NOW]`) are never expired and wrap at `2^32` samples (279.6 s = 4 min 40 s), resurrecting as active zombies
- **Where:** `mods/analog/view/null4.c:420-421`, `337`, `293`
- **What happens:**
  - `null4_weights` expires `m->cam[OURS]` at `|int32_t(pos - line0)| > STALE` (10 s), but never expires `m->cam[THEIRS]` (`cam[2]`) or `m->cam[NOW]` (`cam[1]`).
  - `2^32 / 15360000 = 279.6 s` (4 min 40 s — well inside a normal flight). When `pos` wraps back near `cam[THEIRS].line0`, `(int32_t)(pos - line0)` becomes small and positive again, so `walk()` returns `1` for ~3.3 s every 4 m 40 s.
  - Reproduced in `edge_test2`:
    ```
    test5 cam[THEIRS]: told=3 line0=1281738
    test5 after 2^32 wrap: cam[THEIRS].told=3 diff=10000 vague=0.762 (< 6.0 -> ACTIVE ZOMBIE)
    ```
- **Fix:** In `null4_weights` (lines 420-421), expire `cam[1]` and `cam[2]` the same way (`for (int k = 1; k < 3; k++) if (m->cam[k].told && (int32_t)(pos - m->cam[k].line0) ...)` -> `forget(&m->cam[k])`), since `walk()` stops working past ~3.3 s anyway (`STALE = 10 s`).

### F5 — MINOR: live `block_others` off -> on toggle (`cp_offload=0`) can inject a stale `g_our_lines` entry into the freshly reset `null4_t`
- **Where:** `mods/analog/view/view.c:575-581`, `654-656`
- **What happens:** `static uint32_t told` in `null_others()` is not updated when `null_want != null_on` calls `null4_reset(&nl)`. If `fields_tell()` wrote a new `g_our_lines` right before `g_null` flipped to `0`, then when the pilot toggles `block_others` back `1` (same `b->run`) to re-pick their drone, `null_others()` sees `ln.n != told && ln.run == run` and immediately feeds that stale pre-toggle line timing into the fresh `nl`.
- **Fix:** Pass the reset event (or clear/sync `told = ln.n` whenever `null_want` transitions `0 -> 1`).

### F6 — MINOR: `to_bytes()` overflows to `+Inf` -> `W = {0,0,0,0,0,0,0,0}` on subnormal `p[0]` when `dc == 0`
- **Where:** `mods/analog/view/null4.c:251-253`
- **What happens:**
  - Verified in `edge_test`/`edge_test3`/`edge_test4` (both `-O2` and `-O0`, and UBSan trap exit 0 because `lrintf(+Inf)` is not trapped by GCC UBSan on x86-64): after a strong signal followed by 211 pieces (~28 ms) of pure silence with `dc == 0`, `part(..., SLOW)` decays every entry of `p[0]` to `FLT_TRUE_MIN = 1.4013e-45f`. Then `null4.c:562` uses `LOAD_OLD * mean = 2e-8f`, yielding `w[i] = 7.0e-38f`, `sum = 5.6e-37f`, so `254 / sum` and `127 / top` both overflow `float` to `+Inf`. On x86-64 `(int8_t)lrintf(+Inf)` evaluates to `0`, leaving `m->W = {0,0,0,0,0,0,0,0}` (silencing all output for the rest of the silence). On arm64 `fcvtzs` behavior differs.
  - Note: on real goggles (`dc = 2` or `3`), `R[a][a]` is floored at `>= 0.5`, so `dc=3` stayed clean across 300 silent pieces (`bad=0`, `p0=(1.06, 0.10)`, `W=58,-5,...`). Still a latent bug in `null4.c`'s public API (`null4_iq` accepts `dc = 0`).
- **Fix:** Change `null4.c:251` from `if (!(sum > 0))` to `if (!(sum > 1e-30f) || !isfinite(sum))` (or guard `top`).

### F7 — MINOR: `m->trying` can remain stuck at `1` on a continuous non-video interferer
- **Where:** `mods/analog/view/null4.c:400`, `509-516`
- **What happens:** `++m->trying > DOUBT` only executes inside `null4_lines()`, which only runs when `fm_cvbs_field()` emits a locked field. If `m->doubt` swaps onto a continuous non-video carrier (or undecodable signal) that causes `fm_cvbs` to unlock while staying `h[0] == 1` (`m->silent[0] <= MISSED`), `m->trying` stays `1` indefinitely until that carrier drops for `> 20 ms`.
- **Fix:** Also track elapsed samples while `m->trying` is set in `null4_weights()` and force `m->doubt = 1` after e.g. `DOUBT * RATE / 50` (~0.32 s) even if `null4_lines()` has not been called.

### F8 — MINOR: `view.c` log buffer truncation (`share[160]` and `flight_log` `line[640]`)
- **Where:** `mods/analog/view/view.c:994`, `1046`, `1071-1086`
- **What happens:**
  - `share` is `160` bytes. When `antennas` (~29 B), `other one ...` (~87–95 B), and `headband ...` (~86 B) are all populated, total length reaches ~205 B. `snprintf(share + k, sizeof share - k, ...)` avoids buffer overflow, but silently truncates the `headband` telemetry mid-line.
  - `flight_log`'s `line[640]` (matching `later.h:24` `text[640]`) can also approach/exceed 640 B when `share`, `lat`, `alarms`, `late`, and `set` are all active (~760 B worst case), silently truncating the tail.
- **Fix:** Enlarge `share` to `256` (and check whether `later.h`'s `text` should grow or move `other one` to a separate log line when needed).

### F9 — MINOR: lost-sample & replay discrepancies
- **`mods/analog/view/view.c:582`**: `b->lost` advances `m->silent[q]`, but does not advance `m->cam[k].sight`. After a long USB drop, `by_the_lines()` waits an extra `LOST` (0.125 s) of received samples before checking `THEIRS`/`NOW` (even though `lost(m, pos)` already sees the gap via `b->pos`). **Fix:** also saturate-add `b->lost` to `m->cam[k].sight`.
- **`mods/analog/test/iqreplay.c:200-202`**: unlike `view.c:582`, `iqreplay` does not advance `others.silent[q]` by `lost` for `IQP_FMT_IQ8X4` frames. Since a 123 MB/s `IQ8X4` recording on SD card is expected to have gaps (`mods/analog/README.md:510-512`), offline `-x 1` replays will behave differently across gaps than `view.c`. **Fix:** add the same saturating `silent[q] += lost` loop before `null4_iq()`.
- **`mods/analog/test/iqreplay.c:103`**: in `beside()`, clamp `e[2]`/`e[4]`/`e[6]` with `fmax(..., 0)` before adding `1e-9` so a tiny negative Jacobi rounding error can never affect the ratio.
- **`mods/analog/view/view.c:829`**: `replay()` does not increment `r->run` when rewinding at EOF, so `null_others()` keeps stale `null4_t` state across the loop discontinuity. **Fix:** increment `r->run` on `rewind(fp)`.

### F10 — MINOR: texts, documentation, and evidence precision
- **`mods/analog/mod.json:132` and `host/web/src/lib/mod-th.ts:63`**: English says `"another video transmitter on your channel is cancelled out and your picture stays. Also against bursts of Wi-Fi."` (unconditional phrasing before `"Simulated only, not yet tried on goggles."`). Thai `mod-th.ts:63` is slightly softer on Wi-Fi (`"ช่วยเรื่อง Wi-Fi ที่แทรกเป็นช่วงด้วย"` = "helps with intermittent Wi-Fi"). Both omit caveats present on the site (same direction, receiver overload, several interferers, PAL untried, 1 s switchover when silent). Soften to `"tries to cancel out"` / `"may help against bursts of Wi-Fi"` and note `"All four"` must be selected (setting does nothing on `Two combined` / `Best one`).
- **`host/web/src/routes/+page.svelte:95`, `about/+page.svelte:40`, and `host/web/lang/en.json`**: `"This also works against the bands of noise from 5.8 GHz Wi-Fi."` overstates what was tested — the simulation only used synthetic narrowband noise bursts from one Rician direction, not real wideband Wi-Fi. Soften to `"should also help against bursts of 5.8 GHz Wi-Fi (tested only with simulated noise bursts)"`. Also mention in bullet 2 that after >10 s absence (or a camera restart while another VTX is on), it may stay on the other picture until toggled off/on.
- **`mods/analog/README.md:465-466`**: `"to 1.7 samples (0.1 us) after 2.5 s without a field, and 18 after 10 s"` omits that those are **RMS** errors; the 99% figures in `docs/tangzlol/evidence/null4/results_drift.txt:5-6` are **5.6–5.9 samples** (2.5 s) and **44.7–45.1 samples** (10 s). Also `lines.c`/`drift.py` used a straight-line batch fit, not `null4.c`'s Kalman filter.
- **`mods/analog/README.md:495`**: the summary table shows only `"gone for 5 s and switched on anew"` (`99.9%`), omitting the weaker rows in `results_away.txt:11-12` (`0.5 s, its camera on anew, K3`: **`93.6%`, worst run `0%`**; `2.5 s, its camera on anew, K3`: **`94.5%`, worst run `74%`**), as well as `results_wild.txt:12` (`6 dB an antenna, equal`: worst run `36%`) and `results_wild.txt:13` (`both at the start, ours +6 dB`: `88.8%`, worst `79%`).
- **`host/web/lang/en.json`**: verified **0 missing keys** across `mod-th.ts` (124), `+page.svelte` (96), and `about/+page.svelte` (91). `mod.json`'s `block_others` `label` and `help` match `mod-th.ts` and `en.json`. Thai and English match accurately on the 0.4.0-b1 news/about entries aside from the minor Wi-Fi nuance above.
- **SPDX/credits:** All new files (`null4.h`, `null4.c`, `null4_test.c`, `null4.test.ts`, `nullsim.c`, `lines.c`, `drift.py`, `cases.py`) carry `SPDX-License-Identifier: AGPL-3.0-or-later` and `Tangzlol_FPV` copyright where applicable. (`device/lib/ui/draw.c` and `host/web/src/lib/mod-th.ts` lack SPDX lines — pre-existing, unchanged headers.)

### F11 — NOTE: remaining `null4.c` item-1 checks (clean)
- **Out-of-bounds reads in `misfit()` / `step()` (`null4.c:280-309`):** Verified safe. `walk()` gates `off < CLOSE (6.0)` so `3 <= slack <= 11` (`NaN` fails `< CLOSE`). `step()` enforces `i >= BEFORE (34)` and `at < n - 128` (`lrint(at) <= n - 128`). Worst-case indices: `before` `[i-34, i-23]` >= 0; `tip` `[i-8+slack, i+21]` (len `<= 62 = LONG`); `porch` `[i+65+slack, i+122]` <= `n - 6 < n`.
- **`mrc4_sum()` `int16_t` range (`mrc4.c:83-89, 144-167`):** `sum(|W|) <= 254` and `|W[j]| <= 127`. For `dc in 0..3` and `x in [-128, 127]`, `|b| <= 191` and `|y| <= 32449` (`edge_test` measured `min=-32512, max=32449` for `dc=0..3` extremes). No `int16_t` wrap or intermediate `vmlal_s8` overflow.
- **`null4.c` vector types & alignment (`null4.c:57-74, 222-243`):** `looks_t` is `_Alignas(16)`, `LOOKS = 192` (multiple of 4), `l->n = n / STEP & ~3 <= 192` so all `AT`/`PUT` accesses are 16-byte aligned and in bounds. `four_t`/`fouri_t` have `may_alias`. `gather()` uses `memcpy(&b, s + 8 * STEP * i, sizeof b)` so unaligned `s` is safe; max byte read is `8*(n-16)+8 < 8*n`. (Actual arm64 Clang compilation and NEON execution: **NOT RUN**.)
- **`null4_lines()` validation (`null4.c:355-374, 389-405`):** Rejects `NaN`, `Inf`, `0`, negatives, and out-of-range sizes. Out-of-order earlier `line0` has `L < 1`, so `told >= PROVEN` rejects it (verified in `edge_test2`: `told` stays 3). Note: `null4.c:393, 399` decrements `theirs->told` / `now->told` on mismatch (only when `>= PROVEN`, so never negative).
- **`null4_c` `rsqrt4` (`null4.c:65-72`), `chol`/`solve` (`101-125`), `strongest` (`128-149`), `alike` (`211-219`), `log10f` (`570`):** All denominators/radicands bounded away from 0 and non-negative; `cc <= SAME (0.15)` bounds `d <= 1.176`.
- **`view.c` threads/locks & transitions:** `g_null` (atomic relaxed), `g_our_lines` (under `C.mu`), and `g_nulled` (under `C.mu`) have no data races. All transitions across `combine`, `cp_offload`, and `block_others` restart iff `combine`, `wide`, `shape`, or `cp_set()` changes (`view.c:1392-1396`), except note `view.c:1396` also applies live for `file` / `fixed_flags`. `channel_filter=0` adds `+IQLP_LATE (3)` in `view.c:717` and `iqreplay.c:230`, matching `iqlp_phase()`'s 3-sample delay (`iqlp.c:84`). Note `null4.c:487` vs `518`: minor asymmetry where `if (turn)` does not clear `votes < 0 -> 0` (harmless because `VOTES = 2`).
- **PAL and non-Air65 cameras (`null4.c:47-50, 280-288`):** Standard PAL line (983.04 samples), field (312.5 lines), H-sync (72.2 samples), and vertical interval fit `FIRST = 9`, `LAST = 3`, `tip`, and `porch` in theory (untested). However, `results_drift.txt:25-31` shows Air65's active video already reaches `-32` (`0.41..0.97`), so `before` (`at - 34 .. at - 23`) overlaps active video on active lines (safe when video >= blanking, could fail if strong negative chroma hits the right edge), and a camera with shorter H-sync or shorter back porch (`+120..+128` already has active video) could hit `misfit = 1.0`.
- **`gain.h` interaction:** `GAIN_FAST_DB = 9` dB gives `like = 0.63 > FAR = 0.4` (safe); an upward gain jump `>= 14 dB` gives `like < 0.4`, blanking for at most `MOMENT` (3 ms). Confirmed with `solo: gain step 15 dB` (`24.8 dB / 100%` vs MRC `24.8 dB / 100%`).

### F12 — NOTE: simulation gaps ("kinder than goggles")
In addition to what `docs/tangzlol/evidence/null4/README.md` already discloses:
1. **`dcq = 0` by default (`nullsim.c:117`):** `cases.py` never passes `-dc 3` (20 MHz) or `-dc 2` (10 MHz), so none of the `results_*.txt` tables include the `-dc/4` quantization bias present on real goggles.
2. **`mode = 0` uses `cp_mrc4_weights`, not `mrc4.c` (`nullsim.c:167`):** compares `null4` against the CP-core algorithm rather than goggles `mrc4.c` (with `cp_offload` off).
3. **`-deg 0` does not test identical steering vectors (`nullsim.c:75`):** `chan_new()` adds random per-antenna phase `(a == 2 ? 2*M_PI*uni() : 0) + (a == 1 || a == 2 ? 0 : 0.6*gau())`, so our `-deg 0` run still got `21.2 dB / 100%` instead of collapsing.
4. **No `offset_remove` in `rx_piece()` (`nullsim.c:98-103`)**, instantaneous downward AGC with no command lag or LNA compression (`nullsim.c:147`), `ns = 0` (perfectly matched receivers, no IQ imbalance or passband ripple), synthetic narrowband single-direction noise bursts rather than real wideband 5.8 GHz Wi-Fi, single discrete echo (`nullsim.c:154`), same recorded camera for both transmitters (`from=5.0`, `from2=31.7`, `q2=44.3`), `ppm = 0` except in `results_clocks`, no stream gaps (`b->lost`), no threads/load/CPU timing, no runs past 279.6 s wrap, no PAL, and `the best possible:` lines are stripped by `cases.py:29`.
5. **Independent fresh-seed confirmation (`seeds 9001..9004`):**

| Case | MRC (`med / 10% / fields% / worst`) | `null4` (`med / 10% / fields% / worst`) |
|---|---|---|
| `solo: nobody else` | `25.3 / 23.5 / 100.0% / 100%` | `25.4 / 23.6 / 100.0% / 100%` |
| `solo: echo -3dB 500ns` | `7.8 / 2.7 / 100.0% / 100%` | `22.2 / 18.0 / 100.0% / 100%` |
| `solo: echo -3dB 2000ns` | `7.2 / 2.0 / 90.6% / 81%` | `23.3 / 20.1 / 100.0% / 100%` |
| `solo: echo 0dB 2000ns` | `4.2 / 0.8 / 45.8% / 38%` | `23.4 / 19.3 / 100.0% / 100%` |
| `solo: weak -3dB K0 200Hz` | `1.6 / -4.8 / 14.6% / 11%` | `2.8 / -0.6 / 66.5% / 60%` |
| `solo: weak -6dB K10 200Hz` | `-1.6 / -4.5 / 0.0% / 0%` | `0.1 / -1.9 / 2.8% / 0%` |
| `solo: weak -9dB K10 200Hz` | `-5.8 / -9.1 / 0.0% / 0%` | `-3.1 / -5.4 / 0.0% / 0%` |
| `solo: bursts -10dB K0` | `22.6 / -14.1 / 1.4% / 0%` | `24.2 / 12.7 / 99.1% / 98%` |
| `solo: restart 4s + echo` | `11.8 / 6.3 / 100.0% / 100%` | `21.3 / 16.9 / 99.7% / 99%` |
| **`solo: restart 4s + burst`** | **`24.2 / -0.1 / 76.0% / 68%`** | **`-3.7 / -12.0 / 41.2% / 21%`** |
| **`solo: rx skew 30 ns`** | **`15.4 / 12.4 / 100.0% / 100%`** | **`11.1 / 5.8 / 100.0% / 100%`** |
| `solo: gain step 15 dB` | `24.8 / 21.5 / 100.0% / 100%` | `24.8 / 22.1 / 100.0% / 100%` |
| `ours +10 dB` | `17.1 / 13.4 / 99.5% / 98%` | `23.5 / 21.3 / 100.0% / 100%` |
| `equal, K3 200 Hz` | `1.6 / -6.4 / 0.9% / 0%` | `23.0 / 19.4 / 100.0% / 100%` |
| `equal, K3 500 Hz` | `1.4 / -6.5 / 1.4% / 0%` | `20.1 / 15.1 / 98.6% / 94%` |
| `equal, K3, rx skew 10 ns` | `1.4 / -6.6 / 1.4% / 0%` | `19.4 / 16.0 / 100.0% / 100%` |
| `equal, K3, rx skew 30 ns` | `0.7 / -6.9 / 0.5% / 0%` | `13.5 / 8.2 / 96.7% / 94%` |
| `equal, 0 deg (same dir)` | `0.9 / -0.8 / 8.5% / 4%` | `21.2 / 19.9 / 100.0% / 100%` |
| `ours -10 dB, K3 200 Hz` | `-14.6 / -22.5 / 0.0% / 0%` | `21.4 / 17.7 / 100.0% / 100%` |
| `0.5 s, cam anew, K3` | `0.2 / -8.1 / 0.5% / 0%` | `22.2 / 18.6 / 100.0% / 100%` |

---

## Goggle validation required before flying (`README.md` "Trying it out" is NOT enough)

The README's 3-step order starts in the right direction (one TX + `record_iq` first, then two TX on the ground, then flight), **but omits critical checks**: CPU load / lost samples / late rows with one TX, receiver clipping vs noise floor in `beside`, solo-pilot regressions (weak signal, power-cycle near Wi-Fi, toggle off/on), runs past 4 m 40 s (`uint32_t` wrap), and `channel_filter` / `cp_offload` toggle behavior. Required order before flying:

1. **Setting off sanity check:** Confirm `0.4.0-b1` with `block_others=0` matches `0.3.9-b5` on the bench (picture, HUD, `radio.log` CPU/lost/late, `cp_offload=1` active).
2. **One strong transmitter, unclipped (`block_others=1`, bench):**
   - Check `radio.log` over **at least 6 minutes** (past the 279.6 s `uint32_t` wrap): lost decoder/ring %, pauses, late rows/fields, panel stutter, and verify `other one` stays near `0%` (no false triggers from receiver mismatch).
   - Record 2 s with `record_iq` (note: SD drops frames at 123 MB/s; check both `the next thing` **and** `noise an antenna` in `iqreplay` so thermal noise is not mistaken for receiver mismatch; verify gain is not clipping at peak `2047`). Require `>= 20 dB` separation between strongest and next eigenvalue while SNR is high.
   - Exercise **toggling** `block_others` off/on with `cp_offload=1` (clean restart) and `cp_offload=0` (live toggle, no freeze), and `channel_filter` off/on.
3. **Solo-pilot stress on the ground (`block_others=1` vs `0`):**
   - Walk away / attenuate until weak/breaking up (verify no worse than `block_others=0`).
   - Near a 5.8 GHz Wi-Fi AP, power-cycle the drone (off ~0.5 s and off ~4 s) and verify picture returns promptly without nulling itself (specifically re-tests **F1**).
   - Test with strong multipath (near a wall/metal structure) and, if anyone flies PAL or other cameras, test those cameras' `lines.c`/`drift.py` stats and `block_others=1` behavior.
4. **Two transmitters on the ground (low power, a few metres away, distinct directions):**
   - Record `IQ8X4` and compare `iqreplay -x 0` vs `-x 1` (with `iqreplay` gap handling fixed per F9).
   - Test: (a) ours on first, other turns on (equal, then stronger); (b) both on at start (ours closer); (c) ours off `< 1 s` (snow, returns) and `> 1 s` (other shown, ours returns when back); (d) ours restarted while other is on; (e) toggle off/on near ours to re-pick ours; (f) walk with one drone to introduce Doppler/multipath; (g) verify `radio.log` load/lost/late with the second transmitter active (highest CPU path).
5. **Solo test flight first** (low/close, clear way back with `block_others=0`), review `radio.log` for lost %, ring overruns, pauses, late fields, and false `other one %` before any flight with a second VTX on the channel.

HOLD
