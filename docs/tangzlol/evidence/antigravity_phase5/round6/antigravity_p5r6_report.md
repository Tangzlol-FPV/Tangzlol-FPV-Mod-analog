# Independent Review — Phase 5 Round 6 (`mods/analog/test/iqreplay.c`)

- **Reviewed commit:** `060b4fd8ca4d451f8b41b4f6c0d40e38f5861650` (detached HEAD, diff from `958c376`, read-only)
- **Scope:** `mods/analog/test/iqreplay.c` (169 lines), `mods/analog/README.md` (+11 lines), `docs/tangzlol/evidence/phase5/README.md` (last section), compared against `mods/analog/view/view.c` and its underlying modules (`iqlp.c`, `offset.c`, `antenna.h`, `video.h`, `iqrec.h`, `iq_pack.h`, `settings.c`, `radio.c`, `fm_cvbs_demod.c`).
- **Build & test environment:** Windows, w64devkit `gcc.exe (GCC) 16.2.0`, recording `C:\Users\thani\tzmod-iq\good_R8_60s.iqp` (read-only, unmodified).

---

## 1. Fidelity Comparison (`iqreplay.c` vs `view.c`)

`iqreplay.c` closely mirrors `analog_view -r` (offline file replay in `view.c`) through the frame-to-field pipeline, with identical call ordering (`iqlp` → `offset_remove` → `antenna_join` → `noise_steps` → `fm_cvbs_skip` → `fm_cvbs_process_phase8` in `PIECE = 2048` chunks → `field_end`). Every difference against both `analog_view -r` and live `analog_view` is listed below:

| Step / Mechanism | `iqreplay.c` | `view.c` (`analog_view -r` vs live radio) | Matters when `lost = 0`? |
|---|---|---|---|
| **`main` setup of `D` and settings** (`iqreplay.c:93-94` vs `view.c:967-968`, `settings.c:26-73`) | `fm_cvbs_init(&D, RATE, 1)`; defaults `lowpass=1, click=2, steady=1, flywheel=1`; CLI overrides. No `g_calm` (`temporal`) or `g_hold_lost` (scaler omitted). | Identical `fm_cvbs_init(&D, RADIO_RATE, 1)` and identical defaults in `settings_read()`. Live goggles read `analog.conf` (and can change filters live mid-run) and run `field_calm()` / `picture.c` downstream. | **No** for default settings up to `D.out_y` (intentional scope). Yes if comparing against a non-default `analog.conf` or post-scaler pixels. |
| **Frame reading & `replay()`** (`iqreplay.c:107-116` vs `view.c:618-634`) | Single pass to EOF, as fast as possible, 64 KiB frame buffer (`IQREC_FRAME`), rejects `IQ8X4` and `PH8X2`. | `replay()` loops on EOF (`rewind`), sleeps to real-time pace, uses 32 KiB buffer (`RADIO_FRAME_MAX`), supports all 5 formats (`IQ8X4` via `mrc4.c`, `PH8X2` via `pair.c`). | **No** for `good_R8_60s.iqp` (`IQ8_MRC4`, single pass). Yes for `IQ8X4`/`PH8X2` recordings (rejected with `rc = 1`). |
| **`clean()`: `iqlp` & `n > IQLP_MAX` clamp** (`iqreplay.c:123-135` vs `view.c:477-524`) | Resets `lp` at start and when `lost != 0`; clamps `if (n > IQLP_MAX) n = IQLP_MAX`; calls `iqlp_load8` + `iqlp_phase`/`iqlp_bare`. `iq44` LUT prebuilt. | Identical for `IQ8_MRC4`, `IQ44`, `PHASE8`. Because `OFFSET_BLOCK == IQLP_MAX == 8192` and `r.h.n > OFFSET_BLOCK` is rejected at `iqreplay.c:110` (and `view.c:625`), the `n > IQLP_MAX` clamp is currently dead code in both. | **No.** (If `OFFSET_BLOCK` ever grew past `IQLP_MAX`, `iqreplay.c:151` would add clamped `n` to `samples` whereas `view.c:629` adds unclamped `r->u.h.n`.) |
| **`block_done()`: `sure` / `measure` & `offset_doubt()`** (`iqreplay.c:138` vs `view.c:428-430, 443-447`) | Hardcodes `measure = 1` in `offset_remove()`; never calls `offset_doubt()` / `offset_forget()`. | **Matches `analog_view -r`** (`sure = g_file \|\| ...` is always `1`; `offset_doubt` is gated on `!g_file`). **Differs from live `analog_view`**: live holds `measure = 0` for the first `SURE_AFTER = 8` clear fields (~0.13 s), drops `measure = 0` on any unclear field, and forgets offsets after `FORGET_AFTER = 45` unclear fields. | **Yes vs live `analog_view`** (no vs `analog_view -r`). Empirically tested on the first 10 s of `good_R8_60s.iqp`: simulating `sure = (g_good >= 8)` changed the luma hash (`d23a1ce029b9dfc9` → `07f9092b611b55d9`), though summary stats were identical. On a weak/noisy clip (`lost = 0`), `measure = 1` will learn DC offset from noise, diverging materially from live goggles. |
| **`block_done()`: `offset_regain()` / `gain_epoch`** (`iqreplay.c:137-139` vs `view.c:438-440`, `radio.c:310-315`) | Never calls `offset_regain()`; ignores `r.h.shift`. | **Matches `analog_view -r`** (`replay()` leaves `rec.gain_epoch`, `gain`, `led` at 0). **Differs from live `analog_view`**: with `IQP_F_FAST_GAIN`, `radio.c` decodes gain from `h.shift` (`>= 16`, `db = shift - 100`) and `view.c:439` calls `offset_regain()` whenever `abs(gain - at) >= 6` dB. | **Yes vs live `analog_view`** (no vs `analog_view -r`). Header scan of `good_R8_60s.iqp` found `shift = 107..127` (+7..+27 dB), 181 gain changes, and 23 `>= 6` dB `offset_regain()` triggers. Simulating them on the first 10 s changed the luma hash (`d23a1ce029b9dfc9` → `c1e66b43634101ed`), with identical summary stats. |
| **`block_done()`: `antenna_join()`** (`iqreplay.c:139` vs `view.c:448`) | `antenna_join(&join, ph, n, ant, !lost)` with zero-init `join`. | Identical. (`good_R8_60s.iqp` has `ant = 0` on all 112,721 frames.) | **No.** |
| **`decode()`: call order & `noise_steps()` placement** (`iqreplay.c:141-148` vs `view.c:527-545`) | `noise_steps(ph, n)` runs once per frame *before* `fm_cvbs_skip()` and the `PIECE = 2048` loop; `F.steps += n` (even though `noise_steps` tests `n - 1` transitions). | Identical order and exact same `V.jumps += noise_steps(ph, n); V.steps += n;`. Both omit `V.parity.n` advance on `gone > 1` (scaler-only) and both call `field_end()` once for `gone > 0`. | **No.** |
| **`lost` handling** (`iqreplay.c:115-116, 126, 139, 142-143, 151-152` vs `view.c:479-486, 512, 532-534`) | Accumulates `lost` across `n == 0` frames; resets `iqlp`, passes `!lost` to `antenna_join`, calls `fm_cvbs_skip(&D, lost)`. | Identical to `view.c` (`clean` + `decode`). Note: trailing `n == 0, lost > 0` frame at EOF is counted in `lost_all` but not in `samples` or `fm_cvbs_skip`. | **No** (when `lost = 0`, none of the gap paths trigger). |
| **`field_end()`: clear-field rule & `lines`** (`iqreplay.c:44-47, 55` vs `view.c:330, 376-380`) | `lines = D.hsync_count - F.hsync0`; `clear = lines > 200 && F.jumps * 100ull < F.steps * (uint64_t)NOISE_CLEAR`; resets `F.jumps = F.steps = 0; F.hsync0 = D.hsync_count`. | Exact match (`NOISE_CLEAR = 8`, 64-bit product). | **No.** |
| **`field_end()`: `D.out_h` timing on standard switch** (`iqreplay.c:48` vs `view.c:335, 395`) | Reads `D.out_h` *after* `fm_cvbs_process_phase8` returns `> 0`. | `view.c` captures `V.f->h` at `field_begin()` (`view.c:335`) and copies `V.f->h` lines at `field_end()`. Because `std_vote()` updates `D.out_h` inside `field_sync()` right as a field ends (`fm_cvbs_demod.c:1698, 1741, 1753`), on the transition field (NTSC→PAL) `iqreplay` hashes 288 lines (48 undrawn) instead of 240. | **No** for NTSC recordings (like `good_R8_60s.iqp`); **Yes** on the 4th field of a PAL recording (even with `lost = 0`). |
| **Per-second bucketing & `on_time`** (`iqreplay.c:58-66, 153, 163` vs `view.c:392, 714-740`) | Buckets every exact `RATE` samples (`15,360,000`); `on_time` uses `double` percentage of `D.hsync_on_time - S.on_time` over `D.line_ctr - S.line_ctr` (live line counters at the frame boundary, including the in-progress field `F`, whereas `fields`/`noise`/`lines` cover only completed fields). Final summary `on_time` (`iqreplay.c:163`) also uses live `D.hsync_on_time / D.line_ctr`. | `view.c:726` (`status()`) uses wall-clock intervals (250 ms for first 60 fields, then 1 s) and integer truncation `* 100 / all`, with the same completed-field vs live-line boundary split (`view.c:392` snapshots `g_kept` at `field_end()` for the HUD). | **Minor display/bucket difference only** (sample-based 1 s buckets are better for deterministic offline replay; does not alter decoded picture or total field counts). |
| **Host architecture (x86_64 scalar vs ARM64 NEON)** | PC build compiles `CVBS_NEON == 0` and scalar `iqlp.c`. | Goggles build runs AArch64 NEON kernels. `fm_cvbs_demod.c` and `iqlp.c` are written for bit-exact scalar/NEON parity, but `offset.c` uses `float` + `cos`/`sin` where libm/FMA rounding across architectures is not guaranteed bit-identical. | **Potentially yes** if comparing hashes across PC and ARM64 goggles (untested here). |

