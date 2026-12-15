# Code Review — Tangzlol-FPV Mod Analog, Phase 5, Round 4 (I/Q Recorder: Destination Rule)

- **Reviewer model:** Gemini 4 Neon (High)
- **Commit reviewed:** `260f464ee07316416ef5b8cc416e937a15731074` (`260f464`), reviewing `git diff 582c61f..260f464 -- mods/analog/view/view.c mods/analog/README.md`
- **Repository:** `C:\Users\thani\tzmod-review\p5r4\repo` (read-only; verified clean before and after review)
- **Scope verified:** `git diff --name-only 582c61f..260f464 -- mods/analog` touches only `mods/analog/view/view.c` (+17/-8) and `mods/analog/README.md` (+10/-7). Neither `mods/analog/view/iqrec.h`, `mods/analog/view/later.h`, `mods/analog/view/service.c`, `mods/analog/hook/`, nor `mods/analog/view/load.c` was changed.

---

## Findings

### [MAJOR] 1. Absent SD card: unmounted `/mnt/media_rw/sdcard0` on `tmpfs` bypasses the `st_dev` guard and can record into RAM

- **Where:** `mods/analog/view/view.c:820, 841-850, 870`
- **Detail:**
  - `rec_asked()` now defaults to `REC_CARD` (`"/mnt/media_rw/sdcard0"`) when `record_iq` omits a folder (`view.c:870`).
  - When no SD card is inserted, behavior depends on how Goggles 3's `vold` handles unmount (not yet verified on hardware):
    1. If `vold` removes `/mnt/media_rw/sdcard0`, `statvfs()` (`view.c:842`) fails with `ENOENT` and refuses cleanly.
    2. If `/mnt/media_rw/sdcard0` remains as an empty mountpoint directory under `/mnt/media_rw` (`tmpfs`) or `/` (`rootfs`), both `statvfs()` and `stat()` **succeed**, and its `st_dev` (`tmpfs`/`rootfs`) is **different** from `/data`'s `st_dev` (`b.st_dev`), so `a.st_dev == b.st_dev` (`view.c:849`) is **false** and the guard lets it pass.
  - On DJI Goggles 3 (460 MB total RAM, 75–84 MB `MemAvailable` before recording, `docs/tangzlol/evidence/phase5/README.md:33`):
    - A default Linux `tmpfs` sized at 50% of RAM reports ~230 MB free, which exceeds `REC_KEEP_FREE` (200 MB). `rec_begin()` will accept it and stream I/Q data **into RAM (`tmpfs`)** on top of the 32 MiB `IQREC_RING`, risking an OOM kill of `analog_view` or `dji_glasses` and leaving an orphaned file in RAM.
    - Even if `tmpfs` has <= 200 MB free, the log emits a misleading `"no room in /mnt/media_rw/sdcard0 (... MB free)"`; if on read-only `rootfs`, `iqrec_start()` allocates and page-touches 32 MiB before `open()` fails with `EROFS`.
- **Fix:** Check that `REC_CARD` is actually a mounted filesystem before recording to it — e.g., compare `stat(REC_CARD)`'s `st_dev` against `stat("/mnt/media_rw")`'s `st_dev` (they differ iff a filesystem is mounted on `sdcard0`), and/or reject `TMPFS_MAGIC`/`RAMFS_MAGIC` via `statfs(dir, &s)` (at least in service mode where `g_status != NULL`) with a clear `"SD card is not mounted"` message.

---

### [MINOR] 2. `stat(by, &b)` failure is misattributed to `dir` in the log message

- **Where:** `mods/analog/view/view.c:844-848`
- **Detail:**
  ```c
  if (stat(dir, &a) != 0 || stat(by, &b) != 0) { rec_say("%s: %s", dir, strerror(errno)); return; }
  ```
  Short-circuit `||` ensures `errno` comes from whichever `stat()` failed, so `errno` is right, but the message always formats `dir`. If `stat(dir, &a)` succeeds and `stat(by, &b)` fails (for example, manual `-s` with a directory prefix >= 300 bytes truncated by `by[300]`, or an unreadable/missing status directory), `rec_say()` blames `dir` with `by`'s `errno`.
