# Antigravity review — Phase 18 round 1: Tangzlol-FPV Mod 0.3.9-b2 (`a6592703`)

Independent read-only review of `26c97200..a6592703` (`C:\Users\thani\tzmod-review\p18r1-ag\repo`, `changes_26c97200_to_a6592703.diff`, `adjust_bar_host_render.png`). No repository files were modified (`git status --short` clean). Scratch builds ran outside the repo with `w64devkit` GCC 16.2.0 (`x86_64`).

**Summary:** The design is clean, well-bounded, and keeps the all-zero path bit-for-bit identical. No BLOCKER or MAJOR defects were found. There are several MINOR robustness/edge-case items (mostly in `hud.c`, `adjust.c`, and `tone.h`) and two minor wording inaccuracies (`docs/safety.md`, `tone.h` comment). Linux `hud_test.c`, aarch64 clang codegen/NEON, `tsc`/`pnpm test`, the 7-tile quick bar render, and real-goggles timing were NOT RUN here.

---

## Findings

### MINOR

1. **`mods/analog/view/hud.c:210` — `wait_quit()` busy-spins for up to 200 ms if `poll()` fails persistently.**
   `if (poll(p, 2, (int)left) <= 0) continue;` treats `poll() == -1` with `errno != EINTR` identically to timeout/signal interruption, looping tightly until `until - mono_ms() <= 0`.
   - *Fix:* On `r < 0 && errno != EINTR`, wait out the remaining `left` ms (or break out of the poll loop after closing/logging) instead of spinning.

2. **`mods/analog/view/hud.c:213-214` — `POLLIN` masks concurrent socket errors, and a datagram flood burns CPU for 200 ms.**
   `if (p[1].revents & POLLIN) ... else if (p[1].revents) { close(*tone); *tone = -1; }` skips the close branch whenever `POLLIN` is set alongside `POLLERR`/`POLLNVAL`/`POLLHUP`. Also, `dgram_newest()` drains at most 64 datagrams per call (`mods/analog/beep.h:109`), so a continuous flood keeps `poll()` waking immediately until `until` passes (RT threads are protected because the HUD thread is `SCHED_OTHER` nice 10, so impact is confined to one normal-priority core).
   - *Fix:* Check `p[1].revents & (POLLERR | POLLHUP | POLLNVAL)` explicitly (after draining if desired) and close/`*tone = -1` on error.

3. **`mods/analog/view/hud.c:213` (with `mods/analog/beep.h:104-115`) — bad-magic 4-byte datagram drops an earlier valid one in the same batch.**
   `dgram_newest()` replaces `p` for every datagram of `len == 4`, regardless of magic. If a valid `TONE_MAGIC` word and a bogus 4-byte word (`0x01020304`) arrive before the same wake-up, `dgram_newest()` returns the bogus word and `w >> 24 == TONE_MAGIC` rejects it, silently losing the valid update.
   - *Fix:* Add a small helper or loop that checks `w >> 24 == TONE_MAGIC` inside the drain loop so invalid 4-byte words are skipped instead of overwriting the newest valid word.

4. **`mods/analog/adjust.c:75-78` — `unsaved` is cleared before `save(&t)` succeeds.**
   If `save(&t)` fails at the 1.5 s timer, `note = "Could not be saved"` is shown, but `unsaved` is already `0`. When the user closes the bar (`adjust.c:82`), `save(&t)` is not retried, so the change is lost even if the failure was transient.
   - *Fix:* Track a separate `save_failed` flag (or retry `save(&t)` on close when the last save failed) while keeping `"Could not be saved"` on screen without retrying every 250 ms.

5. **`mods/analog/adjust.c:69,75` — navigation resets the 1.5 s save debounce.**
   `if (k != TG_UI_NONE) last = now;` runs for `LEFT`/`RIGHT` and clamped `UP`/`DOWN` presses too, not just when `changed != 0`. Moving across tiles once a second indefinitely delays writing `picture.conf` until 1.5 s of total inactivity or close.
   - *Fix:* Track `dirty_at` (set when `changed`, or kept from the first unsaved change / last change) separately from `last` (used for `IDLE_MS`).

