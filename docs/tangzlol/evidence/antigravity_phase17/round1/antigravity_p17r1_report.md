# Antigravity Review — Phase 17 Round 1 (Tangzlol-FPV Mod 0.3.9-b1)

- **Commit reviewed:** `9adcd948` (base `924b47df`), read-only inspection of `C:\Users\thani\tzmod-review\p17r1-ag\repo` and `changes_924b47df_to_9adcd948.diff`
- **Scope:** Signal alarm, lost-drone finder, UI buzzer player, quick bar (6 tiles), texts/translations, build/version metadata (test page only)
- **Visual artifact inspected:** `finder_card_host_render.png` (finder card only, EN + TH; quick bar not shown)

---

## Summary of Findings

- **BLOCKER:** 0
- **MAJOR:** 1
- **MINOR:** 11
- **NOTE:** 8

The UI process (`dji_glasses`) integration is safe, real-time viewer threads are untouched, `flight_report()` arguments match and fit in 640 bytes with `TZ_NO_HEADBAND=1`, and the checked tests pass (`gen_lang.py --check`, `fork_version.test.ts`, `menu_entries.test.ts`, `lang-overlay.test.ts`). There is **1 MAJOR** bug in the viewer→finder path when no radio frame has arrived yet (`g_heard == 0` sends `0 dB`, making the finder beep at max rate and poisoning `Strongest`), plus several MINOR fixes worth landing before putting this on the test page.

---

## Detailed Findings

### MAJOR

1. **[MAJOR] `g_heard == 0` sends `0 dB` to the finder, triggering max-rate false beeps and poisoning `f->best`**
   - **Where:** `mods/analog/view/view.c:907`, `mods/analog/view/hud.c:111-112, 127-130`, `mods/analog/finder.h:50-60`
   - **What:** Before the first radio frame arrives (up to ~2 s during viewer start/restart in `view.c:1263-1264`, or while `radio_start` fails), `g_heard` is `0`, so `hud_sample()` sets `in->signal_db = 0`. `hud_finder()` copies `0` directly into `s.db` and `hud_sounds()` sends it to `finder.sock`. `finder_look()` accepts `0 dB` as a strong `FIND_CARRIER` (`0 >= -76`), so the finder:
     - Displays `0 dB · A signal without a picture` with a full amber bar;
     - Beeps at maximum pace (`130 ms`, ~7.7 Hz);
     - Poisons the EMA: even on an empty `-88 dB` channel, subsequent samples decay `-35.2 -> -56.3 -> -69.0 -> -76.6 -> -81.2 dB` (5 samples / ~1.0 s before dropping below `FIND_CARRIER_OFF = -79`);
     - Latches `f->best` around `-35 dB` until the user manually presses `LEFT`.
   - **Fix:** Pass validity explicitly (e.g. when `!in->ants`, set `out->db = FINDER_NO_DB`, `out->lines = 0`, `out->four = 0`). In `finder_look()`, if `s->db <= FINDER_NO_DB`, update `f->last` only (or leave `heard = FIND_NOTHING`, `known = 0` without touching `db`, `past`, or `best`) while `finder.c` still refreshes `heard_at`/`live` so the alarm stays muted and the card shows `-- dB · Nothing heard yet` instead of timing out to `"Analog is not running"`. Add a test case for `!in->ants` in `hud_test.c` and `s.db == FINDER_NO_DB` in `finder_test.c`.

---

### MINOR

2. **[MINOR] `beeper.h` is missing its SPDX license header**
   - **Where:** `mods/analog/beeper.h:1-10`
   - **What:** All other 8 new C/H files include `SPDX-License-Identifier: AGPL-3.0-or-later`; `beeper.h` omits it.
   - **Fix:** Add `/* SPDX-License-Identifier: AGPL-3.0-or-later */` at line 1.

3. **[MINOR] `f->best == 0` is used as "none yet" even though `signal_db` can be `>= 0`**
   - **Where:** `mods/analog/finder.h:59`, `mods/analog/finder_draw.h:64`, `mods/analog/finder.c:73`
   - **What:** `GAIN_MIN` is `-40` (`mods/analog/view/gain.h:26`), so `signal_db(2047, -30) == 0` and `signal_db(2047, -40) == +10` (`view.c:570-572`). The comment `"a level is always below"` is false at very close range: at exact `0 dB`, `f->best` stays hidden as "none yet". Also, if the user closes the finder before hearing anything, `finder.c:73` logs `"finder: closed, the strongest was 0 dB"`.
   - **Fix:** Add `int has_best;` to `finder_t` (cleared in `finder.c:53` on `LEFT`, checked in `finder_draw.h:64` and `finder.c:73` to log `"none"` when unset), or initialize `best` to a sentinel below `FINDER_NO_DB` (e.g. `-1000.0f`).