- **Fix:** Split the check into two statements:
  ```c
  if (stat(dir, &a) != 0) { rec_say("%s: %s", dir, strerror(errno)); return; }
  if (stat(by, &b) != 0) { rec_say("%s: %s", by, strerror(errno)); return; }
  ```

---

### [MINOR] 3. `st_dev` misses FUSE/sdcardfs overlays over `/data` and other partitions on the same eMMC; README and refusal message overstate `"storage"`

- **Where:** `mods/analog/view/view.c:849`, `mods/analog/README.md:278-280`
- **Detail:**
  - `a.st_dev == b.st_dev` checks whether two paths share the same **mounted filesystem** (superblock), not the same **physical flash storage**:
    - **FUSE / sdcardfs overlays over `/data`:** On Android (cf. `/dev/fuse ... /storage/emulated` in `host/core/test/sysinfo.test.ts:25`, and `/sdcard` if routed through FUSE/sdcardfs to `/data/media`), `stat()` returns the FUSE mount's `st_dev`, which differs from `/data`'s `st_dev`. Writing there lands on `/data` anyway (plus FUSE overhead) and **bypasses the guard**.
    - **Other partitions on the same physical eMMC (`mmcblk0`):** `/blackbox`, `/cache`, and `/mnt/media_rw/emulated` (`mmcblk0p24` in `host/core/test/sysinfo.test.ts:17-23,54`) each have their own `st_dev`, so the guard allows them even though they share the same physical eMMC chip/queue as `/data`.
    - **Symlink at `-o <file>` target:** `stat(dir, &a)` follows symlinks on `dir` (so a symlink folder pointing directly into `/data` *is* caught), and bind mounts of `/data` share `st_dev` (also caught). However, for `-s <status> -o <file>` where `<file>` itself is a pre-existing symlink pointing onto `/data` while its parent `dir` is on another filesystem (impossible on FAT32/exFAT, possible on POSIX/ext4), `rec_begin()` only stats `dir`, and `iqrec_start()` calls `open()` without `O_NOFOLLOW`.
  - **README & message wording:**
    - `mods/analog/README.md:278` says `"nor any folder on the storage the status file is on"` — `"filesystem"` is accurate; `"storage"` overpromises against `/blackbox`, `/mnt/media_rw/emulated`, and `/storage/emulated`.
    - `mods/analog/view/view.c:849` logs `"%s is on the storage the status is written on: name the SD card"`, which is slightly awkward now that omitting the folder already defaults to the SD card (e.g., `"leave the folder out for the SD card, or name another"`).

---

### [NOTE] 4. Causal link in `view.c` comment stated as fact; longer SD-card recordings still carry an untested memory/writeback risk

- **Where:** `mods/analog/view/view.c:814-815`; `mods/analog/view/view.c:734-738`; `mods/analog/view/later.h:49-66`; `mods/analog/view/iqrec.h:98-130`
- **Detail:**
  - `docs/tangzlol/evidence/phase5/README.md:46` properly marks the `/data` stall mechanism as `INFERRED`, and `mods/analog/README.md:278-280` neutrally states the observed fact (`"the status was not written for 6 s"`). By contrast, `view.c:814-815` asserts the causal mechanism as proven (`"146 MB written into /data kept the status from being written for the 6 s"`).
  - Because `iqrec_writer()` (`iqrec.h:115`) uses plain buffered `write()` without `posix_fadvise(..., POSIX_FADV_DONTNEED)`, and Goggles 3 has only 460 MB RAM (75–84 MB `MemAvailable` minus the 32 MiB `IQREC_RING` = ~43–52 MB free), a **20–60 s recording (0.6–1.8 GB)** onto the SD card could still trigger global dirty-page throttling or page-cache reclaim stalls in `later_run()`. Only 1.4 s and 5.0 s SD recordings have been run so far (`mods/analog/README.md:288` honestly documents this as not tried yet).

---

## Detailed Check Against Prompt Questions