---

## 2. Correctness and Robustness of the C

- **Malformed file bounds (`iqreplay.c:108-113, 123-135`) — memory-safe, one EOF bug:**
  - `r.h.n` (`uint16_t`) is checked against `OFFSET_BLOCK` (`8192`) before `body + sizeof r.h > sizeof r.bytes` (`65536`). Max `iqrec_payload(&r.h)` for `n <= 8192` is `65536` (no `uint32_t` overflow); `r.bytes`, `ph[OFFSET_BLOCK]`, `lp.i[8 + IQLP_MAX]`, and `A[ant]` (`ant` masked to `0..3` via `IQP_FMT_ANT`) cannot overflow. For `IQ8_MRC4` with `n > 0`, `body = 16 + 2 * n >= 18`, so `memcpy(&p0, src, 4)` and `iqlp_load8(..., src + 16, n, ...)` are in bounds.
  - **Bug (`iqreplay.c:108`):** `if (fread(&r.h, sizeof r.h, 1, fp) != 1) break;` treats a truncated trailing header (1..15 bytes) or a read error (`ferror(fp)`) as clean EOF and exits `0`. Confirmed empirically on a 10-byte junk file (`rc=0`) and a valid frame + 10-byte tail (`rc=0`).
  - **Accounting quirks (`iqreplay.c:114-116, 135`):** `frames++` and `lost_all += r.h.lost` run before rejecting unsupported formats (`IQ8X4`/`PH8X2`), so a 1-frame `IQ8X4` file reports `frames 1` before returning `rc = 1`. Also `lost` (`uint32_t`, line 105) can wrap modulo 2³² if multiple `n == 0` frames sum above `UINT32_MAX` (same as `view.c:479`), and a trailing `n == 0, lost > 0` frame is counted in `lost_all` but omitted from `samples` and `fm_cvbs_skip`.
