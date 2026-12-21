# Antigravity Review — Phase 16 Round 3: Tangzlol-FPV Mod analog 0.3.8 (`288209ca`)

Independent read-only review of `repo/` at `288209cac88d36be9368cb5bd38bcf9840aa34cd` (parent `af70c807`, branch `tz/port-0.7.0`) and `changes_round2_fixes_af70c807_to_288209ca.diff` (`mods/analog/view/radio.c`, +14 lines). No repository files were modified.

## Checks Executed vs NOT RUN

- **Executed (read-only)**:
  - Verified `HEAD` is `288209cac88d36be9368cb5bd38bcf9840aa34cd` (`1 file changed, 14 insertions(+)`), `git status --short` clean, and read `changes_round2_fixes_af70c807_to_288209ca.diff` and `git show 288209ca`.
  - Full reads of `mods/analog/view/radio.c` (lines 1–786), `mods/analog/view/radio.h` (lines 1–70), `mods/analog/view/iq_pack.h` (lines 1–408), `mods/analog/view/iqrec.h` (lines 1–256), `mods/analog/view/iqlp.c` (lines 1–131), `mods/analog/view/iqlp.h` (lines 1–28), `mods/analog/view/mrc4.c` (lines 1–165), `mods/analog/view/pair.c` (lines 1–50), `mods/analog/view/offset.h` (lines 1–26), `mods/analog/hook/hook.c` (lines 1–2045), `mods/analog/hook/cp_offload.h` (lines 1–94), plus targeted reads of `mods/analog/view/view.c` (lines 170–205, 250–1337), `mods/analog/view/headband.h` (lines 1–100), `mods/analog/view/scan.c` (lines 70–200), `host/web/src/routes/+page.svelte` (lines 85–115), `host/web/src/routes/about/+page.svelte` (lines 30–55), and `antigravity_p16r2_report.md`.
  - Ran `git grep` across `mods/analog/` for `radio_start`, `RADIO_FRAME`, `IQP_FMT_`, `IQP_F_`, `clock_frame`, `take_frame`, `piece_done`, and `held(`.
  - Ran an exhaustive Python verification over all healthy mode/antenna/pause/sample-count combinations and an adversarial sweep over `(small, bytes, fmt & 0x0f, IQP_FMT_ANT, IQP_FMT_PAUSE, n=0..65535)` (exit 0).