### 1. Correctness of `rec_begin()` / `rec_asked()`
- **Header & compilation cleanliness:** `#include <sys/stat.h>` added explicitly (`view.c:25`); `here[300]` cleanly removed from `rec_asked()`; `a.st_dev == b.st_dev` compares matching `dev_t`; no format-string or unused-variable hazards observed by inspection.
- **`beside_status(by, sizeof by, "")` (`view.c:741-744, 844-848`):**
  - Service path `/data/tinkerglass/data/analog/analog.status` yields `by = "/data/tinkerglass/data/analog/"` (30 bytes < `sizeof by` = 300).
  - Root path `/analog.status` yields `by = "/"`; relative path without slash `analog.status` yields `by = ""`, then line 847 sets `"."`. All three are valid `stat()` inputs on Linux/POSIX.
  - Trailing slash on `dir` (e.g., `echo 5 /mnt/media_rw/sdcard0/ > record_iq`) produces `path = "/mnt/media_rw/sdcard0//iq-..."`, `dir = "/mnt/media_rw/sdcard0/"`, valid for `statvfs`, `stat`, and `open`.
- **Buffers:** `line[300]` (`dir` <= 297 bytes) + `/iq-YYYYMMDD-HHMMSS-5917.iqp` (28 bytes) <= 325 bytes < `path[400]`. Refusal string in `view.c:849` (62 static chars + up to 399-char `dir` <= 461 bytes) fits in `rec_say()`'s `t[480]` and is safely bounded by `vsnprintf` in `flight_log()`.
- **`errno` & message:** `errno` matches the failing `stat()`, but `stat(by, &b)` failure prints `dir` instead of `by` (**Finding 2**).
- **`-o` path with `g_status == NULL`:** Skips lines 843–850. This is consistent and desirable: in manual CLI mode (`bin/analog_view -f 5843 -t 20 -o <file>`), `service.c` is not supervising the viewer and `analog.status` is never written (`view.c:1029`), so there is no status-file watchdog. If both `-s` and `-o` are supplied, `g_status` is set and the check runs.

### 2. Cases the Rule Gets Wrong
- **SD card absent:** Unmounted `/mnt/media_rw/sdcard0` on `tmpfs` has `st_dev != /data`'s `st_dev` and can write into RAM (**Finding 1**).
- **Other filesystems on the same physical flash / FUSE overlays:** `/storage/emulated`, `/sdcard` (if FUSE/sdcardfs over `/data/media`), `/blackbox`, `/cache`, `/mnt/media_rw/emulated` all have distinct `st_dev` and bypass the rule (**Finding 3**).
- **Symlinks:** Symlink `dir` pointing directly to `/data` is followed by `stat()` and caught; bind mounts of `/data` share `st_dev` and are caught; a symlink at the target filename itself under `-s ... -o <link>` bypasses `stat(dir)` (**Finding 3**).

