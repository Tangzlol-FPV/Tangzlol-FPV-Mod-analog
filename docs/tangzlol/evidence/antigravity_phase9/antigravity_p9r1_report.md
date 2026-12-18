# Antigravity Review — Phase 9 Round 1 (`0.3.4-hold`, `46beb6ed`)

**Scope:** Independent, read-only review of Tangzlol-FPV Mod analog test build `0.3.4-hold` (`46beb6ed`, branch `tz/port-0.6.0-hold`) against `0.3.4` (`6ec4b66d`), `0.3.3` (`7be4229e`), `upstream/pre-8ba6565`, `upstream/v0.6.0`, and `radio_0.3.4_flight.log`.

---

## Summary of Checks

### 1. Same as before `8ba6565` and as `0.3.3`?
**Yes — the `line_noise` calculation and all of its consumers are functionally identical to `upstream/pre-8ba6565` and `0.3.3` (`7be4229e`) when `TZ_HOLD_NOISY_LINES=1`.**

- `mods/analog/view/fm_cvbs_demod.c:1217-1220`: With `-DTZ_HOLD_NOISY_LINES=1`, `!TZ_HOLD_NOISY_LINES` is constant `0`, so the blanking-clean clamp (`noise = CLEAN_MOST`) is never executed and `d->line_noise[y]` receives the raw `noise_stretch(lb, ...)` value. Moving `noise_stretch()` below the `ssum`/`bsum` loops changes nothing (`lb` is `const int16_t *` and unmodified).
- `mods/analog/view/fm_cvbs_demod.c:1232`: `if (d->hsync_locked && d->line_noise[y] == 0)` is identical to `pre-8ba6565` and `0.3.3` — and in fact is invariant to `8ba6565` even at flag 0, because `8ba6565` only clamps `noise > CLEAN_MOST` (`> 2`) down to `CLEAN_MOST` (`2`), never to `0`.
- `mods/analog/view/picture.c` and `mods/analog/view/picture.h`: **0 lines changed** between `0.3.3` (`7be4229e`) and `0.3.4-hold` (`46beb6ed`), and `0` lines changed between `upstream/pre-8ba6565` and `upstream/v0.6.0`.
- `mods/analog/view/view.c:371`: `memcpy(V.f->noise + V.lines, D.line_noise + V.lines, ...)` is unchanged.
- **Other changes in `fm_cvbs_demod.c` since `pre-8ba6565` / `0.3.3`** (both orthogonal to `line_noise`):
  1. `mods/analog/view/fm_cvbs_demod.c:1768`: `d->v_cand = 0;` in `field_sync()` (clears stray vertical-sync candidate count on a valid field sync).
  2. `mods/analog/view/fm_cvbs_demod.c:2387-2393`: `fm_cvbs_field()` (read-only accessor for headband blanking timing).

### 2. Risk of the flag in flight
**Low — bounded to `0.3.3` behavior; no new failure mode or hazardous interaction with `0.3.4` changes.**

