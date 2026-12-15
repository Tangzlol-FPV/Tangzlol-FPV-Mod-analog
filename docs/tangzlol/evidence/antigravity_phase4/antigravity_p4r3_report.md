# Independent Review Report — Phase 4 Round 3 (`host/web` Thai Web Installer, `OWN_MODS`, Mod Panels & USB Behavior)

- **Reviewer**: Antigravity (independent, read-only)
- **Repository**: `C:\Users\thani\tzmod-review\p4r3\repo` (detached at `963b1e9`, unmodified; verified `git diff b9250bf 963b1e9` is empty and `git status --short` is clean)
- **Reviewed range**: `git diff b2d2e27..963b1e9` (`b9250bf`, `816a614`, `963b1e9`) plus targeted checks against upstream base `ccec4240` across `host/cli/src/web.ts`, `host/web/src/**`, `host/core/src/mod/plan.ts`, `host/core/src/install.ts`, `host/core/src/usb.ts`, `host/core/src/link.ts`, `mods/*/mod.json`, `mods/*/web/*.svelte`, `mods/screencast/web/health.ts`, `device/core/link/link.c`, `device/runtime/tgd/usb.c`, `device/runtime/boot/boot.rc`, `docs/safety.md`, `docs/dev.md`, `docs/architecture.md`, and `docs/tangzlol/WEB_THAI_STYLE.md`.
- **Automated / runtime checks**:
  - `svelte-check`: **NOT RUN** (`node_modules` is absent in this clone)
  - `host/web/test/*.test.ts`: **NOT RUN** (`node_modules` is absent in this clone)
  - `tg web --build --with-mods`, default build, dev server, live browser rendering: **NOT RUN** (read-only static review)
  - Hardware / WebUSB / ADB tests: **NOT RUN** (prohibited by review scope)

---

## 1. Round 2 Findings Closure & Full Code Walkthrough (`b9250bf`)

### Status of Round 2 Findings

| Round 2 ID | Status | Verification |
|---|---|---|
| **BLOCKER-1a** (updates/downgrades copied old mods off goggles) | **CLOSED** | `app.svelte.ts:708-716` adds installed bundled mods via `ownIds` so `planMarketplace` compares `mod.local?.sha256 === local.sha256` and installs updated/downgraded bundled mods from the site bundle. `app.update` still triggers on platform version only; acceptable because every fork commit produces a distinct `VERSION` string (`vite.config.ts:47`, `buildVersion`). |
| **BLOCKER-1b** (upstream marketplace mods duplicated & fetched upstream) | **CLOSED** | `ModCatalog.svelte:116,174` collapses any installed mod carried by the site into one checked `{ kind: "local" }` card, and `app.svelte.ts:708-716` plans it from the site bundle (`action: "replace-source"`), making zero requests to `api.tinkerglass.org`. Upstream mods *not* carried by the site remain one checked `{ kind: "installed" }` card (kept from upstream if left ticked, or removed cleanly if unticked — explicit developer decision). |
| **BLOCKER-2** (AGPL-3.0-or-later corresponding source) | **STILL OPEN** | Owner's publishing step (`VITE_TZ_REPO=<public fork URL>` pointing to the exact deployed commit). |
| **MAJOR-1** (all detail links opened `aircraft_list`) | **CLOSED** | `host/cli/src/web.ts:274` sets `directory: manifest.id`; `ModCatalog.svelte:537-542` links to `/mod/local/<id>`; `mod-details.ts:48,75` matches each mod uniquely. |
| **MAJOR-2** (legacy mods broke preview) | **CLOSED** | Legacy mods carried by the site render as one checked `{ kind: "local" }` card with `"จะถูกแทนด้วยรุ่นที่มากับเว็บนี้"` (`AvailableMod.svelte:75`), banner (`MarketplaceInstall.svelte:213-217`), and migrate via `ownIds` (`plan.ts:381` `action: "migrate"`). Unticking removes them cleanly. |
| **MAJOR-3** (clean first install ticked 0 mods) | **CLOSED** | `MarketplaceInstall.svelte:68-74` preselects manifest defaults (`background`, `pcdisplay`, `sounds`) plus `analog` once after snapshot and bundle load. (One minor unsupported-firmware edge case noted in **MINOR-2** below.) |
| **MINOR-1** (`VITE_TZ_OWN_MODS` / `VITE_TG_LOCAL_MODS` env leak) | **CLOSED** | `host/cli/src/web.ts:261-265` deletes `VITE_TZ_OWN_MODS` whenever `!withMods` and deletes `VITE_TG_LOCAL_MODS` on non-`--with-mods` static builds. |
| **MINOR-2** (stale marketplace wording/controls & `ModReview` source) | **PARTIALLY CLOSED** | Intro text (`ModCatalog.svelte:393-395`), `/mods` `<h1>` (`routes/mods/+page.svelte:32`, though see **MINOR-3**), and `ModReview.svelte:73` source label are updated. Marketplace-only filters/sorts in `ModCatalog.svelte:411-455` and `ModReview.svelte:20` `"ย้ายเข้าคลัง mod"` remain minor polish items (**MINOR-4**). |
| **MINOR-3** (`cliRepo` trailing `/` or `.git`) | **CLOSED** | `host/web/src/routes/app/+page.svelte:5` strips trailing slashes and `.git`. |