### 3. Refusing vs. Inferred Cause — Is There a Hidden Bug in `view.c` / `later.h` / `service.c` / `iqrec.h`?
- **Audit of `view.c`, `later.h`, `iqrec.h`, `service.c`:**
  - **No `fsync()`** exists in `iqrec.h`, `later.h`, or `view.c`.
  - **No lock or thread-sharing bug:** `iqrec_writer` (`g_iqrec.th`) is separate from `later_run` (`g_later.th`), shares no mutex with `later_run`/`main`/`cleaner`, and `iqrec_frame()` is lock-free on a pre-faulted 32 MiB ring.
  - **`later.h` slot mechanics are clean:** `LATER_STATUS` is slot 0 (serviced first on each wakeup), `sem_post` follows atomic release of `full = 1` (no lost wakeup), and `rec_end(0)` only submits a non-blocking `later_to(LATER_FLIGHT, ...)`.
  - **`service.c:148-156` (`status_age`):** Correctly clamps against wall-clock jumps (`a < 0 || a > b ? b : a`), and `radio_20261215_flight2.log:278-281` shows no clock jump during the `/data` test.
  - **Evidence timeline (`docs/tangzlol/evidence/phase5/radio_20261215_flight2.log:278-281`):**
    - `17:41:48`: 5 s `/data` recording starts.
    - `17:41:53`: `5.0 s, 9394 frames, 146 MB, 0 frames left out` is logged by `main` (`rec_end(0)`) and flushed to `/data/.../radio.log` by `later_run` (`LATER_FLIGHT`) before `SIGKILL` (`17:42:02` new `picture starts`, no `t=10` line).
    - This rules out `cleaner`/`main`/`iqrec_writer` deadlock and CPU starvation by `SCHED_FIFO` threads (since the identical 5 s / 146 MB SD-card run at `17:46:53–17:46:58` stayed alive with `t=10`, `t=20`, ...).
  - **Why the developer's inferred cause is the most plausible explanation (with a key amplifier in `view.c` + `later.h`):**
    1. Once `g_fields >= 60` (~1 s), `status()` (`view.c:737`) only writes `analog.status` **every 3 s** when state is unchanged, leaving only **3.0 s** of slack before `service.c`'s `STALE_MS = 6 s` (`service.c:37`).
    2. `later_write()` (`later.h:49-53`) updates `analog.status` via `fopen(tmp, "w"); fclose; rename(tmp, path)` on `/data`. On Linux ext4 (`data=ordered` + `auto_da_alloc`), `rename()` replacing an existing file forces dirty-extent/journal flushing on `/data`, stalling `later_run` behind the 146 MB `.iqp` writeback on the 488 MB eMMC partition (whereas `O_APPEND` to `radio.log` does not trigger `auto_da_alloc`, fitting why line 280 succeeded right before the kill, and `adb exec-out` on `/data` hanging at 18 MB corroborates `/data` I/O contention).
- **Is refusing `/data` the right behaviour?**
  - **Yes.** `/data` is only 488 MB (454 MB free -> ~254 MB usable above `REC_KEEP_FREE`, i.e., ~8 s at 31 MB/s), holds critical system/mod files, and a `SIGKILL` skips `screen_close()`, stranding custom panel timing until restart. Defaulting to the SD card and refusing `/data` is the right behavior, provided longer (20–60 s) SD-card recordings are still tested (**Finding 4**).

### 4. Impact on Live Picture / Latency When No Recording Is Asked For
- **None.** When `record_iq` is absent and `-o` is not given, `rec_asked()` returns at `view.c:864` (`if (!f) return;`). Zero lines of the new diff execute, `rec_asked()`'s stack frame is 300 bytes smaller, and no real-time thread (`radio`, `pacer`, `cleaner`, `main`, `scaler`) or hot path was touched.

### 5. README Accuracy Against Code
- `mods/analog/README.md:267-268, 275-289` matches the code on default destination (`REC_CARD`), 200 MB floor, 1–600 s range, refusal logging to `radio.log`, and tested vs. untested scope (`5 s` SD, no signal; signal / > 5 s / picture cost not yet tried).
- Two minor discrepancies: `"storage"` overstates what `st_dev` checks (**Finding 3**), and absent-SD-card behavior is undocumented (**Finding 1**).

---

## What Was Not Checked or Run

- **Compilation of `mods/analog/view/view.c`:** Not compiled (requires Android NDK `aarch64-linux-android28-clang` and target headers/libraries).
- **Unit tests (`iqrec_test.c` / `iqrec.test.ts`):** Not re-run; `iqrec.h` and `iqrec_test.c` were untouched since Round 3 (`582c61f`), where `iqrec_test.c` passed 6/6 runs.
- **Hardware execution on DJI Goggles 3:** Not run (no device/adb). Specifically unverified on hardware:
  - Whether `/mnt/media_rw/sdcard0` disappears or remains as an empty `tmpfs` directory when no SD card is inserted.
  - Exact `/proc/mounts`, filesystem type (`ext4` vs `f2fs`), and `vm.dirty_*` settings on `/data`.
  - Raw `service.log` from the `/data` kill (not committed in `docs/tangzlol/evidence/phase5/`).
  - Longer (20–60 s) SD-card recording under real signal and live picture viewing.

---

CONDITIONAL PASS
