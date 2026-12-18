# Antigravity Review — Phase 12 Round 1 (`0.3.5`, commit `9fd66a39`)

- **Reviewed commit**: `9fd66a39` (detached HEAD, branch `tz/release-0.3.5`)
- **Diffs reviewed**: `changes_nohb_27b6a605_to_9fd66a39.diff` (Phase 11 → `0.3.5`) and `stat_live_171803a9_to_9fd66a39.txt` (public `0.3.3` → `0.3.5`, including the upstream `0.6.0` port).
- **Scope**: Independent, read-only public-release review of all release items, Thai/English web texts against flight evidence, `0.3.3 → 0.3.5` upgrade/settings migration, goggles Thai UI table, new capability safety, and standalone C unit tests (compiled in an external scratch folder).

---

## Findings

No **BLOCKER** or **MAJOR** findings. All Phase 11 public-release items are complete and verified.

### MINOR-1 — `mods/analog/README.md:299` (origin: `this change`)
Line 299 states: *"What this README says of the headband below is upstream's."* However, the main `**The headband's antennas.**` section is **above** at `mods/analog/README.md:181-198` (while the HUD `H2`/`H3` note is below at `:387`).
- **Fix**: Change `"below"` to `"elsewhere"` (or `"above and below"`).

### MINOR-2 — `host/web/lang/en.json:889,956` (origin: `this change`)
The English release note reads *"a very bright sky may show strips a frame old for 1 to 2 frames"*. Because `HOLD_MAX = 2` (`mods/analog/view/picture.c:682`), on the second held frame the strip is 2 frames old (which the Thai text `แถบภาพเก่าค้าง 1 ถึง 2 เฟรม` states accurately).
- **Fix**: Change `"strips a frame old for 1 to 2 frames"` to `"strips 1 to 2 frames old"` in `host/web/lang/en.json:889` and `:956`.

### MINOR-3 — `device/lib/ui/lang/th.txt` & `device/lib/ui/lang_th.h` vs `mods/analog/channels.c:571,584,596,768` (origin: `upstream` / `this change` 0.6.0 port)
Almost all new `0.6.0` goggles UI strings are translated in `device/lib/ui/lang/th.txt` and `lang_th.h` (247 entries total: 227 sorted exact entries + 20 hole patterns, 0 sort errors). A few minor fragments have no Thai entry yet and fall back to English on the goggles:
- `"%d scanned"` (`mods/analog/channels.c:768`: `"%d with video  ·  %d scanned"` splits on `" · "` in `device/lib/ui/draw.c:186` and renders half-Thai as `"มีภาพ 2 ช่อง  ·  40 scanned"`).
- Live Spectrum subtitle fragments (`mods/analog/channels.c:571` `"%u–%u · %d ch"`, `:584` `" · Video: "`, `:596` `"%s · Peak: %c%d"`).
- **Fix**: Non-blocking; add `%d scanned` (`สแกนแล้ว %d ช่อง`) and optionally the Live Spectrum subtitle labels to `device/lib/ui/lang/th.txt` and regenerate `lang_th.h` in a future update.

### NOTE-1 — `host/web/src/lib/mod-th.ts:42,55` (origin: `old fork`)
The previous `0.3.3` `description` (ending in `Beta:`) and `search_on_open.help` keys are still present alongside the new `0.3.5` keys (`:57-58`). This is harmless and preserves Thai display for users viewing an already-installed `0.3.3` manifest before upgrading.

### NOTE-2 — `mods/analog/view/trim.c` & `mods/analog/view/view.c:597` (origin: `this change` / `upstream`)
As disclosed transparently in the web release notes, `TZ_NO_HEADBAND=1` was verified by code review and C unit tests rather than a separate flight, and `TZ_CLOCK_FOLLOW=1` was flight-tested on one NTSC setup (PAL and other cameras rely on `pace_test` and upstream `0.6.0`). Both flags are well-bounded and honestly documented.

### NOTE-3 — `mods/analog/test/torn_test.c` (origin: `upstream` / `old fork`)
`torn_test.c` tests upstream's default (`TZ_HOLD_NOISY_LINES=0`) and fails 20 assertions when compiled with `-DTZ_HOLD_NOISY_LINES=1`, as expected and documented in `mods/analog/README.md:296-297`.

---

## Verification Details

### 1. Release Items & Upgrade Path (`0.3.3 → 0.3.5`)
- **`mods/analog/mod.json`**:
  - `version` is `"0.3.5"` (`:6`): valid non-prerelease SemVer; `host/web/src/lib/mod-catalog.ts:23,45` (`!prerelease(...) && gt("0.3.5", "0.3.3")`) marks it latest and offers it as an automatic update to `0.3.3` users.
  - `capabilities` (`:29`): `"(this test build only)"` removed; `/dev/mem` ±100 ppm clock capability is accurately stated.
  - `config` help texts (`:114`, `:197`, `:225`): all three headband clauses removed; every label, option, summary, description, and help string in `mods/analog/mod.json` has an exact match in `host/web/src/lib/mod-th.ts`.
  - `build.bins.analog_view.cflags` (`:78-84`): `["-O3", "-DCVBS_OUT_YUV", "-DTZ_HOLD_NOISY_LINES=1", "-DTZ_CLOCK_FOLLOW=1", "-DTZ_NO_HEADBAND=1"]`.