6. **`mods/analog/adjust.c:70-78` — viewer restart while the bar is open leaves live picture out of sync.**
   If `analog_view` restarts (e.g. crash/recovery or a remote `tg config` change triggering `VIEW_RESTART`) during the 1.5 s window before `picture.conf` is written—or if the adjuster stepped a value while `picture.sock` was down—the restarted viewer calls `tone_read()` (`mods/analog/view/view.c:1241`) and loads the old file. `adjust.c` never re-sends `t.set[t.camera]` when saving or closing, so the bar continues showing the new values with no warning while the picture shows the old ones until the user steps a value again. (Severity is MINOR because the popup holds the buttons so a user cannot trigger a menu restart directly while adjusting.)
   - *Fix:* Optionally re-send the current packed word when the 1.5 s save succeeds (and/or on close), updating `note` only on failure, or re-send when `note` is non-NULL on any keypress.

7. **`mods/analog/tone.h:29-30` — `sscanf("%d")` overflows signed `int` (UB) on hostile integers and accepts trailing junk.**
   For crafted input such as `camera=4294967297` or `1=999999999999999999999 -999999999999999999999 2`, `%d` triggers UB in C11. On our 32-bit-`long` Windows host `camera=4294967297` wrapped to `camera=0` (slot 1) and the huge values clamped to `10 -10 2`; on 64-bit Linux glibc `LONG_MAX` narrowed to `int` can become `-1` (clamping to `-10` instead of `10`). Also `1=2 3 4garbage`, `1=2 3 4 5`, `1=2\t3\t4`, and leading spaces before `1=` (though not before `camera=`) are accepted. Harmless for files produced by `adjust.c`, only affects hand-corrupted input.
   - *Fix:* Parse each line with `strtol()` (checking `errno == ERANGE` saturation, range, and end delimiter) and skip/reject lines with trailing garbage.

8. **`docs/safety.md:201` — slightly overstates `tone_test.c` coverage.**
   Says `tone_test.c: every setting and level, the filters unchanged`. In reality `mods/analog/test/tone_test.c:43-44` tests 441 `(bright, contrast)` pairs with `colour = clamp(b + c)` (not all 9,261 triples), and `filters()` tests one fixed triple `{ 3, -4, 7 }`. (Our independent scratch test confirmed all 9,261 triples × 256 levels pass.)
   - *Fix:* Adjust wording to e.g. `441 combined settings and every level, the filters unchanged for one setting` (or loop `colour` over `-10..10` in `tone_test.c`).

9. **`mods/analog/tone.h:60` — comment says colour reaches `"twice as much"`.**
   `tone_make()` (`tone.h:68`) computes `64 + s.colour * 6`, giving `124/64 = 1.9375×` at `+10`. `mods/analog/README.md:455` accurately says `"about 1.9 times at +10"`.
   - *Fix:* Update the comment in `tone.h:60` to match (~1.94×, `124/64`).

### NOTE