4. **[MINOR] `finder_trend()` compares against 2.2 s ago, not 2.4 s**
   - **Where:** `mods/analog/finder.h:37, 62`, `mods/analog/README.md:430`
   - **What:** With `FIND_PAST = 12` at 5 Hz, after storing the newest sample at `past[n++ % 12]`, `past[n % 12]` is 11 intervals earlier (`11 * 0.2 s = 2.2 s`), not 12 intervals (`2.4 s`).
   - **Fix:** Set `FIND_PAST` to `13` (if 2.4 s is intended) or change the comments and README to `2.2 s`.

5. **[MINOR] Headset-side highlight picks `"Left"` on ties or when all sides are `FINDER_NO_DB`**
   - **Where:** `mods/analog/finder_draw.h:75`
   - **What:** `for (int i = 0; sides && i < 3; i++) if (top < 0 || side[i] > side[top]) top = i;` always highlights `Left` (`i == 0`) when all three sides are equal or all three are `FINDER_NO_DB` (`-128`).
   - **Fix:** Ignore sides `<= FINDER_NO_DB`, and only highlight when one side is strictly greater than the other two (or track `tie` and clear `top = -1`).

6. **[MINOR] Possible crowding between `-100 dB` and the channel label (`FD_X + 200`)**
   - **Where:** `mods/analog/finder_draw.h:44-49`
   - **What:** In `finder_card_host_render.png`, `"-90"` + `" dB"` leaves ~25 px before `"R6"` at `FD_X + 200`. A 3-digit negative value (e.g. `-100 dB`, reachable with `FIND_PICTURE` or `FIND_NOTHING`) could crowd or touch the channel name. (**NOT RUN** in the host renderer.)
   - **Fix:** Place the channel at `FD_X + 30 + w + 10 + db_w + 18` or shift `FD_X + 200` slightly right (and check `FD_BAR_X = FD_X + 300`).

7. **[MINOR] `flight_report()` 640-byte buffer would silently truncate if `TZ_NO_HEADBAND=0` is re-enabled**
   - **Where:** `mods/analog/view/view.c:950, 1039-1059`, `mods/analog/view/later.h:24`
   - **What:** All 23 format specifiers in `flight_report()` and 3 `%u` specifiers in `alarms` match their argument types and order. With `TZ_NO_HEADBAND=1` (current `mod.json:98`), realistic worst-case line length with `alarms` (`+32..59` bytes, fits in `alarms[64]`) is ~590 bytes (extreme `UINT_MAX` ~631 bytes) — fits in `640` bytes, and `vsnprintf(line + n, sizeof line - n - 1, ...)` keeps `\n\0` intact. If `TZ_NO_HEADBAND` is ever turned off, realistic worst case reaches ~676 bytes and truncates the tail (`set`/`late`) at 638 bytes. (Pre-existing sizing, widened by `+32..59` bytes.)
   - **Fix:** No urgency for `0.3.9-b1`; if headband logging returns, raise `later.h`'s `text` and `view.c`'s `line` together via a shared macro (e.g. `768`).

8. **[MINOR] Website release notes omit that Sounds mod's volume and Off affect the alarm and finder**
   - **Where:** `host/web/src/routes/+page.svelte:95`, `host/web/src/routes/about/+page.svelte:39` (and `host/web/lang/en.json` lines 912, 994)
   - **What:** `mod.json:191`, `mod-th.ts:53`, and `README.md:441-442` state that the Sounds mod's volume and Off apply when `Apply to all sounds` is on (default: on, volume `50%`), whereas the `+page.svelte` and `about/+page.svelte` notes do not. A tester with Sounds muted will hear neither alarm nor finder and may assume `0.3.9-b1` is broken; at default `50%` volume, `Soft` (`duty=12`) scales down to `duty=6` (quieter than DJI's stock click `duty=8`), `Loud` (`35`) to `15`, and finder (`25`) to `12`.
   - **Fix:** Add one short clause to `+page.svelte`, `about/+page.svelte`, and their `en.json` entries noting that Sounds mod's volume/Off apply (when "Apply to all sounds" is on).

