# Antigravity Review — Phase 17 Round 2 (Tangzlol-FPV Mod 0.3.9-b1)

- **Commit reviewed:** `23478f0a` (fixes on `9adcd948`; base `924b47df`), read-only inspection of `C:\Users\thani\tzmod-review\p17r2-ag\repo`, `changes_9adcd948_to_23478f0a.diff`, and `changes_all.diff`
- **Scope:** Verification of all Round 1 fixes (#1–#12), regression check on new code, Thai/English site parity (`en.json`) and truthfulness of claims, readiness for a **test page only**

---

## Summary of Findings

- **BLOCKER:** 0
- **MAJOR:** 0
- **MINOR:** 3 (small wording/test-cleanup items; none affect runtime safety or block a test page)
- **NOTE:** 3

All substantive Round 1 bugs — including MAJOR #1 (`FINDER_NO_DB` when no radio frame has arrived yet), #3 (`found` flag for `>= 0 dB`), #4 (`FIND_PAST 13` for 2.4 s), #5 (`finder_side` tie handling), #6 (channel offset after `dB`), #10 (`mod.json` wording), and #11 (2 s retry cap + `dgram_unlink` on thread failure) — are properly fixed with no regressions introduced. `finder_test.c` builds cleanly under `-O1 -Wall -Wextra -Werror -std=gnu11` (GCC 16.2.0) and passes, along with `gen_lang.py --check`, `fork_version.test.ts`, `menu_entries.test.ts`, and `lang-overlay.test.ts`. Exact `.tgf` font-atlas measurements confirm no overlap in either English or Thai.

---

## Round 1 Fix Verification

| # | Round 1 item | Status | Verification |
|---|---|---|---|
| 1 | **[MAJOR]** `g_heard == 0` sends `0 dB` to finder | **FIXED** | `mods/analog/view/view.c:808` always sets at least one bit in `ants` when `g_heard != 0`, so `in->ants != 0` accurately distinguishes "frame received" from "no frame yet". `mods/analog/view/hud.c:112-119` emits `FINDER_NO_DB`, `lines = 0`, `four = 0`, and `ant[0..3] = FINDER_NO_DB` when `!in->ants` (and uses `out->four` on line 119). `mods/analog/finder.h:50-51` updates `f->last` (channel) and calls `finder_gap(f)` on `s->db <= FINDER_NO_DB`, preserving `f->found`/`f->best`, silencing `finder_pace()`/`finder_trend()`/`finder_sides()`, while `mods/analog/finder.c:53-56` still refreshes `heard_at`/`live` so the alarm stays muted and the card shows `-- dB` · `Nothing heard yet` (`mods/analog/finder_draw.h:42-43`). Confirmed by `finder_test.c` and our scratch probe. |
| 2 | `beeper.h` missing SPDX header | **FIXED** | `mods/analog/beeper.h:1` now has `// SPDX-License-Identifier: AGPL-3.0-or-later`. |
| 3 | `f->best == 0` sentinel fails at `>= 0 dB` | **FIXED** | `mods/analog/finder.h:39,59` adds `f->found`; `mods/analog/finder.c:51` clears `f.found = 0` on `LEFT`; `mods/analog/finder_draw.h:64` checks `f->found`; `mods/analog/finder.c:71-72` logs `"nothing heard"` when `!f.found`. Verified at `0 dB` and `+8 dB` in `finder_test.c`. |
| 4 | `finder_trend()` compared 2.2 s instead of 2.4 s | **FIXED** | `FIND_PAST` raised to `13` (`mods/analog/finder.h:37`). Sample 12 minus sample 0 is exactly 12 intervals (2.4 s at 5 Hz); verified by scratch probe (`n=13`, `past[0]` compared against sample 12; `n=12` still returns `0`). |
| 5 | `finder_side` highlighted Left on ties / all `FINDER_NO_DB` | **FIXED** | `mods/analog/finder.h:100-104` requires strict dominance over both other sides, else returns `-1`; `mods/analog/finder_draw.h:74` uses it. Tested for ties, all-`FINDER_NO_DB`, and one active side in `finder_test.c` and scratch probe. |
| 6 | Possible crowding at `-100 dB` vs channel (`FD_X + 200`) | **FIXED** | `mods/analog/finder_draw.h:45,49` places the channel at `max(end + 20, FD_X + 200)`. Exact glyph advance sums from `device/lib/ui/font/{title,small,strong}.tgf`: `"-100"` (110 px) + `"dB"` gives `end = 181`, `ch_x = 201`, `"R6"`/`"B8"` end at `244` (56 px clear of `FD_BAR_X = 300`); widest `"-127"` gives `end = 171`, `ch_x = 200`, `"O8"` ends at `247` (53 px clear). |
| 7 | `flight_report()` 640-byte line if `TZ_NO_HEADBAND=0` | **NOT CHANGED** | Acceptable for `0.3.9-b1` (`mods/analog/mod.json:98` sets `-DTZ_NO_HEADBAND=1`). |
| 8 | Web notes omit Sounds mod volume/Off effect | **PARTIAL** | See **MINOR #1** below. |
| 9 | `README.md` overstates testing & omits `bad` before `lost` | **PARTIAL** | `bad` before `lost` fixed (`mods/analog/README.md:427-428`). Testing status phrasing still slightly understates which Linux test has not run — see **MINOR #2** below. |
| 10 | Naming drift (`mod.json` `"Find"`) | **FIXED** | `mods/analog/mod.json:37` updated to `"the quick bar's Lost drone"`. |
| 11 | `beeper.c` flood spin, `finder.c` 22 s retry, missing `dgram_unlink` | **FIXED / DEFERRED** | `mods/analog/finder.c:31-34` caps retry start time to `tgc_mono_ms() - from < 2000` (worst case ~2.1 s if a second 1 s ack timeout begins just under 2.0 s); `mods/analog/beeper.c:67` calls `dgram_unlink(BEEP_SOCKET)` on `pthread_create` failure. Invalid-datagram flood spin unchanged (requires local root process in `/data/tinkerglass/run/analog/`). |
| 12 | Stale comment in `finder_test.c` & thread cleanup in `beeper_test.c` | **PARTIAL** | Comment fixed (`mods/analog/test/finder_test.c:2`). `beeper_test.c:80` closes `out` only — see **MINOR #3** below. |

---

## Detailed Findings

### MINOR

1. **[MINOR] Sounds mod note omits the `"Apply to all sounds"` condition**
   - **Where:** `host/web/src/routes/+page.svelte:95`, `host/web/src/routes/about/+page.svelte:39`, `host/web/lang/en.json:911,993` (and pre-existing `mods/analog/mod.json:191`, `host/web/src/lib/mod-th.ts:53`)
   - **What:** The new Thai/EN release notes say `"ถ้าใช้ mod Sounds ความดังและการปิดเสียงของมันมีผลกับเสียงเตือนและโหมดหาโดรนด้วย"` / `"With the Sounds mod on, its volume and Off apply to the alarm and the finder too."` In `mods/sounds/sounds.c:98-99` and `mods/sounds/mod.json:41`, Sounds mod's volume and Off only scale/mute external buzzer notes when `"Apply to all sounds"` (`all`, default `true`) is enabled. `mods/analog/README.md:442-443` already qualifies this accurately (`"where it is on for all sounds"`). A tester who turned `"Apply to all sounds"` off will hear full-volume alarm/finder beeps despite Sounds being Off or at low volume.
   - **Fix:** Append the qualifier (e.g., `เมื่อเปิด "ใช้กับทุกเสียง"` / `when "Apply to all sounds" is on`) to `+page.svelte:95`, `about/+page.svelte:39`, and `en.json:911,993` (and optionally `mod.json:191` / `mod-th.ts:53`).

2. **[MINOR] `mods/analog/README.md` mentions only "the sockets' test" as unrun on Linux**
   - **Where:** `mods/analog/README.md:415`
   - **What:** `"Their logic is host-tested; the sockets' test needs Linux and has not run yet."` In addition to `beeper_test.c`, `mods/analog/test/hud_test.c` (which exercises `hud_finder()` and the new `!in->ants` fix) is also Linux-only and has not run.
   - **Fix:** Change `"the sockets' test needs Linux"` to `"the Linux tests (beeper_test.c and hud_test.c) have not run yet"` (or run both on Linux).

3. **[MINOR] `beeper_test.c` still leaves `worker` blocked in `poll()` on `fd` at exit**
   - **Where:** `mods/analog/test/beeper_test.c:49,80-93`
   - **What:** Adding `close(out);` at line 80 closes only the sender socket; thread `th` (`worker`) stays blocked in `poll(&p, 1, -1)` on `fd` and is neither stopped nor joined when `main()` returns (and `dgram_unlink`/`rmdir` runs while `worker` is still alive). Harmless at process exit, though leak/thread sanitizers would flag it.
   - **Fix:** Optional: cancel or signal `worker` and `pthread_join(th, NULL)` before returning (or leave as-is since it exits immediately after).

---

### NOTE

4. **[NOTE] `signal_db(1, GAIN_MAX8)` can be `<= FINDER_NO_DB` (`-128`)**
   - **Where:** `mods/analog/view/view.c:570-572`, `mods/analog/view/gain.h:28`, `mods/analog/finder.h:51`
   - **What:** With 8-bit samples (`GAIN_MAX8 = 35`), `signal_db(1, 35) = -131`, which is `<= FINDER_NO_DB` (`-128`). If ever reached, `finder_look()` would treat it as a gap (`finder_gap`, showing `-- dB` and silencing beeps). Practically unreachable (measured noise floor is `-83` to `-92` dB), and hiding `-131 dB` is harmless.

5. **[NOTE] `hud_test.c` `!in->ants` case could also seed non-zero `sync`/`four`/`power`**
   - **Where:** `mods/analog/test/hud_test.c:120-122`
   - **What:** `hud_in_t none = { .channel = "R6" };` passes zero-initialized `sync`, `four`, and `power`, so it does not directly prove the guards against stale non-zero values when `ants == 0` (the code in `mods/analog/view/hud.c:112-119` does guard all three properly).

6. **[NOTE] Quick bar and finder card pixel-width checks (EN + TH)**
   - Measured directly from `device/lib/ui/font/{title,small,strong}.tgf`:
     - Quick bar (`TILE_W = 210`): `"LOST DRONE"` 157 px, `"โดรนตก"` 75 px, `"Find"` 68 px, `"ตามหา"` 84 px, `"Failed"` 98 px, `"ล้มเหลว"` 99 px.
     - Finder top bar row (`FD_BAR_W = 600`): widest EN pair `"A signal without a picture"` (288) + `"Weaker"` (86) = 374 px (226 px gap); widest TH pair `"มีสัญญาณแต่ไม่มีภาพ"` (201) + `"อ่อนลง"` (65) = 266 px (334 px gap).
     - Finder bottom row (`FD_W = 1240`, margins 60 px): EN 490 + 490 + 60 = 1040 px (200 px gap); TH 340 + 434 + 60 = 834 px (406 px gap; `BACK  close` → `BACK  ปิด`).
   - Note: `mods/analog/finder_draw.h:86` splits cleanly on `" · "` in `device/lib/ui/draw.c:181,186` (`tr()` keeps the surrounding spaces/dots).
   - Note: `mods/analog/mod.json:265` (`"Find my drone"`) and `mods/analog/mod.json` menu entry 2 are untranslated in `mod-th.ts` (hidden entry, consistent with Round 1).

---

## Check 2: Thai/English Parity (`en.json`) & Accuracy of Texts

- `host/web/src/routes/+page.svelte`, `host/web/src/routes/about/+page.svelte`, and `host/web/src/lib/mod-th.ts`: **0 Thai lines missing from `en.json`**, **0 stale entries**, **0 code-token mismatches** (`lang-overlay.test.ts` 3/3 pass; custom Python line-by-line check across all 48 `en.json` sections found 0 stale keys and confirmed `+page.svelte` and `about/+page.svelte` 0.3.9-b1 bullets match verbatim in both Thai and English).
- Claims check: All site texts, `README.md`, and `docs/safety.md` clearly state this has not been tried on real goggles and make no unverified range, loudness, or reliability claims. Only MINOR #1 (missing `"Apply to all sounds"` qualifier) and MINOR #2 (`README.md:415` omitting `hud_test.c`) slightly overstate/simplify details.

---

## Check 3: Test-Page Readiness

Nothing in `23478f0a` speaks against building a **test page** from this commit. There are no BLOCKER or MAJOR issues, no regressions in Round 2, and testers are explicitly told this is an untested-on-goggles build. Fix MINOR #1 and #2 before or in the next update (and run the Linux C tests `beeper_test.c` and `hud_test.c` when a Linux host is available).

---

## Checks Run vs NOT RUN

### Run (read-only on repo; builds in conversation scratch folder)
- `git status --short` (clean), `git log -n 3 --oneline`, `git diff --stat 9adcd948..23478f0a` (16 files, +247 / -34), `git diff --stat 924b47df..23478f0a` (31 files, +1277 / -18)
- `cc -O1 -Wall -Wextra -Werror -std=gnu11 -o <scratch>/finder_test.exe mods/analog/test/finder_test.c -lm` + run (GCC 16.2.0) — **`finder: ok`, exit 0**
- Custom edge-case C probe (`<scratch>/probe.c` against `mods/analog/finder.h`, `-O1 -Wall -Wextra -Werror -std=gnu11 -lm`) — **`probe: ok`, exit 0** (exact `FIND_PAST = 13` 2.4 s window, `LEFT` reset at `0 dB`, `FINDER_NO_DB` gap behavior, `finder_side` ties/`FINDER_NO_DB`, `signal_db(1, 35) = -131`)
- `python device/lib/ui/lang/gen_lang.py --check` — **exit 0**
- `node --test device/lib/ui/test/fork_version.test.ts mods/analog/test/menu_entries.test.ts host/web/test/lang-overlay.test.ts` — **7/7 pass, exit 0**
- Python checks: `en.json` line-by-line scan across all 48 sections (0 missing, 0 stale), `+page.svelte` vs `about/+page.svelte` 0.3.9-b1 verbatim parity (TH + EN), `mod.json` vs `mod-th.ts`, exact `.tgf` glyph advance widths for EN and TH in finder card and quick bar

### NOT RUN
- `mods/analog/test/beeper_test.c` (Linux-only; no Linux environment here)
- `mods/analog/test/hud_test.c` (Linux-only; no Linux environment here)
- `tsc --noEmit`, full `pnpm test` suite, SvelteKit/Vite TH & EN web builds, NDK device build
- Host visual re-render of `finder_draw.h` (`-100 dB` and 6-tile quick bar in EN/TH)
- All on-goggles / bench / flight testing

---

PASS