### Scenario-by-Scenario Walkthrough (`OWN_MODS === true`)

1. **Update with a changed and an unchanged bundled mod**:
   - `selectedLocal = []`, `remove = []`. `ModCatalog.svelte:116` (`localActive`) shows every installed bundled mod ticked.
   - `previewMarketplace` (`app.svelte.ts:708-716`) puts all installed bundled mods into `ownIds`, calls `localBuildRelease(bundle, mod)` for each, and passes them as `local` to `planMarketplace`.
   - `host/core/src/mod/plan.ts:364` excludes them from `retained` (no goggles readback, no upstream fetch). Line 381 classifies the unchanged mod (`mod.local?.sha256 === local.sha256`) as `keep` and the changed mod as `update`. Matches the Owner's hardware update result (`b2d2e27` → `963b1e9`).
2. **Downgrade** (Developer mode):
   - `app.downgrade` (`app.svelte.ts:147-152`) detects platform downgrade. Clicking *"ดูรายละเอียดการลดรุ่น"* opens `<MarketplaceInstall />` with `selectedLocal = []`.
   - `previewMarketplace` sets `downgrade` (`app.svelte.ts:683`), adds installed bundled mods to `ownIds`, and builds them from the **older** site bundle. Unchanged mods show `keep`; changed mods install from the older bundle (labelled `"ถอยรุ่น"` via `mod-review.ts:19` if semver decreased, or `"อัปเดต"` if semver stayed equal while panel/binary changed).
3. **Goggles with upstream marketplace mods (`mod.release` set)**:
   - **Carried by this site** (any of the 8 bundled mods): `ModCatalog.svelte:174` suppresses the `{ kind: "installed" }` card; `localActive(id)` (`ModCatalog.svelte:116`) ticks the single `{ kind: "local" }` card; `MarketplaceInstall.svelte:213-217` shows the Thai replacement notice. Preview puts it in `ownIds` → `planMarketplace` skips `fetchInstalledMods` (zero requests to `api.tinkerglass.org`) and classifies it as `replace-source`. Unticking calls `onselectInstalled(id, true)` → `remove` → removes it with zero upstream requests.
   - **Not carried by this site**: `ModCatalog.svelte:174` keeps one `{ kind: "installed" }` card (ticked). `ownIds` excludes it (`localModIds.includes(id)` is `false`). Leaving it ticked retains it via `fetchInstalledMods` → `downloadBrowserMod` (`https://api.tinkerglass.org`); unticking adds it to `remove` and removes it without contacting upstream.