- **NOT RUN**:
  - `./tg dev build` (not re-run; developer's Windows build exit 0 with only the code-size budget warning 3280995 > 3145728 is noted, not independently verified).
  - Compilation of `radio.c` or any C unit test (`gcc`/`clang`/`cl` not installed in PATH on this host; Linux C tests need Linux).
  - `tsc --noEmit` and TS tests (not run on `288209ca` by either reviewer or developer; last run on `af70c807`).
  - Independent fetch of upstream's v0.7.0 GitHub release notes (developer's check of PR #30 for NOTE 4 is noted, not independently verified here).
  - Any runtime test on DJI Goggles 3 hardware.

---

## 1. Round-2 MAJOR 1 Closure Check

**Status: CLOSED.** No header that passes `take_frame()` (`mods/analog/view/radio.c:474-475`) can make any listed consumer read past `body + have` or write past an 8192-sample block (`g_raw`, `block_t.ph`, `OFFSET_BLOCK`, `IQLP_MAX`).

Key invariants guaranteed after `radio.c:474-475`:
1. Line 474 (`f->u.h.n + sizeof f->u.h > bytes`) guarantees `bytes >= 16` (even when `h.n == 0`), so `f->have == bytes - 16`. In `R.small`, `bytes == IQP_SMALL_BYTES == 4096` and `f->have == 4080`; in whole-frame mode, `bytes <= RADIO_FRAME_MAX == 32768` (`radio.c:509`) and `f->have <= 32752`.
2. Line 475 guarantees `f->u.h.n <= 2016` (`R.small`) or `<= 8192` (whole frames), and `held(&f->u.h) <= f->have`, where `held()` masks `h->fmt & IQP_FMT_MASK` (`0x0f`) and computes exact payload bytes without 32-bit overflow (`h->n` is `uint16_t`, max `16u + 2u * 65535 = 131086` / `8u * 65535 = 524280`).
3. `IQP_FMT_PAUSE` (`0x80`), `IQP_FMT_ANT` (`0x30`), and unused bit 6 (`0x40`) are stripped by `IQP_FMT_MASK` in `held()`, `clean()`, `heard()`, `iqrec_payload()`, and `iqrec_known()`.

Consumer-by-consumer check (including corrupted `h->fmt`, unknown `fmt & 0x0f`, `IQP_FMT_PAUSE`, and `n = 0`):

- **`n == 0` (any `fmt`, including `IQP_FMT_PAUSE`)**: `held(&h) == 0 <= f->have`. `clean()` (`view.c:611`) accumulates `lost` and returns immediately; `heard()` (`view.c:834`) is skipped; `iqrec_parts()` (`iqrec.h:175-200`) computes `len = 16`, `iqrec_payload == 0`, copies 0 bytes from non-NULL `body`; `clock_frame()` (`view.c:177-184`) and `gain_follow()` (`view.c:747-771`) do not dereference `body`.
- **`IQP_FMT_IQ8X4` (`1 <= n <= 8192`, `have >= 8 * n`, effectively `n <= 4094` from `f->have <= 32752`)**:
  - `mrc4_phase()` (`view.c:632`, `mrc4.c:83-137`): `weights()` reads up to `s[8*(n-1)+7] < 8*n <= have` (safe for `n = 1..15` too, no div-by-zero); `combine()` reads up to `8*n - 1` (NEON `k + 8 <= n`, scalar `k < n`) and writes `g_raw[0..n-1]`, `n <= 8192 == OFFSET_BLOCK`.
  - `mrc4_iq()` + `iqlp_phase()` (`view.c:629-631`, `mrc4.c:139-165`, `iqlp.c:77-104`): `n <= IQLP_MAX (8192)`; reads up to `s[8*n - 1] < have`; writes `lp.i[8..8+n-1]` / `lp.q[8..8+n-1]` inside `[8 + 8192]`; `iqlp_phase_part()` / `iqlp_kept()` access at most index `n + 7 <= 8199 < 8200` and write `g_raw[0..n-1]`.
  - `heard()` (`view.c:815`): does not read `pl`.
- **`IQP_FMT_PH8X2` (`1 <= n <= 8182..8192`, `have >= 4 + 2 * n >= 6`)**:
  - `view.c:638` reads `src[2] < 4 <= have`.
  - `pair_phase()` (`view.c:637`, `pair.c:14-50`): reads `pl[0]`, `pl[2]`, and `s[0..2*n-1]` (`pl[4..4+2*n-1] < have`). For `n = 1` or `2`, the `k = 2; k < n` variance loop is skipped cleanly with no div-by-zero (`wa = wb = 20`); for `n >= 3`, `s[2*k - 4]` starts at `0`. Writes `g_raw[0..n-1]`, `n <= 8192`.
  - `heard()` (`view.c:816`): reads `pl[0]` and `pl[2] < have`.
- **`IQP_FMT_IQ8_MRC4` (`1 <= n <= 2016` small / `<= 8192` whole, `have >= 16 + 2 * n >= 18`)**:
  - `view.c:646`: `memcpy(p, src, 16)` reads `16 < 18 <= have`.
  - `iqlp_load8()` (`view.c:648`, `iqlp.c:106-119`): NEON (`k + 16 <= n`) and scalar (`k < n`) read `iq[0..2*n-1]` (`src[16..16+2*n-1] < have`) and write `lp.i[8..8+n-1]` / `lp.q[8..8+n-1]`, `n <= 8192 == IQLP_MAX`.
  - `iqlp_phase_part()` / `iqlp_bare_part()` / `iqlp_kept()` (`view.c:654-659`, `iqlp.c:77-98,121-129`): safe for all `1 <= n <= 8192` (including `n = 1`); max index `n + 7 <= 8199 < 8200`; writes `g_raw[0..n-1]`.
  - `heard()` (`view.c:809-814`): `memcpy(p, pl, 12)` reads `12 < 18 <= have`.
  - Note: in whole-frame mode (`radio.c:505`, round-1 NOTE 9), `chunk()` still computes `bytes = n + 16` for `IQP_FMT_IQ8_MRC4`, so if one ever arrived in whole-frame mode with `n > 0`, `take_frame()` now rejects it (`16 + 2*n > n == f->have`) instead of overflowing.
- **`IQP_FMT_PHASE8`, `IQP_FMT_IQ44`, or corrupted unknown `fmt & 0x0f` (`0`, `6..15`)**: `have >= n` and `n <= 8192`. `clean()` (`view.c:619-621,665`) reads `src[0..n-1]` and writes `g_raw[0..n-1]`; `heard()` does not read `pl`.
- **`iqrec_parts()` (`view.c:836`, `iqrec.h:169-207`)**: drops unknown formats via `iqrec_known(&h)`; for known formats `iqrec_payload(&h) == held(&h) <= have` and `len <= 32768 <= IQREC_FRAME (65536)`.
- **File replay (`replay()`, `view.c:793`)**: independently checks `iqrec_known`, `h.n <= OFFSET_BLOCK`, `body + 16 <= sizeof r->u.bytes`, and exact `fread`.
- **No TOCTOU on `f->u.h`**: with `R.small && c && take`, `take_frame()` copies the 16-byte header into `f->u.bytes` after `lines_drop()` and `piece_wait()`'s acquire fence (`radio.c:427,469-471`), and validates that local copy before invoking `take(f)` (`radio.c:475,494`). On `-1`, `take(f)`, `R.wr++`, and `piece_done()` are not called (`radio.c:475`).
- **Python adversarial sweep**: confirmed 0 violations across all tested `(small, bytes, fmt, n)`.

---

## 2. Can the New Check Refuse Any Healthy Frame?

**No.** Verified every mode between `plan()` (`radio.c:673-686`), `with_fields()`/`hb_a0`/`hb_a1` (`radio.c:627-633`, `headband.h:37-38`), `pk_args()` (`hook.c:1046-1063`), `run_iq_stream_small()` (`hook.c:1358-1479`), `run_iq_stream_packed()` (`hook.c:1481-1720`), `scan.c:87,130`, and `radio.c:474-475`:

| Mode (10 MHz and 20 MHz) | `R.small` | Hook `fmt & 0x0f` | Hook `n` range | `bytes` | `f->have` | Limit on `n` | Max `held(&h)` | Result |
|---|---:|---|---:|---:|---:|---:|---:|---|
| 4 ant, CP offload (`IQP_F_CP_OFFLOAD \| IQP_F_FOUR`, `ant=0x0f`), incl. `last` req | 1 | `IQ8_MRC4` (5) | `2016` | `4096` | `4080` | `2016` | `4048` | **Accepted** (32 B margin) |
| 4 ant, whole (`IQP_F_FOUR`, `ant=0x0f`), incl. fallback from small | 0 | `IQ8X4` (4) | `0..3966` | `31744` | `31728` | `8192` | `31728` | **Accepted** (exact) |
| 2 ant combined, whole (`IQP_F_COMBINE`, `ant=0x0f`), incl. single-antenna fallback (`!PAIR`) | 0 | `PH8X2` (3) | `0..8182` | `16384` | `16368` | `8192` | `16368` | **Accepted** (exact) |
| 1 ant (`-a 1\|2\|4\|8\|0`) or best-of-4 (`PHASE8`, incl. `scan.c`) | 0 | `PHASE8` (1) | `0..8176` | `8192` | `8176` | `8192` | `8176` | **Accepted** (exact) |

Additional edge cases checked:
- **10 MHz vs 20 MHz (`bw=4, stride=2` vs `bw=5, stride=4`)**: frame sizes `n` and `bytes` are identical; only ring stride/subframe differs.
- **`IQP_FMT_ANT` bits (`0x00..0x30`) and `IQP_FMT_PAUSE` (`0x80`)**: masked off by `h->fmt & IQP_FMT_MASK` (`0x0f`).
- **Pause frames**: in `run_iq_stream_small`, `fh->n` stays `2016` with `IQP_FMT_PAUSE` ORed in; in `run_iq_stream_packed`, `take` is `0 <= take <= n` (`hook.c:1583,1597,1603`). When `take == 0`, `held() == 0 <= f->have`. When `0 < take < n`, `held(fmt, take) < held(fmt, n) == f->have`.
- **CLI `-F` combinations**: `radio_start()` (`radio.c:728`) enables `R.small` only when `IQP_F_CP_OFFLOAD && IQP_F_FOUR && antennas == RADIO_ALL`; otherwise `plan(0)` strips `IQP_F_CP_OFFLOAD` (`radio.c:684`), and both `plan(0)` and `pk_args()` prioritize `IQP_F_FOUR` over `IQP_F_COMBINE` over `PHASE8`. `hb_a0`/`hb_a1` leave the low 16 bits of `a[0]` and low 8 bits of `a[1]` untouched.
- **No false fallback on `R.small`**: because no healthy small piece can fail line 475, the `reader()` fallback at `radio.c:699-702` will not be triggered on a healthy link.

---

## 3. Findings (All Open Items + New 14 Lines)

**Counts on `288209ca`: 0 BLOCKER, 0 MAJOR, 2 MINOR (residual), 5 NOTE.**

No new functional bugs, overflows, signedness bugs, races, or regressions were found in the 14 lines added by `288209ca`.

### MINOR

1. **[MINOR] Round-2 MINOR 2 residual: `f->have` in `R.small` still includes the 28-byte pad and 4-byte mark word**
   - **Location**: `mods/analog/view/radio.c:464,475`
   - **Origin**: fork
   - **Detail**: `h.n <= IQP_SMALL_N (2016)` at `radio.c:475` closes the practical round-2 MINOR 2 path for `IQ8_MRC4` (`max held = 4048`), `PH8X2` (`4036`), `PHASE8`/`IQ44`/unknown (`2016`). Only a double-corrupted header whose `fmt & 0x0f` is flipped to `IQP_FMT_IQ8X4` (4) **and** whose `n` is in `507..510` gives `held = 4056..4080 <= 4080`, reading those 32 trailing bytes as samples (confirmed by the Python sweep: `{(4, True): 510}`). This stays strictly inside the 4096-byte piece and `R.twin[i]` — no out-of-bounds memory access.
   - **Fix**: Optional: subtract `32` from `f->have` when `R.small` (i.e. `IQP_SMALL_BYTES - sizeof f->u.h - 32 = 4048`), or check `(f->u.h.fmt & IQP_FMT_MASK) != IQP_FMT_IQ8_MRC4` in `R.small` if strict rejection is ever wanted (note: leaving `fmt` unconstrained avoids restarting the stream if another harmless bit-flip occurred, though in `R.small` any `fmt` change corrupts a frame anyway).

2. **[MINOR] Round-2 MINOR 3: round-1 hardware-test items still open**
   - **Location**: `mods/analog/view/fm_cvbs_demod.c:1376,1433` (round-1 #3), `view/view.c:836` (round-1 #4), `view/gfsk.c:128-131` (round-1 #5), `view/view.c:949` / `later.h:24` (round-1 #6)
   - **Origin**: fork / merge
   - **Detail**: Unchanged in `288209ca` as disclosed. Track them in the goggles hardware-test checklist.

### NOTE

3. **[NOTE] `8192u` literal at `radio.c:475` instead of `OFFSET_BLOCK` / `IQLP_MAX`**
   - **Location**: `mods/analog/view/radio.c:444,475`
   - **Origin**: fork (new in `288209ca`)
   - **Detail**: The comment names `OFFSET_BLOCK` and `IQLP_MAX` (both currently `8192` in `offset.h:9` and `iqlp.h:9`), while line 475 uses literal `8192u` because `radio.c` does not include those headers. Safe today; only a maintainability risk if either constant is ever reduced.
   - **Fix**: Optional: include `offset.h` and/or add `_Static_assert` if `radio.c` is next touched (and note upstream line 474 must stay as-is because it rejects `bytes < sizeof f->u.h` when `h.n == 0`).

4. **[NOTE] `held()` duplicates `iqrec_payload()` (intentional difference for unknown `fmt`)**
   - **Location**: `mods/analog/view/radio.c:447-454`, `mods/analog/view/iqrec.h:43-53`
   - **Origin**: fork (new in `288209ca`)
   - **Detail**: `held()` matches `iqrec_payload()` for all 5 known formats and returns `h->n` (instead of `0`) on unknown `fmt`, which matches `clean()`'s `else memcpy(g_raw, src, b->n)` (`view.c:665`) while `iqrec_parts()` drops unknown formats via `iqrec_known()`. Clean and safe; keep in sync if a new format is added.
   - **Fix**: None required (optional comment referencing `iqrec_payload()`).

5. **[NOTE] Round-2 NOTE 4: `"about 2 ms less"` release-notes wording**
   - **Location**: `host/web/src/routes/+page.svelte:97`, `host/web/src/routes/about/+page.svelte:40`, `host/web/lang/en.json:902,977`
   - **Origin**: fork (release notes)
   - **Detail**: Unchanged in `288209ca`. The developer reports checking upstream's v0.7.0 release notes on GitHub (PR #30: `"analog: cut about 2 ms between the antenna and the panel"`). I did not independently fetch GitHub in this read-only review.
   - **Fix**: Already checked by developer; no change required if upstream wording matches as reported.

6. **[NOTE] Round-2 NOTE 5: release-notes wording details**
   - **Location**: `host/web/src/routes/+page.svelte:95,98`, `host/web/src/routes/about/+page.svelte:38,41`, `host/web/lang/en.json:900,903,975,978`
   - **Origin**: fork (release notes)
   - **Detail**: Unchanged in `288209ca` (`"testing on a computer only"` does not spell out Linux C tests not run / 1 TS test failing; `"What is new"` omits `cp_offload` small pieces; rare `dclock` edge cases remain only in `README.md`).
   - **Fix**: Optional wording refinement before going live.

7. **[NOTE] Round-2 NOTE 6: minor coverage gap in `test/iqrec_test.c`**
   - **Location**: `mods/analog/test/iqrec_test.c:214-231`
   - **Origin**: fork
   - **Detail**: Unchanged in `288209ca`.
   - **Fix**: Optional assertions when next touching `iqrec_test.c`.

---

## 4. Release Readiness

- **(a) Test page for a hardware test**: **Nothing stops it.** Round-2 MAJOR 1 is closed, no healthy frame in any mode the hook can send can be refused, and no new bugs were found in `288209ca`. Ready to put on a test page for goggles testing.
- **(b) Live site**: **Wait only for**:
  1. Hardware/flight test of analog 0.3.8 on DJI Goggles 3 (covering v0.7.0 sleep/wake, `cp_offload` small pieces + `/dev/mem` twins, `radio_direct` + `record_iq`, `TZ_CLOCK_FOLLOW=1`, `TZ_HOLD_NOISY_LINES=1` with `steady_black`, `dclock` reset fallback, PAL camera if available, and the round-1 checklist items in MINOR #2 above).
  2. Running the Linux C unit tests (and confirming `tsc` / TS tests, including the 1 reported pre-existing failing TS test, are clean/unchanged on `288209ca`).
  3. Optional: deciding whether to refine NOTE #6 (round-2 NOTE 5) release-notes wording before publishing.

CONDITIONAL PASS