- **Option parsing (`iqreplay.c:72-87`):**
  - Only `argv[i][1]` is inspected (`argv[i][2]` is never checked to be `'\0'`). Confirmed: `-quiet` is accepted as `-q`; attached values like `-n0.1` misparse the next argument as the value; bare `-` errors with `- needs a value` (or consumes the next arg and prints `unknown option -`).
  - `atof`/`atoi`/`atol` perform no validation: `-n abc` parses as `0` (replays entire file), `-n -5` exits after 0 frames with `rc = 0`, `-c 99` prints `click_filter=99` while `fm_cvbs_demod.c` treats it as `0` (off), and multiple positional paths silently keep only the last.
  - `-d` without `-o`, `-o` without `-d`, out-of-range `-d` (e.g. `-d 59` when 59 fields exist), and `fopen` failure on `-o` (`iqreplay.c:53`, calls `perror` only) all exit `0`; `fwrite`/`fclose` errors are unchecked.
- **Hash (`iqreplay.c:41, 49`):**
  - **Constant typo:** `iqreplay.c:41` initializes `g_hash = 1469598103934665603ull` (`0x14650fb0739d0383`, 19 digits) instead of the standard FNV-1a-64 offset basis `14695981039346656037ull` (`0xcbf29ce484222325`, 20 digits — missing the trailing `7`). Line 49 uses the exact standard FNV-1a-64 prime `1099511628211ull`.
  - Internally deterministic and collision-sound for self-comparison, but will not match standard FNV-1a-64 tools and fixing it later will invalidate recorded baseline hashes.
- **PGM dump index (`iqreplay.c:50-54`):**
  - `(long)(T.fields + S.fields - 1) == g_dump` is **0-based** (`0 .. T.fields - 1`). Verified with `-n 1` (59 fields): `-d 0` writes field 0 (153,615 bytes = 15-byte `P5\n640 240\n255\n` header + `640 * 240` bytes), `-d 58` writes the last field, `-d 59` writes nothing. `fwrite(D.out_y, CVBS_OUT_W, (size_t)h, f)` writes contiguous rows `0..h-1` cleanly in `"wb"` mode.
- **Timing calls & 64-bit arithmetic (`iqreplay.c:33-37, 39, 46, 104, 151, 165-167`):**
  - `ns()` widens `(uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec` cleanly to 64-bit (no 32-bit overflow). `clock_gettime` return value is unchecked (benign in practice).
  - `F.jumps * 100ull < F.steps * (uint64_t)NOISE_CLEAR` is safe 64-bit arithmetic. `S.lines`/`T.lines` and `D.line_ctr` are 32-bit `unsigned` (safe up to ~75.8 hours of video).
  - `PRId64`/`PRIu64`/`PRIx64` are used consistently; safe on both Windows LLP64 and Linux LP64.
- **Windows vs Linux:**
  - Builds cleanly on Windows w64devkit GCC 16.2.0 at both `-O3` and `-O0` with `-DCVBS_OUT_YUV -std=gnu11 -Wall -Wextra` (0 warnings), even without `-pthread` (despite `iqrec.h:22` including `<pthread.h>`, because `iqrec_start*` is `static inline` and uncalled).
  - Binary I/O modes (`"rb"`, `"wb"`) prevent CRLF corruption on Windows. `long g_dump` is 32-bit on Windows vs 64-bit on Linux (immaterial up to 2³¹ fields). Requires GCC/Clang + POSIX headers (`<pthread.h>`, `<unistd.h>`, `clock_gettime`), so Linux and MinGW-w64/w64devkit work; bare MSVC would not.
  - Omitting `-DCVBS_OUT_YUV` fails to compile (`D.out_y` undefined); `#define CVBS_OUT_YUV` before line 16 would make it self-contained.

