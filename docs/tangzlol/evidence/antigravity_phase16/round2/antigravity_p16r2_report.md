# Antigravity Review — Phase 16 Round 2: Tangzlol-FPV Mod analog 0.3.8 (`af70c807`)

Independent read-only review of `repo/` at `af70c807` (parent `ea0cfb0f`, analog 0.3.8) and `changes_round1_fixes_ea0cfb0f_to_af70c807.diff` (12 files). No repository files were modified.

## Checks Executed vs NOT RUN

- **Executed (read-only)**:
  - Verified `HEAD` is `af70c8074df55bfe6ced1e6fc9ff18b616b0b924` (`12 files changed, 70 insertions(+), 8 deletions(-)`) and read the full `changes_round1_fixes_ea0cfb0f_to_af70c807.diff`.
  - Full read of `mods/analog/view/radio.c` (lines 1–772), `mods/analog/view/radio.h` (lines 1–70), `mods/analog/view/iqrec.h` (lines 1–256), `mods/analog/view/iq_pack.h` (lines 1–408), `mods/analog/test/iqrec_test.c` (lines 1–269), `mods/analog/mod.json` (lines 1–246), `mods/analog/README.md` (lines 1–469), `mods/analog/view/gfsk.c` (lines 1–142), `mods/analog/contract.json` (lines 1–41), `mods/analog/view/trim.h` (lines 1–12), `mods/analog/view/iqlp.h` (lines 1–28), `mods/analog/view/offset.h` (lines 1–26), and targeted reads of `mods/analog/view/view.c` (lines 450–960, 1245–1280), `mods/analog/view/iqlp.c` (lines 105–125), `mods/analog/view/mrc4.c` (lines 130–160), `mods/analog/view/pair.c` (lines 12–40), `mods/analog/view/pace.h` (lines 1–75), `mods/analog/view/dclock.c` (lines 1–25), `mods/analog/test/dclock_test.c` (lines 1–20), `mods/analog/test/dclock.test.ts` (lines 1–20).
  - Read `host/web/src/routes/+page.svelte` (lines 80–120), `host/web/src/routes/about/+page.svelte` (lines 1–80), and `host/web/lang/en.json` (lines 885–990); ran Python validation checking valid JSON, duplicate keys, and exact key coverage for all 0.3.8 lines in `+page.svelte` (9/9) and `about/+page.svelte` (10/10).
  - Ran `git grep` checks across `mods/analog`, `host/web`, `device/lib/ui`, and `docs` for `radio_frame_t` producers/consumers, `millionths` / `ส่วนในล้าน`, `Calm weak picture` / `ภาพนิ่งเมื่อสัญญาณอ่อน`, `TG_CLOCK_MOST_PPM`, `0.3.7` / `0.3.8`, `27 ms`, `2 ms`, and `git diff 8eb5e32f ea0cfb0f -- mods/analog/view/fm_cvbs_demod.c` (filtered to verify NTSC blanking black level and `CVBS_STD_HOLD`).