9. **[MINOR] `README.md` overstates testing status and omits `ALARM_BAD` before `ALARM_LOST` on VTX power-off**
   - **Where:** `mods/analog/README.md:415, 427`
   - **What:**
     - Line 415 says `"Host-tested only: neither has been tried on the goggles."` — only the pure-logic headers (`alarm.h`, `finder.h`, `beep.h` non-socket half) run on Windows; `beeper_test.c` and `hud_test.c` (Linux) have **not been run**, and `finder.c` has no runtime test. (`docs/safety.md:206` phrases this accurately as `"logic host-tested"`.)
     - Line 427 says `"Switching a transmitter off sounds like a lost picture."` — actually `hud_lines` rolls over 1 s while `video_next()` waits 2 s (`video.h:79`), so switching a VTX off sounds **`bad` (three quick high beeps)** around ~1 s first, then **`lost` (two long low beeps)** around ~2 s for 5 s.
   - **Fix:** Change line 415 to `"Logic host-tested only; socket/UI paths and goggles untested"` (or run Linux tests first), and mention the brief `bad` pattern before `lost` on line 427.

10. **[MINOR] Naming drift for the finder entry across UI, manifest, and docs**
    - **Where:** `mods/analog/quickbar.c:329` (`"LOST DRONE"` / `"Find"`), `device/lib/ui/lang/th.txt:615-619` (`"โดรนตก"` / `"ตามหา"`), `mods/analog/README.md:329, 429` (`"Lost drone"`), `mods/analog/mod.json:37` (`"the quick bar's Find"`), `mods/analog/mod.json:265` & `finder_draw.h:41` (`"Find my drone"` / `"FIND MY DRONE"` -> `"หาโดรนตก"`), `host/web/src/routes/+page.svelte:96` (`"โดรนตก"`).
    - **What:** Harmless functionally, but `"the quick bar's Find"` in `mod.json:37` refers to the value text while docs/web refer to the caption (`"Lost drone"` / `"โดรนตก"`).
    - **Fix:** Pick one phrasing (e.g. `"Lost drone"` / `"โดรนตก"`) in `mod.json:37` to match README and web.

11. **[MINOR] `beeper.c` worker thread spins without sleeping on a continuous invalid-datagram flood; `finder.c` retry loop can stall ~22 s if `core.display` fails to ack**
    - **Where:** `mods/analog/beeper.c:41-47`, `mods/analog/finder.c:32-36`
    - **What:**
      - If a local process continuously writes invalid datagrams to `beep.sock`, `poll()` returns `POLLIN`, `dgram_newest()` drains up to 64 and returns `0` or fails `beep_ok()`, and the loop immediately re-polls at 100% of one thread (local socket under `/data/tinkerglass/run/analog/`, so low risk). Also `dgram_newest()` drops an earlier valid packet in the same batch if a later packet of the same byte length is corrupt.
      - In `finder.c:32-36`, if `tg_ui_open_popup_at` fails because `core.display` did not ack (`ui.c:756`, 1 s per attempt) rather than lock contention, 20 retries take ~22 s before exiting (standalone app, does not block UI or viewer).
      - Also `beeper.c:67` does not call `dgram_unlink(BEEP_SOCKET)` on `pthread_create` failure (harmless: next `dgram_listen` replaces it and senders see `ECONNREFUSED`).
    - **Fix:** Optional: in `beeper.c`, skip retrying in `finder.c` when popup ack timed out (or cap total retry wall time to 2 s); in `beeper.c`, unlink on `pthread_create` failure.

12. **[MINOR] Stale comment in `finder_test.c` and missing thread cleanup in `beeper_test.c`**
    - **Where:** `mods/analog/test/finder_test.c:3`, `mods/analog/test/beeper_test.c:50, 89-93`
    - **What:**
      - `finder_test.c:3` says `"With a file's name: the finder's card and the quick bar's tile text drawn by draw.c for the host, as PPM."` but `main(void)` accepts no arguments and draws no PPM.
      - `beeper_test.c` exits `main()` without closing `fd`/`out` or joining `worker` (harmless at process exit, though could trip ASan/TSan/leak checkers).
    - **Fix:** Update the comment in `finder_test.c:3`; close `fd` and join/cancel or exit cleanly in `beeper_test.c` if desired.

---

### NOTE