4. **Legacy mods (`!mod.release && !mod.local`)**:
   - **Carried by this site**: `ModCatalog.svelte:171-173` hides `{ kind: "installed" }`; the `{ kind: "local" }` card starts ticked (`localActive` is `true`) with `"จะถูกแทนด้วยรุ่นที่มากับเว็บนี้"` (`AvailableMod.svelte:75`). Preview puts it in `ownIds`, removing it from `retained` so `plan.ts:366` no longer throws, and classifies it as `migrate`. Unticking moves it to `remove` (`"จะถูกลบออก"`).
   - **Not carried by this site**: Renders `{ kind: "installed" }` (ticked) with `"ไม่มีในคลัง mod: เอาติ๊กออกเพื่อลบ"`; unticking removes it, leaving it ticked fails preview with the explicit removal error (upstream behavior).
5. **Clean first install**:
   - `MarketplaceInstall.svelte:68-74` waits for `snapshotLoading === false && !snapshotError && !!app.bundle`, confirms `!installed.length && !app.status?.installed`, sets `defaultsDone = true`, and sets `selectedLocal` from `locals.filter((mod) => mod.manifest?.default || mod.id === "analog")`.
   - Checked against all `mods/*/mod.json`: `background` (`default: true`), `pcdisplay` (`default: true`), `sounds` (`default: true`), plus `analog` (`default: false`, explicitly included) → **4 mods start ticked (`analog`, `background`, `pcdisplay`, `sounds`)**. None depends on an unticked non-core mod. Unchecking any of them sticks because `defaultsDone` prevents re-running.
   - If the user previously installed core-only (`app.status.installed === true`, `installed.length === 0`), line 72 exits early and does not force-tick defaults.
6. **Removing a mod**:
   - Unticking an installed bundled mod calls `toggleLocalItem` (`ModCatalog.svelte:121-124`) → `onselectInstalled(id, true)` → adds `id` to `remove`. `localActive(id)` becomes `false`; `migration` shows `"จะถูกลบออก"`. Re-ticking calls `toggleLocal(id)` → adds to `selectedLocal`, strips from `remove`. Unticking a second time calls `toggleLocal(id)` with `wasSelected === true` and `installed.some(...) === true` → removes from `selectedLocal` and re-adds to `remove`. `toggleAll(false)` / `toggleAll(true)` follow the same transitions cleanly.
7. **Temporary try (`ram: true`) & Try → Keep**:
   - Clean goggles → Try: `selectedLocal` has chosen mods → `previewMarketplace` builds them from bundle → `apply(true)` installs to RAM (`ram: true`, `usbSwitch: undefined`).
   - Try → Keep (`snapshot.ram === true`): `installed` has the RAM mods (`mod.local` set); `defaultsDone` exits early (`installed.length > 0`); `localActive` shows all tried mods ticked; `ownIds` includes them; `planMarketplace` plans `keep` (or `update` if site changed); `ModReview` renders `endsTry` (`"เลิกลอง"` first step); `apply(false)` runs `tgd leave-ram` then installs permanently to `/vendor` (permitted by `!preview.localBuild || OWN_MODS` at `MarketplaceInstall.svelte:362` and `app.svelte.ts:764`).
   - Try → another Try (`ram: true`): `endsTry` is `false` (`!opts.ram`), overwrites the RAM try cleanly.

### Audit of `previewMarketplace` (`ownIds`) & `ModCatalog.svelte`