- **NOT RUN**:
  - `./tg dev build` (not re-run).
  - `test/iqrec_test.c` (no `gcc`/`clang` on this host; developer's Windows mingw gcc run is noted, not independently verified).
  - All other C unit tests (no Linux toolchain / WSL distro).
  - `tsc --noEmit` and TS tests (`repo/node_modules` is not present in this checkout; developer's output noted, not independently verified).
  - `host/web/test/lang-overlay.test.ts` (not re-run; JSON/key parity checked via Python instead).
  - Any runtime test on DJI Goggles 3 hardware (sleep/wake, CP offload small pieces + `/dev/mem` twin mapping, `radio_direct` + `record_iq`, `TZ_CLOCK_FOLLOW=1` at up to 250 ppm / 10 ppm/refresh, `TZ_HOLD_NOISY_LINES=1` with `steady_black`, `dclock` reset fallback, PAL camera).

---

## 1. Round-1 Finding Status

| Round-1 ID | Status | Summary |
|---|---|---|
| **MAJOR 1** | **FIXED (recorder); NOT CHANGED (upstream decoder)** | `radio_frame_t.have` + `view.c:836` completely close the recorder OOB read. Upstream `radio.c:461` (`h.n + sizeof h > bytes`, samples not bytes) and `radio.c:491` remain unchanged as stated; decoder bounds issue is tracked below as a separate upstream **MAJOR** finding. |
| **MINOR 2** | **FIXED** | `mods/analog/mod.json:30` now says `250 millionths`; `mods/analog/README.md:327,332` say `250 millionths` and line `331` says `10 millionths a refresh at most (one before 0.3.8)`. Remaining `100 millionths` / `100 ส่วนในล้าน` hits are historical 0.3.5 entries (`host/web/lang/en.json:894,968`, `host/web/src/routes/+page.svelte:107`, `about/+page.svelte:48`) and an archived phase-7 log. |
| **MINOR 3** | Not changed (left for hardware test) | `TZ_HOLD_NOISY_LINES=1` still leaves `d->line_noise[y]` uncapped, affecting `steady_black`'s `LEVEL_CLEAN_NOISE` gate. |
| **MINOR 4** | Not changed (left for hardware test) | `iqrec_parts()` still runs on `RADIO_PRIO` (40) during active recordings; verify `lost`/`left_out`/`late at the panel` on goggles with `cp_offload=1`. |
| **MINOR 5** | Not changed (left for hardware test) | `gfsk_quiet()` failure paths still call `gfsk_back(1)`. |
| **MINOR 6** | Not changed (left for hardware test) | `flight_log()` 640-byte buffer note if `TZ_NO_HEADBAND` is ever turned off. |
| **MINOR 7** | **FIXED** (tiny residual note) | `mods/analog/test/iqrec_test.c:214-231` tests `iqrec_parts()` directly with non-adjacent `h` and `apart` buffers, `IQP_FMT_IQ8_MRC4` with `h.n = 2016` (accepted), `h.n = 4080` in a 4096-byte piece (rejected), and `have = 0` (rejected). See minor test-coverage note below. |
| **MINOR 8** | **FIXED** | `mods/analog/view/dclock.c:3` names `Tangzlol-FPV Mod analog, Tangzlol_FPV`; `mods/analog/test/dclock_test.c:1-2` and `mods/analog/test/dclock.test.ts:1-2` now have SPDX and copyright lines. |
| **NOTE 9** | Not changed (upstream) | `mods/analog/view/radio.c:491` (shifted from 490) still falls through to `n` for `IQP_FMT_IQ8_MRC4` in non-small mode. Harmless while `IQ8_MRC4` is only sent in `R.small`. |
| **NOTE 10–14** | Unchanged | Not affected by `af70c807`. |

### Detailed `have` & `body + have` Verification (MAJOR 1)

`take_frame(unsigned bytes)` (`mods/analog/view/radio.c:451`) sets:
```c
f->have = bytes > sizeof f->u.h ? bytes - (unsigned)sizeof f->u.h : 0;
```
(`bytes` is `unsigned`, `sizeof f->u.h` is `16`, no overflow/signedness issue on 32-bit or 64-bit). Checked every path that reaches `frame_in()` (`mods/analog/view/view.c:821`, callers only at `view.c:849` and `view.c:877`):

1. **Small pieces, `take != NULL` (`radio_direct`), twin mapped (`c != NULL`)**: `bytes = IQP_SMALL_BYTES` (`4096u`), so `f->have = 4080`. `R.twin[R.head]` is mapped with size `IQP_SMALL_URB` (`32768u`) at `radio.c:402`. `R.piece` starts at `0` (`radio.c:629`) and wraps at `IQP_SMALL_URB / IQP_SMALL_BYTES` = `8` (`radio.c:433`), so `R.piece` is always `0..7`. On the 8th piece (`R.piece == 7`), `c = R.twin[R.head] + 28672`, `f->body = c + 16`, and `f->body + f->have = c + 4096 = R.twin[R.head] + 32768` — strictly inside the 32 KiB mapping. `piece_done()` (which reaps and resubmits the URB at piece 7, `radio.c:438-440`) runs at `radio.c:481`, after `take(f)` returns at `radio.c:480`. `piece_wait()` (`radio.c:413`) only resubmits `(R.head + R.urbs - 1) % R.urbs` (the previous URB), never `R.head`. `R.twin[i]` is unmapped only in `release()` (`radio.c:215`) after `radio_stop()` joins the reader thread.
2. **Small pieces, `take == NULL` (`radio_next()`), twin mapped (`c != NULL`)**: `memcpy(f->u.bytes, c, 4096)` copies the whole piece; `f->body = f->u.bytes + 16`, `f->have = 4080`, `f->body + f->have = f->u.bytes + 4096 <= f->u.bytes + RADIO_FRAME_MAX (32768)`. `f->have` is written before `R.mu` lock/`R.wr++`/unlock (`radio.c:474-479`), and `radio_next()` reads `f` under `R.mu` (`radio.c:742-747`), so visibility is properly synchronized and valid until `radio_done()`.
3. **Small pieces, no twin mapping (`c == NULL`, e.g., `STRICT_DEVMEM`), with or without `take`**: `copy_uncached(f->u.bytes, p, 4096)`, `f->body = f->u.bytes + 16`, `f->have = 4080`, `f->body + f->have = f->u.bytes + 4096 <= f->u.bytes + 32768`.
4. **Whole frames (`R.small == 0`, `radio_next()`, `take` is `NULL`)**: `chunk()` (`radio.c:491`) computes `bytes = ... + 16` (`n` is `r.status & 0xffffu`, so `n * 8u + 16 <= 524296`, no uint32 overflow) and rejects `bytes > RADIO_FRAME_MAX` (`radio.c:495`). `read_exact(f->u.bytes, bytes)` (`radio.c:460`) fills all `bytes` bytes. `f->body = f->u.bytes + 16`, `f->have = bytes - 16`, `f->body + f->have = f->u.bytes + bytes <= f->u.bytes + 32768`. Even if `f == IQP_FMT_IQ8_MRC4` in non-small mode (`radio.c:491`), `f->have = n` still equals the exact bytes read after the header, so `iqrec_parts()` safely drops it for `n > 0`. On fallback from small to whole frames (`radio.c:685-689`), `stream()` restarts with `plan(0)` and `take == NULL`.
5. **File reader (`-r`, `replay()`)**: `view.c:790` sets `r->have = 0`, and `view.c:836` guards `if (!g_file) iqrec_parts(...)`, so `replay()` never calls `iqrec_parts()`.
6. **Error paths in `take_frame()`**: returns at lines `454`, `460`, and `461` neither call `take(f)` nor increment `R.wr`.

No fix broke anything: `radio_frame_t` is internal only (no `.iqp` or wire-format change), and adding `uint32_t have` adds 4 bytes per struct (~1 KiB across `RING = 256`).

---

## 2. Findings

### MAJOR

1. **[MAJOR] Decoder (not recorder) can read past a piece, `R.twin[i]`, or `f->u.bytes` (and overflow `g_raw`) on a corrupted header**
   - **Location**: `mods/analog/view/radio.c:461,491`, `mods/analog/view/view.c:470,500,614-665`, `mods/analog/view/iqlp.c:106-119`, `mods/analog/view/mrc4.c:131-160`, `mods/analog/view/pair.c:14-40`
   - **Origin**: upstream
   - **Detail**: The recorder (`iqrec_parts()` at `view.c:836`) is now safe, because it checks `len - sizeof h <= r->have` (`iqrec.h:178`). However, upstream `radio.c:461` still validates `f->u.h.n + sizeof f->u.h > bytes` (sample count, not byte count), and `clean()` (`view.c:614-665`) trusts `r->u.h.n` and `r->u.h.fmt`:
     - **`R.small` + `IQP_FMT_IQ8_MRC4` (`bytes = 4096`, `IQP_SMALL_N = 2016`)**: `radio.c:461` allows `h.n` up to `4080`. `iqlp_load8()` (`view.c:648`, `iqlp.c:113,118`) reads `2 * b->n` bytes starting at `r->body + 16`, up to `16 + 8160 = 8176` bytes — **4096 bytes past the end of the 4096-byte piece**. On the 8th piece (`R.piece == 7`, offset `28672`) with `take` and `R.twin[R.head]` mapped (`32768` bytes), `iqlp_load8()` reads up to offset `36864` — **4096 bytes past the end of the `mmap`** (can SIGSEGV or read adjacent mapped memory). On pieces `0..6`, it reads into the next in-flight piece of the same URB.
     - **`R.small` + corrupted `h.fmt`**: if `h.fmt` is corrupted to `IQP_FMT_IQ8X4` while `h.n = 4080`, `mrc4_phase()` (`view.c:632`) reads `8 * 4080 = 32640` bytes from `r->body` (far past the piece and `R.twin[i]`). `IQP_FMT_PH8X2` reads `4 + 2 * 4080 = 8164` bytes.
     - **Whole frames (`R.small == 0`)**:
       - `IQP_FMT_IQ8X4` (`bytes <= 32768`): `h.n` up to `bytes - 16` (`32752`) passes `radio.c:461`; `mrc4_phase()` (`view.c:632`) has no `b->n <= IQLP_MAX` clamp (unlike `mrc4_iq()` at line `629`) and reads up to `8 * 32752 = 262016` bytes past `f->u.bytes` (32768) while writing `b->n` bytes into `g_raw[OFFSET_BLOCK]` (`OFFSET_BLOCK = 8192`).
       - `IQP_FMT_PH8X2` (`bytes = n_status * 2 + 4 + 16`): `h.n` up to `2 * n_status + 4` passes `radio.c:461`; `pair_phase()` (`view.c:637`) reads `4 + 2 * h.n` bytes (past `bytes`, and past `f->u.bytes` when `bytes > 16388`) and can exceed `g_raw[8192]` if `h.n > 8192`.
       - `IQP_FMT_IQ8_MRC4` (`radio.c:491`, round-1 NOTE 9): `bytes = n_status + 16`, so `iqlp_load8()` reads `16 + 2 * h.n` bytes (past `bytes`, and past `f->u.bytes` if `n_status > 16376`).
     - Triggering any of these requires a corrupted/malformed `h.n` or `h.fmt` from the radio USB link; on a healthy link, the hook emits `h.n <= 2016` (`IQ8_MRC4` small) / `3966` (`IQ8X4`) / `8182` (`PH8X2`).
   - **Fix**: Report upstream and/or tighten `radio.c:461` to check `iqrec_payload(&f->u.h) + sizeof f->u.h > bytes` (and `f->u.h.n <= IQP_SMALL_N` when `R.small`, plus adding `IQP_FMT_IQ8_MRC4` to `radio.c:491`); clamp/reject `r->u.h.n > OFFSET_BLOCK` in `clean()` (or `radio.c:461`). Note `heard()` (`view.c:804-818`) is safe for live frames (`R.small` gives `have = 4080`, `PH8X2` gives `have >= 4`, and `n == 0` skips `heard()`).

### MINOR

2. **[MINOR] `have` in `R.small` includes the 28-byte pad and 4-byte mark word**
   - **Location**: `mods/analog/view/radio.c:451`, `mods/analog/view/iq_pack.h:105-109`
   - **Origin**: fork
   - **Detail**: For `R.small`, `bytes = 4096`, so `f->have = 4080`. The last 32 bytes of each piece (`28` pad bytes + `4`-byte mark word) are valid memory inside the piece, so `body + have` never leaves valid memory; however, a corrupted `h.n` in `2017..2032` gives `iqrec_payload(&h)` = `4050..4080 <= 4080`, so `iqrec_parts()` would copy those 32 trailing bytes as samples into `.iqp`.
   - **Fix**: Optional: subtract `32` for `R.small` (i.e. `IQP_SMALL_BYTES - sizeof f->u.h - 32 = 4048`) so `iqrec_parts()` also rejects `h.n > IQP_SMALL_N` (`2016`), and update `iqrec_test.c:223,226` if changed.

3. **[MINOR] Remaining open items from round 1 left for hardware test**
   - **Location**: `mods/analog/view/fm_cvbs_demod.c:1376,1433` (round-1 #3), `view/view.c:836` (round-1 #4), `view/gfsk.c:128-131` (round-1 #5), `view/view.c:949` / `later.h:24` (round-1 #6)
   - **Origin**: fork / merge
   - **Detail**: Unchanged in `af70c807` as disclosed. Track them in the hardware-test checklist.

### NOTE

4. **[NOTE] Cannot verify the release notes' `"about 2 ms less"` figure from this repository checkout**
   - **Location**: `host/web/src/routes/+page.svelte:97`, `host/web/src/routes/about/+page.svelte:40`, `host/web/lang/en.json:902,977`, `mods/analog/README.md:131-132,178-181`
   - **Origin**: fork (release notes)
   - **Detail**: The 0.3.8 notes state: *"tinkerglass reports that 0.7.0 takes about 2 ms less from the antenna to the panel, out of a whole-system delay from camera to eye of about 27 ms (both are tinkerglass's figures). We have not measured it ourselves yet."* Both numbers are properly attributed to tinkerglass and given with whole-system context (no bare in-goggles number). However, inside this checkout, `mods/analog/README.md:131-132` records `about 27 ms` *(filmed before 2026-12-18)* and says *"the goggles' own part has become about a millisecond shorter since, by its own clocks"*, and the bench table at `README.md:178-181` shows `2.10 + 0.29 = 2.39 ms` vs `1.21..1.23 + 0.12 = 1.33..1.35 ms` (~1.05 ms shorter for small pieces vs whole CP frames). `2 ms` for v0.7.0 does not appear anywhere in `mods/analog/` or `docs/`.
   - **Fix**: Before publishing to the live site, confirm the exact `"about 2 ms less"` wording against upstream's v0.7.0 release notes (and clarify if `27 ms` was measured before that drop, not after).

5. **[NOTE] Release notes' `"testing on a computer only"` wording omits which tests were not run, and skips mentioning `cp_offload` small pieces**
   - **Location**: `host/web/src/routes/+page.svelte:95,98`, `host/web/src/routes/about/+page.svelte:38,41`, `host/web/lang/en.json:900,903,975,978`
   - **Origin**: fork (release notes)
   - **Detail**:
     - Saying *"checked by building and testing on a computer only"* (`ตรวจด้วยการ build และ test บนคอมเท่านั้น`) is honest that no goggles test was done, though slightly broad: the Linux C tests were not run (`iqrec_test.c` ran on Windows mingw gcc only), and 1 TS test is reported failing (same as 0.3.7).
     - "What is new" lists sleep-instead-of-reset, NTSC blanking black, `"Calm weak picture"`, line period kept after noise, and Thai intact, but omits the `cp_offload` small-pieces / `/dev/mem` cached-twin change that produces the latency improvement cited in "Result".
     - "Fixed" summarizes *"goes back every time the analog picture ends"* and *"set the date back into the module themselves after analog"* without repeating the rare edge cases in `README.md:332-334` (killed service / unreachable PLL) and `README.md:346-349` (session stopped while analog is on leaves `date.pending` for next exit/web; power cut mid-set can leave `duss_shell`'s config changed). Consistent with the 0.3.5 entry style.
   - **Fix**: Optional wording refinement before pushing to the live site.

6. **[NOTE] Minor residual coverage gap in `test/iqrec_test.c`**
   - **Location**: `mods/analog/test/iqrec_test.c:214-231`
   - **Origin**: fork
   - **Detail**: The new `iqrec_parts()` block tests `IQP_FMT_IQ8_MRC4` with separate `h` and `apart` buffers, `h.n = 4080` in a 4096-byte piece, and `have = 0`. It does not assert `!r.err` or `r.tail == 4080 + 2016`, and does not include a separate `IQP_FMT_IQ8X4` call to `iqrec_parts()` (though `iqrec_payload()` and `iqrec_frame()` already cover `IQ8X4` at lines `83` and `206`).
   - **Fix**: Optional assertions when next touching `iqrec_test.c`.

---

## 3. Release Notes Audit (Thai & English 0.3.8 Entries)

- **No reception or noise fix claimed**: **PASS.** The notes only name upstream's new `"Calm weak picture"` / `"ภาพนิ่งเมื่อสัญญาณอ่อน"` option (matching `mod.json:196`, `mod-th.ts:32`, `device/lib/ui/lang/th.txt:458`, `device/lib/ui/lang_th.h:38`), NTSC blanking black level (verified: `blank_avg * Q13_F` in `mods/analog/view/fm_cvbs_demod.c`), keeping line period after a stretch of noise (verified: `CVBS_STD_HOLD = 8000` lines / 0.5 s in `fm_cvbs_demod.c`), 2.4 GHz sleep with reset+date fallback (verified: `gfsk.c:120-142`), and keeping 0.3.3's noisy-line hold and fold-out-only antennas.
- **No bare in-goggles delay figure**: **PASS.** Both Thai and English give the whole-system camera-to-eye figure (`about 27 ms`), attribute both numbers to tinkerglass, and state we have not measured it ourselves. (See NOTE #4 to verify `"about 2 ms"` against upstream's release page.)
- **States what was not tested**: **PASS** (with NOTE #5 regarding Linux C tests not run / `iqrec_test.c` run on Windows only).
- **English matches Thai**: **PASS.** Exact 1-to-1 match for every line in `+page.svelte` (9/9) and `about/+page.svelte` (10/10); `host/web/lang/en.json` parses as valid JSON with no duplicate keys and all HTML tags in both Svelte files are balanced.
- **New problems in the diff**: None found.

---

## 4. Release Readiness

- **(a) Test page for a hardware test**: **Nothing stops it.** Round-1 MAJOR #1 (recorder), MINOR #2, #7, and #8 are fixed, and no new regressions were introduced in `af70c807`. On a healthy USB link, the upstream decoder bounds issue (Finding #1) will not trigger. Deploy to a test page and verify v0.7.0 sleep/wake, `cp_offload` small pieces + `/dev/mem` twins, `radio_direct` + `record_iq` (`lost`, `left_out`, `late at the panel`), `TZ_CLOCK_FOLLOW=1` at up to 250 ppm / 10 ppm/refresh, `TZ_HOLD_NOISY_LINES=1` with `steady_black`, and the `dclock` reset fallback.
- **(b) Live site**: **Do not push to live yet.** Wait until:
  1. Analog 0.3.8 is flown and tested on real goggles (including the checks above).
  2. All Linux C unit tests are run (not just Windows `iqrec_test.c`), and the 1 reported failing TS test is confirmed unrelated to 0.3.8.
  3. The `"about 2 ms less"` claim in the 0.3.8 release notes is verified against upstream's v0.7.0 release notes (NOTE #4), and consider refining NOTE #5.
  4. Track upstream Finding #1 (`radio.c:461,491` + `clean()` `b->n` bounds) — report upstream or harden locally if desired.

CONDITIONAL PASS