- **Every consumer of `line_noise`:** Checked across the entire `mods/analog/` tree (`git grep line_noise`):
  1. `view/fm_cvbs_demod.c:1232` (`d->line_noise[y] == 0` for `sync_h_n` / `sync_h_long`) — unaffected (see Check 1).
  2. `view/view.c:371` -> `view/picture.c:678-688` (`field_calm`) — the only runtime consumer whose behavior changes.
  3. Test-only: `test/iqreplay.c`, `test/torn_test.c`.
  - **Not fed by `line_noise`:** H/V sync tracking, `P.clear`, `g_learn`, pacer (`pace.h`), HUD (`hud_sample`), headband looks (`fm_cvbs_field` / `fields_tell`). (The goggles' DVR records the rendered post-`field_calm` picture, so DVR matches what the pilot sees.)
- **Can the picture freeze or go permanently stale?**
  - **No.** In `view/picture.c:682-688`, holding a line increments `m->held[k][l]` and stops once `m->held[k][l] >= HOLD_MAX` (`HOLD_MAX = 2`, i.e., at most 2 frames = ~67 ms NTSC / 80 ms PAL). Once `held == 2`, the live line is shown and copied/mixed into `m->y[k][l]`; `held` stays `2` while `torn` remains `1`, so a persistently bright/high-deviation line does not re-freeze until it first becomes non-torn.
  - On high-deviation transmitters (x1.3–x2.0) or bright lamps/sky (reproduced by `torn_flag1`), lines that newly cross into `torn` (e.g., as a bright sky moves across scanlines) can show stale 1–2 frame old strips — and at x2.0 where `noise >= LOST_NOISE` (`15`), `lost_ok && f->noise[l] >= LOST_NOISE` (`view/picture.c:682`) bypasses the `BURST_LINES` (`32`) guard for up to `HOLD_MAX` (`2`) frames. This is **100% identical to `0.3.3`**, which the Owner already flew on the same hardware.
- **Interactions with upstream changes since `0.3.3`:**
  - `7336da6` (rows over noise instead of whole fields, `view/view.c:235-237`): `field_calm` runs in the scaler thread before `picture_across`/`picture_down` regardless of `chase`. Holding a line uses `memcpy` instead of `calm()`, which is faster, so it cannot increase scaler latency or missed rows.
  - `8078aeb` (`view/video.h:noise_steps`): Completely independent of `line_noise`; only feeds `V.jumps`/`clear` and `radio.log`'s `noise=%`.
  - `2b9ea75` (headband looks, `view/headband.h`, `hook/hook.c`): Looks run in vertical blanking (lines 4–10, `HB_OPEN..HB_CLOSE`) and are driven by `fm_cvbs_field()`, not `line_noise`.
  - Pacer `P.clear` (`view/view.c:398,421`), `BURST_LINES` (`32`), `lost_ok` (`g_hold_lost`): `P.clear` is independent of `line_noise`; `BURST_LINES` and `lost_ok` are unchanged from `0.3.3`.

### 3. Is the hypothesis right?
**Yes — `8ba6565` is the most likely primary cause of the reported 1-field bands of noise speckle in weak signal.**

- **Why `8ba6565` explains the symptom directly:**
  - In `view/fm_cvbs_demod.c:739-742`, the sync tip window (`st_s0..st_s1`, 0.8–3.9 µs = 3.1 µs) and back porch window (`bp_s0..bp_s1`, 5.0–8.8 µs = 3.8 µs) cover only **6.9 µs (~106 samples)** out of a 63.56/64.0 µs line (**10.8%** of the line), while active video is ~52.6 µs (**82%**).
  - In a weak FM signal near threshold (`signal_db` around -70 to -75 dB, as at `t=370–380` in `radio_0.3.4_flight.log`), short fades or stochastic FM clicks in the active picture (especially on brighter areas deviated further from carrier center) easily trigger `noise_stretch >= 5` across a band of lines while the 106 blanking samples stay within `±BLANK_STEP` (`±6600` Q13 ≈ ±2 MHz) of their mean.
  - Under `0.3.3` (and `0.3.4-hold`), `field_calm` holds those lines for 1–2 frames (while `m->torn < 32`), hiding 1-field noise bands. Under `0.3.4` (`8ba6565`), `noise` is clamped to `CLEAN_MOST = 2` (below both `BURST_BEGIN = 5` and `BURST_GOES_ON = 3`), disabling holding on those lines and breaking active `m->burst` runs, so the 1-field speckle band is displayed directly.
- **Other candidates evaluated against code and `radio_0.3.4_flight.log` (lines 2959–2979, `t=280..480`):**
  - **`7336da6` (rows over noise): Ruled out for this flight.** `g_learn` (formerly `g_follow` in `0.3.3`, `view/view.c:415`) only drops to `0` after `g_bad >= 30` consecutive unsynced fields. In `radio_0.3.4_flight.log`, `t=290..470` had `synced=100%` on 17 of 19 intervals, `99%` at `t=440` (~6 unsynced fields in 600), and `96%` at `t=380` (~24 unsynced fields in 600 — fewer than 30 even if all consecutive). Thus `0.3.3` would also have stayed in row-chase mode throughout the flight (`7336da6` only took effect after `t=480` when the quad was unplugged). Note also `lost: decoder 0.00% ring 0.00% pauses 0` and `missed 0.0%` throughout `t=280..470`.
  - **`8078aeb` (`video.h` noise measure): Ruled out from code.** `noise_steps()` only feeds `V.jumps`/`clear`, `g_learn`, `P.clear`, `g_video`, and `radio.log` — never `line_noise` or pixel output.
  - **`2b9ea75` (headband antennas): Secondary possibility, weaker fit.** Looks run in vertical blanking (lines 4–10, finishing within `HB_LASTS <= 4000` samples ≈ 4.1 lines, before active line 20 NTSC) and `headband_db` was slightly positive during the weakest intervals (`t=370`: `+0.5 dB`, `+0.8 dB` under -75 dB; `t=380`: `+0.1 dB`), though `t=330` and `t=410` had `-0.3 dB` / `-0.2 dB` under -75 dB with 6–14 switches per 10 s. Lagging an 8-look (~0.27 s) switch during a fast fade could briefly lower SNR over multiple fields rather than creating isolated 1-field bands.
- **Smallest follow-up test build if `0.3.4-hold` still flickers more than `0.3.3`:**
  - Gate `fields_tell()` in `mods/analog/view/view.c:238` (pass `HB_HOME` or skip `radio_fields()` under a `-DTZ_NO_HEADBAND=1` flag) to hold both switches on the fold-outs as in `0.3.3`, isolating `2b9ea75` with a 1-line change.

### 4. Build and metadata
- **Default build (`TZ_HOLD_NOISY_LINES` undefined):** Unchanged — `mods/analog/view/fm_cvbs_demod.c:1181-1183` defaults `TZ_HOLD_NOISY_LINES` to `0`, keeping `0.3.4` / upstream `0.6.0` behavior intact.
- **Test build (`0.3.4-hold`):** `mods/analog/mod.json:6,80` sets `"version": "0.3.4-hold"` (valid pre-release SemVer, matching phase 8's `0.3.4-clock` RAM-only convention) and passes `"-DTZ_HOLD_NOISY_LINES=1"` in `analog_view.cflags`.
- `README.md:293-296` documents the RAM-only test build, with one minor wording inaccuracy (see MINOR-1 below).

### 5. C Test Results (w64devkit `gcc`, compiled in scratch dir outside repo)

| Test | Flags | Compile (`-Wall -Wextra -std=gnu11`) | Result |
| :--- | :--- | :--- | :--- |
| `torn_test.c` | `-O3` (default flag `0`) | 0 warnings | `ok` (exit 0) — matches `torn_flag0.txt` |
| `torn_test.c` | `-O3 -DTZ_HOLD_NOISY_LINES=1` | 0 warnings | `FAIL` (exit 1, 20 failures) — exact match to `torn_flag1.txt` |
| `video_test.c` | `-O3` | 0 warnings | `video: ok` (exit 0) |
| `sync_test.c` | `-O2` (default flag `0`) | 0 warnings | `sync: ok` (exit 0) |
| `sync_test.c` | `-O2 -DTZ_HOLD_NOISY_LINES=1` | 0 warnings | `sync: ok` (exit 0) |
| `pace_test.c` | `-O3` | 0 warnings | `ok` (exit 0) |
| `picture_test.c` | `-O3` | 0 warnings | `ok` (exit 0) |
| `headband_test.c` | `-O3` | 0 warnings | `headband: ok` (exit 0) |

**NOT RUN:**
- Cross-compilation of `analog_view` / `radio_hook.bin` / `cp_hook.bin` for ARM/aarch64 (`./tg dev build --only=analog`).
- TypeScript/Node test runner (`npx tsx --test mods/analog/test/*.test.ts`).
- `iqreplay.c` against a real flight IQ recording.
- On-goggles RAM push and flight test.

---

## Findings

### MINOR-1 — `mods/analog/README.md:293-296` (origin: `this change`)
The bullet states *"every line with noise counts as torn, as in 0.3.3, and Hold lost lines shows the frame before's in its place"* and *"strips a frame old"*. In `view/picture.c:678-687`, burst-torn line holding (`m->torn < BURST_LINES * 256`, up to `HOLD_MAX = 2` frames) is always active even when the `Hold lost lines` setting (`g_hold_lost`) is off; `Hold lost lines` only additionally holds completely lost lines (`noise >= LOST_NOISE`, `15`) once `m->torn >= 32 * 256`.
**Fix:** If this bullet is ever carried forward beyond the RAM-only test branch, clarify that `picture.c`'s burst-line holding (and `Hold lost lines` for end-to-end noisy lines) holds lines for up to 2 frames.

### MINOR-2 — `mods/analog/mod.json:8,19` (origin: `this change` / inherited from `0.3.4`)
`"version"` is correctly pre-release SemVer (`"0.3.4-hold"`), while `"maturity"` remains `"stable"` and `"description"` still says `"Stable: Goggles 3, firmware 01.00.1600 only."` (same pattern as phase 8's `0.3.4-clock`).
**Fix:** Acceptable as-is for a detached RAM-only test branch; ensure `0.3.4-hold` is never published to the stable/permanent install channel.

### NOTE-1 — `mods/analog/view/fm_cvbs_demod.c:1184,1218` (origin: `this change`)
Using `if (!TZ_HOLD_NOISY_LINES && ... && !blank_steps(...))` instead of `#if !TZ_HOLD_NOISY_LINES` keeps `blank_steps()` syntactically referenced so `-Wall -Wextra` emits zero `-Wunused-function` warnings at flag `1`, while letting `-O3` dead-code-eliminate the branch and helper. Clean design; no fix needed.

### NOTE-2 — `mods/analog/view/fm_cvbs_demod.c:1232` (origin: `upstream`)
`d->line_noise[y] == 0` (which gates `sync_h_n` / `sync_h_long`) is unaffected by both `8ba6565` and `TZ_HOLD_NOISY_LINES`, because `8ba6565` only clamps values `> 2` to `2` (never to `0`). Confirmed by `sync_test.c` passing identically under flag `0` and flag `1`. No fix needed.

### NOTE-3 — `mods/analog/view/picture.c:678-688` (origin: `old fork` / `upstream`)
With `TZ_HOLD_NOISY_LINES=1`, a transmitter with high FM deviation (x1.3–x2.0) or a bright lamp/sky can trigger false-positive torn lines held for up to `HOLD_MAX = 2` frames (~67 ms NTSC / 80 ms PAL) on entry, identical to `0.3.3`. If the test flight confirms `8ba6565` caused the flicker, a future middle ground (rather than permanently reverting `8ba6565`) could be tuning `BLANK_STEP` or checking active-line noise differently instead of blanking-only.

---

PASS