13. **[NOTE] `dji_glasses` safety & fd hygiene (`beeper.c`, `beep.h`, `aircraft_switch.c`)** — Checked: `dgram_open()` passes `SOCK_CLOEXEC | SOCK_NONBLOCK` (`beep.h:66`), so neither `beep.sock` nor sender fds leak to children (`menu.c` double-fork/exec). `dgram_send()` uses `MSG_DONTWAIT | MSG_NOSIGNAL` (`beep.h:73`) and resolves by pathname on every send, so UI restarts, dead sockets, and full queues (`EAGAIN`/`ECONNREFUSED`) never block or kill senders. `beep_ok()` bounds `len == 32`, `magic == 0x50454231` (`"1BEP"`), `1 <= n <= 6`, `duty <= 50`, `1500 <= hz <= 5000` (when `duty != 0`), `1 <= ms <= 255`, and total `ms <= 1000`. `g_instance()` NULL is guarded. `g_play_back` holds DJI's buzzer mutex per note only (max 180 ms legitimate, 255 ms crafted), releasing it during `usleep()` rests (`usleep <= 255 ms`). `beeper_start()` checks missing `dlsym` symbols and returns safely. It only runs in `dji_glasses` (from `aircraft_switch.c:363` inside `if (install(&s))`), so if `install()` fails on another mod layout/firmware, `beeper_start()` is skipped safely. `run/analog` is ensured by `tgd` (`tree.c:101, 112`, `TG_TREE_MOD_DIRS`). `*(void **)&g_instance = dlsym(...)` matches `aircraft_switch.c:319` (minor strict-aliasing style note).

14. **[NOTE] Viewer threads, data races, and 0.9 s exit (`view/hud.c`, `view/view.c`)** — Checked: `hud_sounds()` runs only in `hud.c`'s `SCHED_OTHER`, `nice +10` thread (`hud.c:203-205`). All shared inputs in `hud_sample()` (`g_heard`, `g_antnow[4]`, `g_video`, `g_kept`) and `g_alarms[ALARM_LEVELS]` use `__atomic_*` (`__ATOMIC_RELAXED`); `g_name` and `g_width` are written before `hud_start()`. Both `sendto()` calls are non-blocking, so `hud_stop()`'s `eventfd` wakes `wait_quit()` immediately, well within `service.c:38`'s 900 ms kill budget. No change to `hook/`, `view/load.c`, decoder, or pacing.

15. **[NOTE] Alarm logic nuances (`view/alarm.h`, `view/hud.c`)** — `hud_sounds()` reads `p->cvbs_ok` and `p->quality` consistently with `hud_params()`. Unarmed until 3 s (`15` looks) of good picture, so empty channels, channel-change restarts (`alarm_t` resets), and always-weak links are silent; `signal_alarm=Off` and open finder both call `alarm_reset()`, requiring 3 s of good picture to re-arm. Exact timings match README (`weak`: amber 1 s, repeat 10 s; `bad`: red 0.6 s, 1.6 s × 10 = 16 s then 5 s; `lost`: 4 beeps at 0.0, 1.6, 3.2, 4.8 s then reset at look 26 = 5.0 s). Nuances:
    - If `on_time` sits steadily in `[50%, 60%)` (`LINES_VIDEO = 50%` vs `quality = 1` below `60%`), `video` stays `1` and `ALARM_BAD` repeats every 5 s indefinitely (intentional for a torn live picture).
    - Because `hud_lines` is a 1 s rolling window, a single ~0.5 s sync wipeout can keep `in->sync <= 50%` for ~3 consecutive looks (0.6 s) and trigger `ALARM_BAD`.
    - `hud_params` applies `±5%` `settle()` hysteresis to `sync`, so near 80% or 60% small dips can stay green/amber until crossing by >5%.

16. **[NOTE] Finder antenna mapping and popup lock (`finder.h`, `finder.c`, `quickbar.c`)** — `finder_sides()` maps `ant[2]` (A2, Left), `max(ant[0], ant[1])` (R0/R1, Middle), `ant[3]` (A3, Right), matching `mods/analog/README.md:469` and `mods/analog/view/headband.h:18`. Second `finder` instance is rejected cleanly by `TG_FILE_POPUP_LOCK` (`LOCK_EX | LOCK_NB` in `ui.c:282`) before touching `FINDER_SOCKET`. `quickbar.c` releases the lock on exit after posting `analog.2`; `finder.c` retries up to 1.9 s. Pressing joystick up in the ~100 ms gap after `quickbar` exits and before `finder` opens can let `quickbar` retake the lock (harmless: `finder` exits `1`). `finder.c:74` unlinks `FINDER_SOCKET` cleanly on `BACK`/`EXIT`/`SIGTERM`; on crash, `dgram_send()` gets `ECONNREFUSED` and returns `0`, unmuting the alarm. `tg_ui_key_sounds(ui)` still sends normal UI click sounds on `OK`/`LEFT`/`BACK` even when finder beeps are muted via `OK`.