- **`app.svelte.ts:708-716` (`ownIds`) interactions**:
  - `remove`: **Correct** (`!remove.includes(id)`).
  - `selections` (Dev Mode `<AddRepository>`): **Correct** (`!selections.some((item) => item.id === id)`).
  - `localIds`: **Correct** (`!localIds.includes(id)` prevents duplicates in `[...localIds, ...ownIds]`).
  - `RAM snapshot`: **Correct** (same-hash RAM mods become `keep`, `endsTry` handles `leave-ram`, `localBuild: localIds.length + ownIds.length > 0` stays accurate).
  - **`files` (BUG — see MINOR-1)**: `ownIds` does **not** exclude IDs already loaded into `local` from `files` (`app.svelte.ts:700-704`). In Developer mode + `allowUntrusted`, uploading a custom `.zip` for an already-installed bundled mod triggers `"duplicate requested mod id <id>"` (`plan.ts:360`), and unticking the mod first triggers `"cannot remove and select a ZIP together"` (`plan.ts:361`).
  - **Can `ownIds` plan something the user did not see or agree to on the review screen?** **No.** Every mod in `ownIds` is passed into `planMarketplace` *before* `previewMarketplace` returns; `prepared.changes` and `ModReview.svelte` display every planned action (`keep`, `update`, `replace-source`, `migrate`, `remove`), version, capabilities, and SHA-256; and `app.install()` re-verifies both `confirmed.snapshot` and the exact `selected` mod list before touching the goggles (`app.svelte.ts:767-772,799-802`).
- **`ModCatalog.svelte` (`localActive` & `available` under `OWN_MODS`)**:
  - `available` (`ModCatalog.svelte:142-193`) produces **exactly one card per mod** under `OWN_MODS` (`remote` is `[]`, every compatible bundled mod appears once as `local`, and any installed mod matched by `localMods` is excluded from `installed` at lines 171-174).
  - `localActive(id)` (`ModCatalog.svelte:112-120`) matches the exact set planned by `previewMarketplace` (ticked ↔ planned via `localIds` or `ownIds`; unticked ↔ omitted or in `remove`), **except** on clean goggles with incompatible/untested firmware where `MarketplaceInstall.svelte:73` preselects incompatible mods that `ModCatalog.svelte:144-154` hides (**MINOR-2**).

---

## 2. Default Build (No `--with-mods`) & Dev Server Check

Checked every hunk of `b9250bf` under `OWN_MODS === false`:
- `host/cli/src/web.ts:261-265`: Deletes `VITE_TZ_OWN_MODS` when `!withMods`, and deletes `VITE_TG_LOCAL_MODS` only when `staticBuild && !withMods` (so dev server `./mods-external` still works via `serveLocalMods` at line 44).
- `app.svelte.ts:708-711,726`, `MarketplaceInstall.svelte:70,213`, `ModCatalog.svelte:116,174,393`, `ModReview.svelte:73`: All gated on `OWN_MODS`, executing identical code to before `b9250bf` when `OWN_MODS === false`.
- `host/web/src/routes/app/+page.svelte:5`: `cliRepo` regex strip is safe for both upstream and fork URLs.
- **One minor dev-server regression**: `host/web/src/routes/mods/+page.svelte:32` checks `localMods.length` instead of `OWN_MODS`, so a dev server with `./mods-external` (which shows the full online marketplace plus local checkouts) now shows the heading `"mod ของรุ่นนี้"` instead of `"คลัง mod"` (**MINOR-3**). Nothing functional is broken for either default builds or the dev server.

---

## 3. Audit of Translated Mod Panels (`git diff b2d2e27..963b1e9 -- mods`)

Checked every changed line across all 7 modified files (`mods/background/web/Panel.svelte`, `mods/network/web/LegacyPanel.svelte`, `mods/osd_fonts/web/Panel.svelte`, `mods/pcdisplay/web/Panel.svelte`, `mods/screencast/web/CastHealth.svelte`, `mods/screencast/web/LegacyPanel.svelte`, `mods/screencast/web/Listeners.svelte`):