- **`mods/analog/view/picture.c:712-737` — `tone_line()` / `tone_colour()` assume `n % 8 == 0`.** No tail loop and no `_Static_assert`. Safe today because the only callers pass `FIELD_W` (640) and `FIELD_W / 2` (320), both multiples of 16 (`picture.c:58`). Adding `_Static_assert(FIELD_W / 2 % 8 == 0, "tone")` documents the precondition.
- **`mods/analog/view/picture.c:731` — signed right shift `>> 6`.** Implementation-defined in ISO C11, but arithmetic right shift on both GCC and Clang (matches `tone_chroma()` in `tone.h:79`). Zero warnings on lines 706–748 under `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshift-sign-overflow` on GCC 16.2.0.
- **`mods/analog/view/picture.c:280-297, 741-742` — one-field OSD vote transition when settings change.** On the field immediately after a tone change, `picture_begin()` compares `white[0]` (counted with the previous field's thresholds) against `white[1]` (the field before that). At most ±1 vote out of `OSD_SURE = 16`; negligible. When `contrast < 0`, adjacent input codes can round to the same output code, shifting the effective threshold by at most 1 input code. `field_tone()` also rewrites `s->osd_white`/`s->osd_black` on each 8-line chunk (idempotent).
- **`mods/analog/adjust.c:43`, `mods/analog/view/view.c:1092` — 255-byte read cap.** Worst-case `tone_print()` output is 65 bytes (`camera=4\n` + four `i=-10 -10 -10\n` lines), fitting comfortably in `text[128]` / `text[256]`. Hand-edited files over 255 bytes are silently truncated (a mid-number cut like `-10` -> `-1` parses as `-1`).
- **`mods/analog/view/hud.c:199-203` — `mono_ms()` uses `long`.** 64-bit on aarch64 Goggles 3 (no practical wrap), though `int64_t` (matching `tgc_mono_ms()`) avoids 32-bit wrap on 32-bit builds.
- **`mods/analog/view/hud.c:246` — `run/analog/` must already exist.** Same assumption as `BEEP_SOCKET` and `FINDER_SOCKET`; if missing, `dgram_listen()` fails with `ENOENT`, logs to stderr, leaves `tone = -1`, and the viewer continues safely without live adjustments.
- **`mods/analog/adjust.c:49` — silent return on popup open failure.** `ui.c` logs inside `open_common()`, so the failure is still logged there; `adjust.c` retries every 100 ms for 2 s (same as `finder.c:33`). Note that if `core.display` doesn't ack, each `tg_ui_open_popup_at()` blocks up to 1 s (`ui.c:756`), giving ~2 retries (~2.1 s total).
- **`mods/analog/adjust.c:82` — close-time save failure is log-only.** Expected on BACK/EXIT/IDLE since the popup is closing.
- **`mods/analog/adjust.c:73,80` — sticky warning note.** After `"No analog picture to show it on"` or `"Could not be saved"`, navigating with `LEFT`/`RIGHT` keeps the warning visible (useful for save errors) until a value actually changes and `dgram_send()` succeeds.
- **`mods/analog/adjust.c:24` — crash window & flash wear.** Hard crash (`SIGKILL`) or power loss within 1.5 s of a change leaves the new value only in the running viewer's RAM, not in `picture.conf`. Graceful `SIGTERM`/`SIGINT` triggers `TG_UI_EXIT` via `ui.c:36-37,576,610`, so line 82 still saves. Flash wear is minimal: at most one 65-byte atomic write (`tgc_write_atomic`, `fsync` file + dir) per 1.5 s after changes settle and one on close if unsaved, zero writes when idle.
- **`mods/analog/tone.h:40` — `tone_print()` return check.** `k += snprintf(...)` does not check individual `snprintf()` calls for `< 0`, though encoding errors cannot occur for `%d` format. Trusting `t->camera` in `0..3` is a caller invariant.
- **`mods/analog/tone.h:63-70` — `tone_make()` trusts clamped input.** All current callers pass values through `tone_parse()` or `tone_unpack()`, which call `tone_step()`.
- **`mods/analog/README.md:458` — `"some 13 instructions for 8 pixels of luma"`.** Unverified here (no aarch64 clang).

---

## Check-by-check verification

1. **Real-time path (`view/picture.c`, `view/view.c`):**
   - Bounded to `[line0, line1)` with `FIELD_W = 640` luma and `2 * 320` chroma per line, 240 (NTSC) or 288 (PAL) lines per field. `t->on == 0` returns immediately (`picture.c:740`); unchanged luma or chroma plane is skipped (`picture.c:744-745`).
   - Decoder/scaler separation: `field_grow()` (`view.c:398-412`) copies new lines into `V.f` and publishes `P.lines[V.slot]` under `P.mu`; scaler only processes `[lines, have)` (`view.c:266,275-280`) and never overlaps the decoder. Slots are not reused until `P.taken++` (`view.c:328,386`).
   - Done exactly once per line; `ring_lines()` (`picture.c:406-420`) re-runs only `line_across()`, never `field_tone()`. Chase, whole-field (`-w`/unlocked), 4:3, 16:9, and Native 2x all share the same loop; dropped fields (`view.c:270,386`) skip it cleanly.
   - Alignment/aliasing/overflow: `memcpy()` loads/stores avoid alignment and strict-aliasing UB. Across all 9,261 `(b, c, col)` triples and all 256 byte values: `t.c ∈ [64, 192]`, `y * t.c ∈ [0, 48960]`, `t.k ∈ [-14400, 14528]`, `max(y * t.c, least) + add (mod 65536) ∈ [0, 47360]` (exact, no wrap error), `(c - 128) * t.s + 32 ∈ [-15840, 15780]` (fits `int16_t`). Vector output matches `tone_luma()`/`tone_chroma()` bit-for-bit.
   - `tone_pack()` casts each `int8_t` to `(uint8_t)` before widening/shifting; no sign-extension corruption for `-128..127`.

2. **Claims 3 & 4 (`view/picture.c`):**
   - Claim 3 (`spark_line` reading `m->c[k][c][l - 1][cx]` at `picture.c:861`): holds in every branch—held (`898-901`), `!on` / `g_calm == 0` (`904-906`), and mixed (`calm()` writes identical bytes to `f` and `m` at NEON `811-812` and scalar `828`). Also holds when `g_calm` toggles mid-field, on first field, and across PAL/NTSC switches (`m->h != f->h` resets `m` and `seen[0]=seen[1]=0`, so `spark_line()` returns early until both parities are seen twice). `m->above` (luma) is copied before `field_calm()` mutates `f->y[l]` (`897,917`). Reverting line 861 in a scratch copy caused `tone_test.c` to fail 18 checks (exit 1).
   - Claim 4 (`osd_white`, `osd_black`): reset in `picture_begin()` (`296-297`), updated in `field_tone()` (`741-742`), used in both `find_text()` (`196`, 4:3 and 16:9) and `find_text_2x()` (`238`, Native 2x), NEON and scalar. `osd_white > osd_black > 0` for all 9,261 triples (min `osd_black = 7` at `b=-10, c=+10`; `osd_white` clamps to `255` when pushed high, matching README).

3. **HUD thread (`view/hud.c`):**
   - Keeps 200 ms cadence (`until = mono_ms() + 200`, polls remaining `left`). Stops immediately on `R.quit` (`eventfd`). Lock ordering is correct: `dgram_listen(TONE_SOCKET)` (`246`) runs after acquiring `R.lock` (`236`), and `close(tone); dgram_unlink(TONE_SOCKET);` (`263`) runs before `run()` returns and before `hud_stop()` closes `R.lock` (`287,291`). Stale socket after `SIGKILL` is replaced by `dgram_listen()` (`beep.h:84`). See MINOR 1–3 for `poll()` error and datagram-drain edge cases.

4. **`adjust.c`:**
   - Saves atomically via `tgc_write_atomic()` at 1.5 s and on close; idle closes at 30 s (`IDLE_MS = 30000`). Popup race with quick bar matches `finder.c` (retries every 100 ms for 2 s while `quickbar` closes). See MINOR 4–6 and notes above.

5. **File parsing, ranges, `tone_pack` (`tone.h`):**
   - Verified `""`, `NULL`, CRLF, missing trailing newline, out-of-range camera/values, short lines, worst-case `tone_print()` length (`65` bytes) and exact buffer boundaries (`len` -> `-1`, `len+1` -> `len`, `0`/`1` -> `-1`), and `tone_pack`/`tone_unpack` across `-128..127`. See MINOR 7 (`sscanf("%d")` overflow UB / trailing junk).

6. **Quick bar (`quickbar.c`, `mod.json`):**
   - `TILES = 7`, `BAR_W = 7*210 + 6*14 + 34 + 2*18 = 1624` (`BAR_X = 148..1772`, `BAR_H = 168`, `BAR_Y = 876`). Separator `sep = 1296` sits at the exact midpoint between `T_CHANNEL` (1272) and `T_FREQ` (1320).
   - Focus starts at `T_BAND (3)` and moves across `T_SEARCH (0) .. T_CHANNEL (4)`; `T_FREQ (5)` and `T_SIGNAL (6)` are unreachable. `failed` starts at `-1` and is only set to `T_FIND (1)` or `T_PICTURE (2)`, cleared on any key.
   - `ADJUST_ENTRY = "analog.3"` matches `mod.json` `menu[3]` (`"run": "adjust"`, `"kind": "hidden"`); `analog.0..2` match `quickkey.c`, `quickbar.c`, `stock_ui.c`.

7. **Texts & host render:**
   - `host/web/src/routes/+page.svelte`, `host/web/src/routes/about/+page.svelte`, and `host/web/lang/en.json`: 0 stale keys, 0 missing Thai lines, 0 indent/tag/expression mismatches, 0 leftover Thai in English lines. Thai and English match in meaning; `0.3.9-b2` clearly says not tried on real goggles; `0.3.9-b1` matches the Owner's 2026-12-22 bench report (worked on the bench, not flown).
   - `device/lib/ui/lang/th.txt` and `device/lib/ui/lang_th.h`: all 12 new strings match exactly; `LANG_TH` (256 entries) is strictly sorted in UTF-8 byte (`strcmp`) order with no duplicates.
   - `adjust_bar_host_render.png`: visually inspected—English and Thai bars render cleanly with no clipping or overlap; middle-dot hint separators and warning notes render correctly in both languages.

8. **Licenses, version, test-page build:**
   - All 11 touched/new C/H files carry `SPDX-License-Identifier: AGPL-3.0-or-later`.
   - `mods/analog/mod.json` `"version"` (`"0.3.9-b2"`) equals `TZ_FORK_VERSION` (`device/lib/ui/draw.c:700`).
   - `mod.json` `build.bins.adjust` (`src: ["adjust.c"], use: ["ui"]`) and `en.json` are valid JSON with matching keys; nothing spotted would break a test-page build.

---

## Executed vs NOT RUN

**Executed (scratch folder outside repo, GCC 16.2.0 `x86_64`):**
- `mods/analog/test/tone_test.c` (`-O2 -Wall -Wextra -Werror -Wno-unused-function -std=gnu11`): **PASS** (`tone: ok`).
- `mods/analog/test/tone_test.c` (`-O3 -Wall -Wextra -Wno-unused-function -std=gnu11`): **PASS** (`tone: ok`).
- `mods/analog/test/picture_test.c` (`-O2 -Wall -Wextra -Werror -Wno-unused-function -std=gnu11`): **PASS** (old checksums unchanged; `1440x1080: 15.03 ms`, `1920x1080: 17.19 ms`, `1280x960: 4.99 ms` on PC).
- Custom scratch `extra_test.c` (`-O2`): **PASS** (all 9,261 `(b,c,col)` triples × 256 byte values, intermediate overflow checks, `osd_white > osd_black > 0`, `tone_pack`/`tone_unpack` for `-128..127`, `tone_print` exact boundaries, hostile `tone_parse` cases, `field_calm`+`field_tone` invariance across per-chunk `g_calm` toggle + NTSC→PAL→NTSC + held lines + clicks).
- Reverted `spark_line` test (`f->c[c][l - 1][cx]` in scratch copy): **FAIL** as expected (18 failures, exit 1).
- Syntax/warning checks on `tone.h`, `adjust_draw.h`, and `picture.c` (`-Wpedantic -Wconversion -Wsign-conversion -Wshift-sign-overflow`): clean on all new code.
- Python verification of `lang_th.h` sort order, `th.txt`↔`lang_th.h` parity, `en.json` overlay parity/tags/expressions/indent, `menu_entries` indices, `mod.json` vs `TZ_FORK_VERSION`, and SPDX headers: **PASS**.
- Visual inspection of `adjust_bar_host_render.png`: **PASS**.

**NOT RUN:**
- `mods/analog/test/hud_test.c` (requires Linux sockets/eventfd; no Linux environment here).
- UBSan run (`w64devkit` lacks `libubsan`: linker error `cannot find -lubsan`).
- aarch64 clang / Android NDK build, NEON code paths in `picture.c`, and verification of the README's ~13-instruction luma estimate (no clang / aarch64 cross-compiler here).
- `tsc`, `pnpm test` (including `finder.test.ts`, `menu_entries.test.ts`, `lang-overlay.test.ts`), and web test-page build.
- Host render / visual inspection of the 7-tile quick bar (`adjust_bar_host_render.png` shows only the adjuster bar).
- Hardware testing on DJI Goggles 3 and measurement of `field_tone` runtime / latency.

---

## Conditions for promoting beyond TEST page

1. Run `hud_test.c` on Linux CI (including socket delivery, invalid datagrams, stop latency, and `rmdir(analog_dir)`).
2. Verify `adjust.c`, `quickbar.c` (7 tiles, EN & TH), persistence across power-off, OSD stability, and `field_tone` latency/CPU time on real goggles on the bench before flying or promoting out of test status.
3. Address MINOR 1–7 (especially `hud.c:210,213-214`, `adjust.c:75-78`, and `adjust.c` viewer-restart sync) in a follow-up round.

CONDITIONAL PASS