17. **[NOTE] Quick bar 6-tile geometry & indices (`quickbar.c`, `mod.json`)** — `TILES = 6`, `enum { T_SEARCH, T_FIND, T_BAND, T_CHANNEL, T_FREQ, T_SIGNAL }`. `LEFT`/`RIGHT` clamp to `T_SEARCH..T_CHANNEL` (0..3), initial focus stays `T_BAND` (2), `UP`/`DOWN` act only on `T_BAND`/`T_CHANNEL`, `OK` handles `T_SEARCH` (`search()`), `T_FIND` (`find()`), and `T_BAND`/`T_CHANNEL` (`tune()`). `BAR_W = 6*210 + 5*14 + 34 + 2*18 = 1400 px`, `BAR_X = 260..1660` (fits 1920 px with 260 px margins), `BAR_H = 168 px`, `BAR_Y = 876..1044`. `FINDER_ENTRY "analog.2"` matches `mod.json` menu entry 2 (`run: "finder"`, `kind: "hidden"`).

18. **[NOTE] Host render review (`finder_card_host_render.png`)** — All 8 rows (4 EN + 4 TH: not running, nothing heard, carrier with sound off, picture weaker with sound on) render cleanly with no clipping or overlap; Thai glyphs, tone marks, and labels match `device/lib/ui/lang/th.txt`. Note: the image does **not** include the 6-tile quick bar (`"LOST DRONE"` / `"Find"` / `"โดรนตก"` / `"ตามหา"`).

19. **[NOTE] Texts make no unverified claims** — `+page.svelte`, `about/+page.svelte`, `README.md`, and `docs/safety.md` clearly state this has not been tried on goggles or flown, and make no reception or range claims. `mod.json:37` capability string is untranslated in `mod-th.ts`, matching the existing pattern for all capabilities.

20. **[NOTE] Version & test-page build metadata** — `mods/analog/mod.json:6` (`"0.3.9-b1"`) equals `device/lib/ui/draw.c:700` (`TZ_FORK_VERSION "0.3.9-b1"`), and `"0.3.9-b1"` matches the SemVer regex in `host/core/src/gen/validators.js:4`. `sun_path` lengths are 38 bytes (`beep.sock`) and 40 bytes (`finder.sock`), well under 108 bytes. `beep_msg` size is 32 bytes. `en.json` matches every Thai source line verbatim with no stale entries.

---

## Checks Run vs NOT RUN

### Run (read-only, this review)
- `git status --short` / `git diff --stat 924b47df..9adcd948` (repo clean, 29 files, +1064 / -18)
- `python device/lib/ui/lang/gen_lang.py --check` — **exit 0**
- `node --test device/lib/ui/test/fork_version.test.ts mods/analog/test/menu_entries.test.ts` — **4/4 pass**
- `node --test host/web/test/lang-overlay.test.ts` — **3/3 pass**
- Python verification script: `en.json` exact source lines (0 missing), `signal_alarm` & UI strings in `mod-th.ts`/`th.txt`, `flight_report()` length estimates, quickbar/finder pixel geometry, `sounds` duty scaling math, `beep_msg` size/magic/`sun_path` lengths, `finder_pace` curve, EMA decay after `g_heard == 0`

### NOT RUN
- `mods/analog/test/finder_test.c` (no C compiler in PATH on this machine)
- `mods/analog/test/beeper_test.c` (Linux-only; no C compiler / Linux environment here)
- `mods/analog/test/hud_test.c` (Linux-only; no C compiler / Linux environment here)
- `tsc --noEmit`, Vite/SvelteKit Thai & English builds, NDK device build
- Host render of the 6-tile quick bar (`"LOST DRONE"` / `"Find"` / `"โดรนตก"` / `"ตามหา"`) and of `-100 dB` in `finder_draw.h`
- All on-goggles / flight testing (audio timing/loudness, `BuzzerManager::playBack` interaction with `sounds` mod, `finder` directionality, `alarm` false/missed alarm rates)

---

## Verdict

Fix **MAJOR #1** (`g_heard == 0` -> `0 dB` false finder beeps and poisoned `f->best`) and **MINOR #2** (`beeper.h` SPDX) and **#8** (note Sounds mod volume/Off effect in Thai/EN web notes) before publishing the test page; consider fixing #3–#5 and #9–#10 in the same pass, and run the Linux C tests (`beeper_test.c`, `hud_test.c`) plus `finder_test.c` on CI/host before hardware testing.

CONDITIONAL PASS