- **Stored/compared/sent values, keys, IDs, option values, commands, logic**:
  - **No unintended changes.** All `<option value=...>`, radio values (`"cover"`, `"contain"`), config keys (`"mode"`, `"hotspot_5g"`, `"channel_5g"`, `"channel"`, `"country"`, `"band"`, `"font"`, `"icons"`, `"goggles_font"`, `"port"`, `"discovery_port"`, `"discovery"`), data keys (`"pack"`, `"goggles_pack"`), `note.part` keys (`"overlay"`, `"goggles"`), `BAND_TEXT` keys, `PIXFMT.H264`, `console.info` logs, `<code>` values (`DEFAULTS.ap_psk`, `tg screencast --discover`, `uploaded`, `http://127.0.0.1:4174/`, Chrome flags), and event handlers are untouched.
  - `mods/screencast/web/CastHealth.svelte:12,23`: Added `STATE_TH` covering all 5 members of `StreamState` (`"connecting" | "waiting" | "live" | "stalled" | "ended"` from `mods/screencast/web/health.ts:11`); CSS `tone` lookup still uses `snap.state` unchanged.
  - `mods/screencast/web/LegacyPanel.svelte:124`: Compares `app.busy === "กำลังสลับโหมด USB"`. Verified against `host/web/src/lib/app.svelte.ts:950` (`switchUsb = () => this.guard("กำลังสลับโหมด USB", async () => {`) — **exact match**. This fixes a latent Round 1/2 bug where the panel still checked `"Switching USB"`.
- **Thai clarity & compliance with `docs/tangzlol/WEB_THAI_STYLE.md`**:
  - Natural, concise everyday Thai; uses `"คุณ"`, no polite particles (`ครับ/ค่ะ`); keeps mandated English terms (`Wi-Fi`, `OSD`, `USB`, `PC`, `DJI`, `tinkerglass`, `PC Display`, `Screen Cast`, `Network`, `Background`, `fps`, `Mbit/s`, `H.264`, `H.265`, `Chrome`, `Edge`, `Linux`); uses glossary terms (`แว่น`, `เริ่ม`, `หยุด`, `ค้าง`, `เริ่มเองตอนเปิดแว่น`).
  - Minor stylistic note only (non-blocking): helper messages imported from untranslated `.ts` files (`mods/network/web/settings.ts`, `mods/pcdisplay/web/encoder.ts`, `mods/screencast/web/settings.ts`) and `mod.json` `help` strings stay in English, leaving trailing `.` after `{error(...)}` in `network/LegacyPanel.svelte` and `screencast/Listeners.svelte`.

---

## 4. Root-Cause Analysis of the USB Problem (Windows 10 Chrome, Tinkerglass USB Mode)

### Did any fork change contribute?
**No.** `git diff ccec4240..963b1e9` confirms zero logic changes in `host/web/src/lib/webadb.ts` (only 7 translated error strings), `host/core/src/install.ts`, `host/core/src/usb.ts`, `host/core/src/link.ts`, `device/core/link/`, `device/runtime/`, or the USB/ADB/control-link lifecycle in `app.svelte.ts`. Notably, upstream's `docs/safety.md:285` explicitly records: `Web app on hardware (connect, install, remote, PC Display panel) | not yet tested`, and line 287 tested USB mode on Windows 11 (CLI), not Chrome WebUSB on Windows 10.

### Most plausible root cause in the code
Both symptoms occur specifically when the goggles are **already in the tinkerglass USB mode** (`before.usb.active === true`, so `install.ts:199` sets `wantUsb = false` and **no USB gadget re-enumeration occurs**). Both stem from sharing one composite `USBDevice` across `ya-webadb` (interface 8, `ffs.adb`) and `ControlLink` (interface 0, `ffs.tgc0`, mounted `no_disconnect=1` in `device/runtime/boot/boot.rc:57`) on Windows 10 Chrome/WinUSB:

1. **Symptom A — Next ADB connect gets no answer to both handshakes (`webadb.ts:66-86`, 5 of 6 attempts; `816a614`'s 3×3 s retries also failed)**:
   - At the end of a prior install in tinkerglass mode, `withAdb`'s `finally` (`app.svelte.ts:329-330`) calls `releaseAdb()` → `this.dev.close()` (`ya-webadb` calls `USBDevice.close()`). Unlike `adb reconnect`, closing a WebUSB handle does not issue a USB bus reset or tell `adbd` on the goggles to drop its transport. Upstream already documented this exact failure at `webadb.ts:72-74`: *"after this page closed an ADB session, adbd left the next CNXN unanswered (adb on the PC then showed the goggles offline until `adb reconnect`)."*
   - On the next ADB step (`app.svelte.ts:316-323`), `withAdb()` opens ADB while **`this.link` still holds interface 0 claimed with an active `transferIn` loop (`link.pump()`)** on the same `USBDevice`. When handshake 1 times out, `webadb.ts:75` calls `d.raw.close()` right out from under `this.link`, then tries `clearHalt("in")` / `clearHalt("out")` and a second `CNXN`.
   - Crucially, `816a614` already proved empirically that retrying 3 more times after `this.link` was torn down still gets zero response from `adbd`: `clearHalt` on Windows 10 WinUSB (`WinUsb_ResetPipe`) is not enough to reset a wedged `adbd` FunctionFS session/endpoint without a real USB disconnect/re-enumeration (replug).
2. **Symptom B — Right after the successful post-replug install, reopening the control link stalls on `transferOut` (`link.ts:176-177`) and the UI shows mods as stopped**:
   - During the 35 s `waitHealthy()` in `install()`, the new `963b1e9` `core.link` (`tinkerglass_link`) was already running (proving this is not a startup-race). However, the old `tinkerglass_link` had closed `/dev/usb-ffs/tgc0/ep1,ep2` and the new one reopened them while `tg-usbd` kept `ep0` open (`no_disconnect=1`, so no USB re-enumeration), AND throughout the install `this.link` in the browser still held interface 0 claimed.
   - Then `releaseAdb()` (`app.svelte.ts:338-346`) **never calls `await this.link?.close()` before calling `await this.dev?.close()`** (`ya-webadb` closes the entire `USBDevice` under the active `transferIn` on interface 0), sets `this.link = null`, and immediately calls `openLink(this.usb)` → `claim()` (`link.ts:342-385`) with **no `clearHalt`**.
   - On Windows 10 WinUSB + Linux FunctionFS (`no_disconnect=1`), the bulk-OUT `transferOut` in `hello()` (`link.ts:166`) then hangs (wedged WinUSB pipe or bulk data-toggle desync), tripping `step === "write"` after 2 s (`link.ts:176-177`). `link.ts:395` abandons `pipe.close()` after 1.5 s while the transfer is still stuck, and `app.svelte.ts:349` overwrites `this.status.session.running = false` — **making Overview falsely show the running mods as stopped** while `findLink()` keeps hitting the same hung write until replug.

### Code fix vs. known limitation?
- **For going online now: document "ถอดสายแว่นแล้วเสียบใหม่" (replug the goggles) as a known limitation**, and **do NOT ship an unverified speculative WebUSB fix** without hardware verification (as `816a614` just demonstrated). The `adbd` silence cannot be proven fixed from code alone because it depends on Windows 10 WinUSB + Chrome WebUSB + DJI Goggles 3 Linux 5.4 DWC3 FunctionFS behavior.
- **Concrete, code-justified follow-up fix to test on hardware later (and report upstream)**:
  1. In `app.svelte.ts:316-352` (`withAdb` / `releaseAdb`), cleanly `await this.link?.close()` *before* `WebAdbDevice.connect()` and *before* `this.dev?.close()`, so `ya-webadb` never tears down the shared `USBDevice` while interface 0 has an active `transferIn`.
  2. Test on hardware whether adding `clearHalt` on `control 0` `epOut`/`epIn` in `link.ts:355` (on retry after a `step === "write"` timeout) clears Symptom B, and stop `app.svelte.ts:349` from falsely setting `session.running = false` when `openLink()` fails with a USB write stall immediately after `install()` confirmed the session healthy (show a replug hint instead).

### Severity for testers (first install vs. later update)
- **Safety / brick risk**: **None.** Every failure occurs either before `install()` writes anything to the goggles (Symptom A) or after `install()` has already passed the 35 s health check and remounted `/vendor` read-only (Symptom B).
- **Clean first install**: The install itself starts in stock USB mode and runs `enterUsbMode` (`install.ts:222-231`), which forces a full USB re-enumeration — so the install upload/commit/start succeeds. **However**, two tester-visible traps hit right at the end of a first install:
  1. `releaseAdb()` at the end of first install can hit Symptom B (falsely showing mods stopped on Overview).
  2. Because first install never turns on boot start (`app.svelte.ts:745-746`), almost every first-time tester will immediately flip **"เริ่มเองตอนเปิดแว่น"** (`app.bootStart(true)` → `withAdb()`) on the same plug-in — which hits **the exact same Symptom A trigger**!
- **Later updates / add-remove mods / stop / uninstall**: **High friction (MAJOR)** on Windows 10 Chrome — testers will hit Symptom A repeatedly on the same plug-in unless told to replug first.

---

## 5. Findings Summary (Besides BLOCKER-2)

### MAJOR

#### [MAJOR-1] Windows 10 Chrome WebUSB ADB ↔ Control Link hang on same plug-in (upstream limitation, needs visible tester guidance)
- **Locations**: `host/web/src/lib/app.svelte.ts:316-352`, `host/web/src/lib/webadb.ts:66-86`, `host/core/src/link.ts:163-183,342-398`, `device/runtime/boot/boot.rc:57`
- **What is wrong**: In tinkerglass USB mode on Windows 10 Chrome, reusing the same USB plug-in after an ADB operation frequently leaves either the next ADB `CNXN` unanswered until replug (including when a first-time tester flips *"เริ่มเองตอนเปิดแว่น"* right after installing, or during an update) or the reopened control link stalled on `transferOut`, causing `app.svelte.ts:349` to falsely display the running mods as stopped (the `link.ts:177` replug message only goes to English Logs).
- **Suggested fix**:
  1. **Before going online**: Add a clear, short Thai note for testers (in the release/tester guide, and optionally a brief hint on Overview/BootStart) stating that on Windows, if ADB does not answer or the page shows mods stopped right after an install, unplug and replug the goggles before the next step (such as turning on *"เริ่มเองตอนเปิดแว่น"* or updating).
  2. **Follow-up (hardware-tested)**: Fix `withAdb`/`releaseAdb` to `await this.link?.close()` before opening/closing ADB, avoid overwriting `session.running = false` on a `step === "write"` stall right after a healthy install, and report upstream.

---

### MINOR

#### [MINOR-1] `ownIds` in `previewMarketplace` conflicts with custom ZIP uploads (`files`) for installed bundled mods
- **Location**: `host/web/src/lib/app.svelte.ts:708-711`
- **What is wrong**: When `OWN_MODS` is true (Developer mode + `allowUntrusted`), uploading a `.zip` via `files` for a mod ID that is already installed and in `localModIds` pushes that mod into `local` at line 703, and `ownIds` pushes the bundled copy of the same ID a second time at line 715, causing `plan.ts:360` to throw `"duplicate requested mod id <id>"`. Unticking the mod does not help because `plan.ts:361` rejects removing and uploading a ZIP for the same ID.
- **Suggested fix**: Exclude IDs already in `local` from `ownIds`:
  ```ts
  const ownIds = OWN_MODS
    ? (snapshot?.mods ?? []).map((mod) => mod.id).filter((id) => localModIds.includes(id) && !localIds.includes(id)
      && !remove.includes(id) && !selections.some((item) => item.id === id)
      && !local.some((item) => item.mod.meta.manifest.id === id))
    : [];
  ```

#### [MINOR-2] Clean-install default preselection ignores firmware/SDK compatibility
- **Location**: `host/web/src/lib/components/MarketplaceInstall.svelte:69-74`
- **What is wrong**: `selectedLocal = locals.filter((mod) => mod.manifest?.default || mod.id === "analog").map((mod) => mod.id)` does not filter by `compatibleManifest(...)`, whereas `ModCatalog.svelte:144-154` does. On clean goggles with untested/incompatible firmware (after overriding `FirmwareDialog`), `ModCatalog` hides incompatible cards (`"ไม่มี mod ให้เลือก"`), yet `selectedLocal` still holds the 4 hidden IDs, causing Preview to fail with no card to untick.
- **Suggested fix**: Filter with `compatibleManifest(mod.manifest, device.platform, app.fw?.version ?? "", false, app.bundle.meta.sdk)` inside `MarketplaceInstall.svelte:73`.

#### [MINOR-3] `/mods` heading uses `localMods.length` instead of `OWN_MODS` (and `<title>` still says `"คลัง mod"`)
- **Location**: `host/web/src/routes/mods/+page.svelte:29,32`
- **What is wrong**: Line 32 renders `"mod ของรุ่นนี้"` whenever `localMods.length` is non-zero — which is also true on the dev server with `./mods-external` (where the full online marketplace is shown). Meanwhile `<title>` at line 29 always says `"คลัง mod"` even under `OWN_MODS`.
- **Suggested fix**: Import `OWN_MODS` from `#web/site.ts` and use `{OWN_MODS ? "mod ของรุ่นนี้" : "คลัง mod"}` in both `<title>` and `<h1>`.

#### [MINOR-4] Remaining minor marketplace UI polish under `OWN_MODS`
- **Locations**: `host/web/src/lib/components/ModCatalog.svelte:411-455`, `host/web/src/lib/components/ModReview.svelte:20,73`
- **What is wrong**:
  1. `ModCatalog.svelte:411-455` still shows marketplace-only filter options (`"ออนไลน์"`, `"มีรุ่นใหม่"`, `"ความน่าเชื่อถือ"`) and sort options (`"ดาว"`, `"ยอดดาวน์โหลด"`, `"การรับรอง"`) that do nothing on bundled mods.
  2. `ModReview.svelte:20` still labels legacy migration as `"ย้ายเข้าคลัง mod"` under `OWN_MODS` (while `AvailableMod.svelte:75` and `MarketplaceInstall.svelte:215` say `"จะถูกแทนด้วยรุ่นที่มากับเว็บนี้"`).
  3. `ModReview.svelte:73` labels any `localSha256` (including a custom ZIP uploaded in Dev Mode) as `"มากับเว็บนี้"` whenever `OWN_MODS` is true.
- **Suggested fix**: Optionally hide unused marketplace filters under `OWN_MODS`, use `OWN_MODS ? "ใช้รุ่นที่มากับเว็บนี้" : "ย้ายเข้าคลัง mod"` for `migrate`, and check `OWN_MODS && localModIds.includes(change.id)` at `ModReview.svelte:73`.

---

### NOTE

- **[NOTE-1] Static host rewrite for `/mod/*` detail links**: `host/web/vite.config.ts:31-36` generates Cloudflare/Netlify `_redirects`. If hosted on Apache/nginx/cPanel at `tangzlol-fpv.com/TinkerGlassModTangzlolFPV/`, configure an equivalent server rewrite from `/<base>/mod/*` to `fallback.html`; otherwise opening mod details in a new tab from `/app/install` or `/mods` will 404.
- **[NOTE-2] Untested hardware paths**: Clean first install (`defaultsDone` + 4 mods), turning on *"เริ่มเองตอนเปิดแว่น"*, adding/removing a mod, uninstall, goggles with upstream/legacy mods, and clicking mod detail pages on the deployed host have not yet been hardware-tested.
- **[NOTE-3] Open AGPL prerequisite (BLOCKER-2)**: Still required before going public — publish the fork's Git repository at the exact deployed commit and build with `VITE_TZ_REPO=<public fork URL>`.

---

## What Was Not Checked or Run

- `svelte-check` — **NOT RUN** (`node_modules` absent in this clone; reported 0 errors by developer).
- `host/web/test/*.test.ts` — **NOT RUN** (`node_modules` absent in this clone; reported 62 pass / 0 fail by developer).
- `tg web --build --with-mods`, default `tg web --build`, `tg web` dev server, and live browser UI rendering — **NOT RUN**.
- Real DJI Goggles 3 WebUSB / ADB hardware tests (clean first install, boot start, add/remove mod, downgrade, uninstall, upstream/legacy mods, USB replug behavior) — **NOT RUN**.

---

CONDITIONAL PASS