- **`mods/analog/README.md`**: Antennas table row (`:48`), panel paragraph (`:208`), single `0.3.5` three-flag bullet (`:289-301`), and credits line (`:414-415`) are all updated; no remaining references calling `0.3.5` a RAM-only test build.
- **`host/web/src/lib/mod-th.ts` & `host/web/lang/en.json`**: Verified programmatically across `mod-th.ts`, `+page.svelte`, and `about/+page.svelte` — **0 missing** `mod.json` keys in `mod-th.ts`, **0 stale** keys in `en.json`, and **0 untranslated** Thai lines.
- **Settings & state migration (`0.3.3 → 0.3.5`)**:
  - Compared `171803a9:mods/analog/mod.json` vs `9fd66a39:mods/analog/mod.json`: **0 removed** keys, **0 added** keys, **0 changed** types or enum option values.
  - Only `search_on_open.default` changed (`true` → `false`). Because `device/runtime/common/tgc.c:602-615` stores only user-modified keys in `analog.conf` and falls back to the installed schema's `f.def` for untouched keys, existing user settings are kept across the upgrade while untouched `search_on_open` adopts the new `false` default.
  - `mods/analog/channels.c:7-11` (`scan-results.txt` and `analog.conf`) remains backward compatible with `0.3.3` files and preserves unknown keys.

### 2. Web Texts (Thai & English) vs Evidence
- Checked `host/web/src/routes/+page.svelte:91-101`, `host/web/src/routes/about/+page.svelte:24,34-42`, and `host/web/lang/en.json:884-890,951-958`:
  - `(รุ่นทดสอบ)` / `(test version)` matches the fork's site-wide convention used for `0.3.3` and other community releases.
  - `27 ms` is properly attributed to tinkerglass.
  - `about 1 to 5 ms less than the previous version, depending on how long you fly` matches the `0.3.3` release notes (`3.8–8 ms` before ~11 min wrap) minus `0.3.4-holdclock`'s flight log (`panel` flat `3.1–3.2 ms`) = `0.6–4.9 ms`.
  - Limitations are stated candidly: single goggles/NTSC camera/VTX setup, flown build still used headband antennas while leaving them unused was checked in code only, PAL untested, weak-signal noise flashes still occur, and bright skies may show held strips for 1–2 frames.

### 3. Upstream `0.6.0` Port Public-Release Safety Check
- **Media-service capture patch (`mods/analog/capture.c`, `mods/analog/record.c:182,256`, `mods/analog/view/service.c:328,337`)**:
  - Locates `/system/bin/dji_media_server` via `/proc/<pid>/cmdline` and `/system/lib64/libOmxLcdcWBSource.so` via executable `/proc/<pid>/maps` entry, verifies 10 surrounding ARM64 instructions (`LOOP[]`) before swapping `BL` (`0x97fff62b`) ↔ `NOP` (`0xd503201f`) in private process RAM (leaving `/system` untouched), returns `CAPTURE_UNKNOWN` on any mismatch, and restores `capture_full(0)` both on normal recording stop (`record.c:256`) and on service teardown/UI crash recovery (`service.c:328,337`).
- **PLL clock follow (`mods/analog/view/trim.c`) & panel blanking (`mods/analog/view/pace.h`)**: Unchanged since Phases 8/10/11 — DT-validated, clamped to ±100 ppm, slewed at ≤1 ppm/refresh, restored on all exit and crash-recovery paths.
- **No headband (`TZ_NO_HEADBAND=1`, `mods/analog/view/view.c:597`)**: Unchanged since Phase 11 PASS (`27b6a605`).

### 4. Tests Run (w64devkit `gcc`, built in external scratch folder)

| Test | Flags | Result |
| :--- | :--- | :--- |
| `headband_test.c` | `-O3 -Wall -Wextra -std=gnu11` | `headband: ok` (exit 0) |
| `pace_test.c` | `-O3 -Wall -Wextra -std=gnu11` | `ok` — NTSC/PAL & window clock-follow locked 999–1001 µs ahead (exit 0) |
| `video_test.c` | `-O3 -Wall -Wextra -std=gnu11` | `video: ok` (exit 0) |
| `picture_test.c` | `-O3 -Wall -Wextra -std=gnu11` | `ok` (exit 0) |
| `cp_mrc4_test.c` | `-O3 -Wall -Wextra -std=gnu11` | `cp_mrc4: ok (4-ant gain 6.85 dB)` (exit 0; upstream `-Wmisleading-indentation` in `cp_mrc4.h:145-146`) |
| `antenna_test.c` | `-O3 -Wall -Wextra -std=gnu11` | `ok` (exit 0) |
| `torn_test.c` | `-O3` (default flag `0`) | `ok` (exit 0) |
| `torn_test.c` | `-O3 -DTZ_HOLD_NOISY_LINES=1` | `FAIL` (exit 1, 20 failures — expected, matches Phase 9/10) |
| `sync_test.c` | `-O3 -DTZ_HOLD_NOISY_LINES=1` | `sync: ok` (exit 0) |

**NOT RUN**:
- `npx tsx --test` on `host/web/**` and `mods/analog/**` (`node_modules` is not installed in this read-only checkout; did not install packages).
- `./tg dev build` (ARM/aarch64 cross-compilation) and `host/web/build-tangzlol.sh` (read-only review; did not modify repo or write build outputs inside it).
- Linux/POSIX-only C tests (`capture_test.c`, `channels.test.ts`, `entry_test.c`, `service_test.c`, `spectrum_test.c`, etc.).
- On-goggles ADB/USB install, upgrade from `0.3.3`, and flight tests.

---

PASS