---

## 3. Soundness of Statistics and Hash as a Regression Baseline

As a **luma-only, field-end determinism check** on `good_R8_60s.iqp`, the hash and summary numbers (`fields`, `clear`, `noise`, `lines/field`, `on_time`) are repeatable and sensitive to single-bit luma changes (verified across default, `-l 0`, `sure`, and `offset_regain` runs). However, they have important blind spots:

1. **Chroma is not hashed or reported (`iqreplay.c:49, 161-164`):** `D.out_c[0]` (Cb), `D.out_c[1]` (Cr), and `D.color_locked` are omitted. Although major burst-lock changes perturb `D.out_y` indirectly via `comb_luma` and RGB→Y clamping, chroma-only regressions (Cb/Cr swap, hue/saturation errors, chroma filter bugs that preserve Y) can pass with an identical luma hash.
2. **`D.line_noise` is unchecked:** `view.c:350` feeds `D.line_noise[0..h-1]` into `field_calm()` (`picture.c`) for burst/lost-line holding. Regressions in `noise_stretch()` or `line_noise` are completely invisible to `iqreplay`.
3. **Intra-field timing and latency are invisible:** `g_hash` runs only at `field_end()`. It never checks per-`PIECE` line progress (`field_grow`), `D.cur_line`, `D.ph_pend_n`, `D.line_start`, or `camera_rate()`. A change that buffers an entire field before emitting lines (+16.7 ms latency — directly violating the owner's #1 priority) yields the exact same hash and stats.
4. **Field parity (`D.vs_frac` / `parity_next`) and post-demod scaler (`picture.c`) are untested:** Interlace/OSD-jitter regressions and `temporal_filter`/`hold_lost_lines` changes are outside `iqreplay`'s scope.
5. **Coverage of the single current baseline clip (`good_R8_60s.iqp`):** Static camera, strong signal (-52..-54 dB), `noise 0.036%`, `clear 100%`, `lost 0`, `ant = 0` on every frame, NTSC only, `IQ8_MRC4` only. This clip barely exercises click filtering, flywheel holdover, `steady_black` under fades, `antenna_join`, `fm_cvbs_skip`, or PAL paths. (The developer's evidence doc honestly flags weak-signal files and `IQ8X4`/`PH8X2` as `NOT RUN`.)

---

## 4. Soundness of CPU Split Measurement and Honesty of Wording

- **Timer overhead:** Measured on this Windows/w64devkit host: `clock_getres(CLOCK_MONOTONIC)` = `100 ns`; 1,000,000 `ns()` calls averaged **`44.44 ns/call`**. With 4 calls per 8176-sample frame (~178 ns/frame = `0.022 ns/sample`), timer overhead is ~0.5% of `offset` (~8.1 µs/frame) and <0.05% of `phase` (~127 µs/frame) and `decode` (~342 µs/frame) — negligible for a coarse split.
- **What is and is not included:**
  - `t_phase` (`t1 - t0`): `iqlp_load8` + `iqlp_phase`/`iqlp_bare` (excludes `view.c`'s `four_heard`).
  - `t_offset` (`t2 - t1`): `offset_remove` + `antenna_join` (excludes `view.c`'s `sqrtf` and `C.mu` ring-push).
  - `t_decode` (`t3 - t2`): `noise_steps` + `fm_cvbs_skip` + `fm_cvbs_process_phase8` **plus `field_end()`**, which includes the harness's own FNV-1a luma hashing loop over 552.3M pixels (**measured `0.66 ns/sample`, `1.59%` of `t_decode`** on `-n 10`) and, when `-d`/`-o` is used, PGM disk I/O. Excludes `view.c`'s `field_grow` copies, `camera_rate`, `scaler` (`field_calm` + `picture_across`/`picture_down`), and `iqreplay`'s own `fread`.
  - **Denominator bug when `lost > 0` (`iqreplay.c:151, 166`):** `ns/sample` divides by `samples` (`decoded + lost`), understating per-sample work on lossy recordings (no effect on `good_R8_60s.iqp` where `lost = 0`).
  - **Wall-clock vs CPU time:** `CLOCK_MONOTONIC` measures wall time, so PC background load or turbo/throttling skews whichever step gets preempted (visible as ~0.5–1.5 ns/sample run-to-run variation).
- **Wording honesty (`mods/analog/README.md:293-302`, `docs/tangzlol/evidence/phase5/README.md:86-100`):**
  - **Honest and clear.** Both explicitly state that `iqreplay` is NOT `analog_view`, runs single-threaded on the PC, and that its times are the PC's and say nothing about goggles latency (`เวลาเป็นของ PC เครื่องนี้ ไม่ใช่ของแว่น และไม่ใช่ความหน่วง; ใช้เทียบสัดส่วนเท่านั้น`).
  - The developer's ~72% / ~27% / ~2% proportions agree with our run (71.6% / 26.7% / 1.7%).
  - Minor doc omissions: `mods/analog/README.md:293-302` omits that `IQ8X4` and `PH8X2` are unsupported (though `iqreplay.c:15` and the evidence doc mention it), and `mods/analog/README.md:290-291` still retains an older bullet saying `"Not tried yet: a recording of a signal, one longer than 5 s"` immediately above the new `iqreplay` paragraph.

---

## 5. Independent Build & Replay Results

Compiled in a temporary folder outside the repo:
`gcc -O3 -DCVBS_OUT_YUV -std=gnu11 -Wall -Wextra test/iqreplay.c view/iqlp.c view/offset.c -lm -o iqreplay.exe` → **0 warnings, exit 0** (also built cleanly at `-O0`).

Replayed `C:\Users\thani\tzmod-iq\good_R8_60s.iqp` (112,721 frames, 921,606,896 samples, 60.000 s, `lost 0`, NTSC 240 lines):

| Run | fields | clear | noise | lines/field | on_time | picture hash | CPU split (this PC, 1 thread) | Matches developer? |
|---|---|---|---|---|---|---|---|---|
| **Default** (`-l 1 -c 2 -b 1 -y 1`) | 3596 | 3596 (100.00%) | 0.036% | 258.90 | 98.62% | **`6ababc5f23798054`** | phase 15.56, offset 0.99, decode 41.79 ns/sample; 53.762 s (89.6% RT) | **Yes — exact hash & stats match** |
| **`-l 0`** (`channel_filter=0`) | 3596 | 3596 (100.00%) | 0.046% | 258.86 | 98.60% | **`b29d1d2370ae5ede`** | phase 4.23, offset 0.99, decode 41.87 ns/sample; 43.396 s (72.3% RT) | **Yes — exact hash & stats match** |

Default-settings hash equals **`6ababc5f23798054`** (confirmed).

---

## 6. Classified Findings

### BLOCKER
*(None.)*

### MAJOR
*(None.)*

### MINOR
1. **`mods/analog/test/iqreplay.c:41` — Typo in FNV-1a-64 offset basis.** `1469598103934665603ull` is missing the trailing `7` of standard FNV-1a-64 (`14695981039346656037ull`). Works as an internal checksum, but diverges from standard FNV-1a-64 and correcting it later will shift all recorded hashes; decide now before accumulating more baselines.
2. **`mods/analog/test/iqreplay.c:108` — Truncated trailing header or `fread` error exits with `rc = 0`.** Reading 1..15 trailing bytes (or hitting `ferror`) breaks out of the loop silently with exit code `0`. Read with `fread(&r.h, 1, sizeof r.h, fp)` and set `rc = 1` if `got != 0 || ferror(fp)`.
3. **`mods/analog/test/iqreplay.c:48-49, 161-164` — Regression baseline omits chroma (`D.out_c`, `D.color_locked`), `D.line_noise`, and intra-field progress.** Before modifying reception code, consider hashing `D.out_c` and `D.line_noise` (separately or combined) and printing `color_locked` so color/line-noise regressions cannot slip past a luma-only hash; also capture `h` before `fm_cvbs_process_phase8` (as `view.c:335` does) so PAL auto-detect transition fields don't hash 48 undrawn lines.
4. **`mods/analog/test/iqreplay.c:138` vs `mods/analog/view/view.c:429, 439, 443` — Matches `analog_view -r`, but diverges from live `analog_view` on `sure`/`measure`, `offset_doubt`, and `offset_regain`.** Harmless for clean-signal A/B baselines (though it alters pixels on `good_R8_60s.iqp` due to initial 8 fields and 23 `>= 6` dB gain shifts in `h.shift`), but will mislead weak-signal experiments where unconditional `measure = 1` learns DC offset from noise.
5. **`mods/analog/test/iqreplay.c:72-87, 50-54` — Loose CLI parsing and unvalidated arguments.** Missing `argv[i][2] == '\0'` check (`-quiet` accepted, `-n0.1` misparsed), unvalidated `atoi`/`atof` (`-c 99` silently disables click filter while printing `99`, `-n abc` runs full file, `-n -5` processes 0 frames with `rc = 0`), and `-o` write failure (`perror` on line 53) leaves `rc = 0`.
6. **`mods/analog/test/iqreplay.c:140-151, 165-167` — Timing accounting quirks.** `t_decode` includes `field_end()`'s FNV-1a hashing (~1.6% of `t_decode`) and optional PGM I/O; `ns/sample` divides by `decoded + lost` rather than decoded samples (understates per-sample work when `lost > 0`); `CLOCK_MONOTONIC` reflects wall-clock preemption rather than thread CPU time.
7. **`mods/analog/test/iqreplay.c:114-116, 135` & `mods/analog/README.md:290-302` — Minor error-path accounting and doc polish.** `frames`/`lost_all` increment before rejecting unsupported formats; `lost` (`uint32_t`) can wrap across multiple `n == 0` frames; `mods/analog/README.md:293-302` omits the supported-format list (`IQ8_MRC4`/`PHASE8`/`IQ44`) and line 290 still says `"Not tried yet: a recording of a signal, one longer than 5 s"`.

### NOTE
- **`mods/analog/test/iqreplay.c:127`:** `if (n > IQLP_MAX) n = IQLP_MAX;` is currently unreachable because line 110 already rejects `r.h.n > OFFSET_BLOCK` and `OFFSET_BLOCK == IQLP_MAX == 8192`.
- **`mods/analog/test/iqreplay.c:16`:** Requires `-DCVBS_OUT_YUV` on the compiler command line (documented in comment/README); defining it before `#include "../view/fm_cvbs_demod.c"` would prevent accidental build failures.
- **`mods/analog/test/iqreplay.c:163`:** Final `on_time` uses live `D.hsync_on_time / D.line_ctr` (including the unfinished trailing field), while `T.fields`/`T.lines`/`T.jumps`/`T.steps` include only completed fields (same as `view.c:726`).
- **Single-clip scope:** `good_R8_60s.iqp` is a clean, static, `lost = 0`, single-antenna-id NTSC clip; weak-signal, `lost > 0`, and PAL clips are still needed before drawing conclusions about weak-signal or PAL reception changes.

---

## 7. What Was Not Checked or Run

- Did **not** build or run `iqreplay.c` on Linux or AArch64, and did **not** compare hashes against `analog_view -r` running on the goggles (NEON vs scalar / `offset.c` float parity unverified).
- Did **not** visually inspect a dumped PGM image (verified header/file size `153,615` bytes only).
- Did **not** run on PAL, weak-signal/noisy, `lost > 0`, `IQ44`, or `PHASE8` real recordings (only synthetic malformed/edge-case `.iqp` files).
- Did **not** run `-c 0`, `-c 1`, `-b 0`, or `-y 0` across the full 60 s recording.

---

PASS
