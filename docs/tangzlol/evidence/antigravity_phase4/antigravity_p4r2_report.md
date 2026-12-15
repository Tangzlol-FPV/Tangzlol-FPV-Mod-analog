# Independent Review Report — Phase 4 Round 2 (`host/web` Thai Web Installer & `OWN_MODS`)

- **Reviewer**: Antigravity (independent, read-only)
- **Repository**: `C:\Users\thani\tzmod-review\p4r2\repo` (detached at `b2d2e27`, unmodified)
- **Reviewed range**: `git diff 47c087a..b2d2e27` (commits `8a71ea3`, `b2d2e27`) plus full code walkthrough of `host/cli/src/web.ts`, `host/cli/src/build.ts`, `host/core/src/mod/plan.ts`, `host/core/src/mod/installed.ts`, `host/core/src/mod/compose.ts`, `host/core/src/plan.ts`, `host/core/src/install.ts`, `host/core/src/usb.ts`, `host/web/vite.config.ts`, `host/web/src/**`, `host/web/test/**`, `mods/*/mod.json`, and `NOTICE`.
- **Automated / runtime checks**:
  - `svelte-check`: **NOT RUN** (`node_modules` is absent in this clone)
  - `host/web/test/*.test.ts`: **NOT RUN** (`node_modules` is absent in this clone)
  - `tg web --build --with-mods` & browser rendering: **NOT RUN** (read-only static review)
  - Hardware / WebUSB / ADB tests: **NOT RUN** (prohibited by review scope)

---

## Executive Summary

Reusing upstream's local-mod pipeline (`VITE_TG_LOCAL_MODS` + `OWN_MODS`) is a clean architectural idea and **closes BLOCKER-1 for the Try → Keep and Add/Remove flows on clean/fork-installed goggles**. MAJOR-1, MAJOR-2, MAJOR-3, and the MINORs taken in `b2d2e27` are fixed cleanly (with one small trailing-slash edge case in `cliRepo`). The first-attempt "ADB did not answer" failure during the Owner's hardware update test is consistent with the existing upstream `adbd` handshake quirk (`webadb.ts:72-74`) and was not introduced by the developer's changes.

However, **BLOCKER-1 is NOT fully closed**, and reusing the local-mod mechanism introduced **new functional bugs** across several untested paths:

1. **[BLOCKER]** **Updates (and downgrades) NEVER update bundled mods**: clicking *"ดูรายละเอียดรุ่นใหม่"* → *"ดูก่อนติดตั้ง"* leaves `selectedLocal = []`, so `planMarketplace` copies every installed mod's **old binaries back off the goggles** (`readInstalledLocalMod`) instead of installing the new site bundle's mods; `app.update` also uses `platformUpdateFor`, so mod-only updates are not detected at all.
2. **[BLOCKER]** **Goggles already carrying upstream `tinkerglass.org` marketplace mods (`mod.release` set) still fetch `https://api.tinkerglass.org` and reinstall upstream English builds**, while displaying every upstream-installed mod **twice** (once checked as installed, once unchecked as local).
3. **[MAJOR]** **Every mod detail link on `/mods` and `/app/install` opens `aircraft_list`**: `host/cli/src/web.ts:269` sets `directory: ""` for all 8 bundled mods, so `mod-details.ts:48` always returns the first entry (`aircraft_list`).
4. **[MAJOR]** **Legacy mods (`!mod.release && !mod.local`) fail preview**: they render unchecked with `"จะถูกลบออก"` while `remove = []`, causing `planMarketplace` to throw `"legacy mods need an explicit repository or removal: ..."`.
5. **[MAJOR]** **Clean first install preselects 0 mods**: because `localModIds.length > 0` routes even clean goggles into `<MarketplaceInstall />` and `ModCatalog`'s `recommended` effect only matches `item.kind === "remote"`, a clean first install starts with nothing checked.

Encouragingly, Findings 1, 2, and 4 share one small, clean root-cause fix (`planMarketplace` line 381 already classifies same-hash bundled mods as `keep`, changed-hash as `update`, `mod.release` as `replace-source`, and legacy as `migrate`).

---

## 1. Is BLOCKER-1 Closed? — Full Walkthrough of Every Install Path (`--with-mods`)

With `tg web --build --with-mods`:
- `host/cli/src/build.ts:384-415` builds core + all 8 non-alpha mods in `mods/` (`aircraft_list`, `analog`, `background`, `network`, `osd_fonts`, `pcdisplay`, `screencast`, `sounds`; all schema 3) and wraps each non-core mod via `composeLocalMods()`, writing `mods/<id>/release.json` with `{ schema: 1, local: true, sha256: <canonical-zip-sha256>, mod: <ModReleaseMeta> }`, plus unpacked `panel/` and `images/`.
- `host/cli/src/web.ts:265-270` sets `VITE_TG_LOCAL_MODS` to all 8 non-core mods (each with `directory: ""`) and sets `VITE_TZ_OWN_MODS="1"`.
- `host/web/src/lib/app.svelte.ts:41-43` populates `localMods` (8 entries) and `localModIds` (length 8) because `OWN_MODS` is `true`.

### Path-by-Path Audit

| Install path | Code path | Where mod files come from | Can fetch `api.tinkerglass.org` or install upstream? | Status |
|---|---|---|---|---|
| **Clean first install** | `Install.svelte:49` sees `localModIds.length > 0` → skips `Install.svelte`'s `{:else}` and renders `<MarketplaceInstall />`. `ModCatalog.svelte:372` skips `listKnownMods()`. User ticks mods → `selectedLocal` → `previewMarketplace` → `localBuildRelease(bundle, mod)` → `planMarketplace` → `app.install(..., { ram: false/true })` passes `app.svelte.ts:757` (`OWN_MODS`). | 100% from site's `bundle/tinkerglass.zip` (SHA-256 verified via `BUNDLE_SHA256`). | **No** (unless Developer mode + `allowUntrusted` + user manually pastes a repo URL in `<AddRepository />`). | **Partially broken (MAJOR-3 below)**: `recommended` (`ModCatalog.svelte:277-290`) ignores `item.kind === "local"`, so **0 mods are preselected**; clicking Preview without ticking installs core-only. |
| **Try → Keep** (`BootStart.svelte:21,34`) | Opens `/app/install` → `Install.svelte:49` → `<MarketplaceInstall />`. Installed RAM mods have `mod.local` set and are in `localModIds`, so `localActive(id)` shows them checked while `selectedLocal = []`. `planMarketplace` retains them via `retainedLocalMods` → `readLocal` → `readInstalledLocalMod` (reads verified bytes from goggles' RAM install). `app.install` runs `tgd leave-ram` (`app.svelte.ts:770-775`), then installs to `/vendor`. | Platform from site bundle; mod binaries copied from goggles' RAM copy (originally from site bundle). | **No**. | **PASS** (matches developer's hardware test). |
| **Add or remove mods** (`Overview.svelte:261,281`) | Opens `<MarketplaceInstall />`. Adding a bundled mod puts its `id` in `selectedLocal` → `localBuildRelease(bundle, mod)`. Removing an installed bundled mod calls `onselectInstalled(id, true)` → puts `id` in `remove`. Retained mods are read from goggles via `readLocal`. Permanent install permitted by `!preview.localBuild || OWN_MODS` (`MarketplaceInstall.svelte:348`, `app.svelte.ts:757`). | Added mods from site bundle; retained mods from goggles. | **No**. | **PASS** (for adding/removing; note retained mods still aren't refreshed from a newer bundle — see Update below). |
| **Update** (`Overview.svelte:73-76,188`) | `app.update` (`app.svelte.ts:139-144`) calls `platformUpdateFor` (strips non-core mods). Clicking *"ดูรายละเอียดรุ่นใหม่"* opens `<MarketplaceInstall />` with `selectedLocal = []`. All installed mods appear checked (`localActive(id)`), showing the new bundle's version string in their dropdown (`ModCatalog.svelte:531`). Clicking *"ดูก่อนติดตั้ง"* passes `localIds = []` to `previewMarketplace`. `planMarketplace` puts all installed mods in `retained` and calls `retainedLocalMods` → `readInstalledLocalMod`! | Platform from NEW site bundle; **all installed mods are copied back OFF THE GOGGLES from the OLD version!** | **No**, but **installs stale OLD mod binaries**. | **FAIL — BLOCKER-1a**. |
| **Downgrade** (`Overview.svelte:79-82,225`) | `app.downgrade` (`app.svelte.ts:147-152`) calls `platformDowngradeFor`. Same flow as Update: `selectedLocal = []`, so `planMarketplace` retains the NEWER mod binaries off the goggles while downgrading only core/runtime. | Platform from OLD site bundle; mods kept from NEWER goggles install. | **No**, but mods are not downgraded with the platform. | **FAIL — same root cause as BLOCKER-1a**. |
| **"Reinstall without this one"** (`Overview.svelte:71,172`) | `without(_id)` ignores `_id` (same as upstream) and opens `<MarketplaceInstall />`. User manually unticks the crashing mod (`toggleLocalItem` → `remove`), previews, and installs permanently. | Platform from site bundle; remaining mods from goggles via `readLocal`. | **No**. | **PASS** (modulo manual untick, same as upstream). |
| **Goggles with upstream marketplace mods (`mod.release` set)** | `ModCatalog.svelte:164-183` emits **both** `{ kind: "local" }` (unchecked, because `!mod.local`) AND `{ kind: "installed" }` (checked, because `!(mod.local && ...)` is `true` and `permitted = []`). If the user clicks *"ดูก่อนติดตั้ง"* without manually hunting down and ticking every duplicate local card, `planMarketplace:367-369` puts every `mod.release` mod in `retained` and calls `fetchInstalledMods(..., readExact)` → `downloadBrowserMod` → `https://api.tinkerglass.org`! | **`https://api.tinkerglass.org` (reinstalls upstream English builds!)** or fails offline. | **YES!** | **FAIL — BLOCKER-1b**. |
| **Goggles with legacy mods (`!mod.release && !mod.local`)** | `MarketplaceInstall.svelte:204-210` says legacy mods are paired and preselected to migrate. `ModCatalog.svelte:170-172` hides the `installed` card for mods present in `localMods`, leaving only the `{ kind: "local" }` card. Because `ModCatalog.svelte:265` skips `item.kind !== "remote"`, it is NOT preselected; `localActive(id)` is `false` (no `mod.local`), so the card shows **unchecked** with `"จะถูกลบออก"`, while `remove = []`. Clicking *"ดูก่อนติดตั้ง"* hits `host/core/src/mod/plan.ts:366` and throws `"legacy mods need an explicit repository or removal: ..."`. | Fails during preview before install. | **No**. | **FAIL — MAJOR-2**. |

### Does `planMarketplace` / `localBuildRelease` / `localPlatformBundle` do the right thing for persistent bundle-local installs?

- **`localPlatformBundle(bundle)`** (`host/core/src/mod/plan.ts:131-143`): Correctly extracts `runtime.files` + `core.*` mods.
- **`localBuildRelease(bundle, mod)`** (`host/core/src/mod/plan.ts:145-206`): Correctly reconstructs the canonical `ModRelease` archive from `mods/<id>/release.json` + native/panel/image files built by `host/cli/src/build.ts:384-415`, verifies the canonical `sha256`, manifest equality, and exact file list.
- **What is recorded on the goggles**: `composeLocalMods` (`host/core/src/mod/compose.ts:83-92`) writes `mods/<id>/release.json` with `{ schema: 1, local: true, sha256, mod: <ModReleaseMeta> }`, plus native files, unpacked `panel/index.html`, and `images/`. All files are hash-indexed in `index`.
- **On the next connect**: `readInstalledModsFrom` (`host/core/src/mod/installed.ts:128-173`) validates every file hash against the index and populates `mod.local = { sha256, meta, images? }` with `mod.release = null`. `ModCard.svelte:33` detects `installed.local.meta.panel` and renders `<ExternalPanel>` from the goggles' indexed panel files (`readInstalledPanel`), requiring no upstream fetch.
- **On the next update**: **Broken** (see BLOCKER-1a above) — because `selectedLocal` is `[]`, `planMarketplace` reads the old `mod.local` back off the goggles instead of replacing it with `localBuildRelease(bundle, mod)`. Note that if `localBuildRelease(bundle, mod)` *is* passed to `planMarketplace`, line 381 (`mod.local?.sha256 === local.sha256 ? "keep" : mod.release ? "replace-source" : mod.local ? "update" : "migrate"`) **already** produces the exact right action (`keep` when unchanged, `update` when changed, `replace-source` for upstream mods, `migrate` for legacy mods).

### Is anything in `app.svelte.ts` still DEV-only that this path needs?

Checked every `import.meta.env.DEV` reference in `host/web/src`:
- **`liveBundle`** (`app.svelte.ts:674,723-727`): DEV-only (`import.meta.env.DEV && import.meta.env.VITE_TG_LIVE_BUNDLE`). Not needed for `OWN_MODS` — static builds fall into `else { bundle = await this.loadBundle(); }` (line 680), which fetches `bundle/tinkerglass.zip` and checks `BUNDLE_SHA256`.
- **`checkLocalRevision`** (`app.svelte.ts:729-736,758,791`): Clean no-op when `preview.bundleRevision` is `undefined` (line 730). Not needed for `OWN_MODS` because `BUNDLE_SHA256` already pins the static bundle.
- **`readLocal`** (`app.svelte.ts:710-714`): Not DEV-only — checks `!allowUntrusted && !localModIds.includes(mod.id)`, which passes for all bundled mods because `localModIds` is populated under `OWN_MODS`.
- **`ExternalPanel.svelte:38`** (`liveMods`): DEV-only; not needed for `OWN_MODS` because panels are read from the goggles via `app.installedPanel`.

---

## 2. New Risks from the Change

1. **Relaxing "local previews are only valid for temporary installs" under `OWN_MODS`**:
   - **Safe for a proper `--with-mods` static build**: `host/cli/src/web.ts:260` copies the bundle before `vite build`, `vite.config.ts:17-18,45` bakes its SHA-256 into `VITE_TG_BUNDLE_SHA256`, `loadBundle()` (`app.svelte.ts:210`) verifies `sha256Hex(zip) === BUNDLE_SHA256`, `localBuildRelease()` verifies every mod's internal SHA-256 and file list, and `makePlan()` enforces schema 3, SDK, firmware, dependency/conflict, and device-limit checks. Unlike the dev server's mutable `./mods-external`, an `OWN_MODS` bundle is immutable and pinned to the site build.
   - **Small env-leak hardening gap (MINOR-1)**: `host/cli/src/web.ts:220` copies `{ ...process.env }` without clearing `VITE_TZ_OWN_MODS` or `VITE_TG_LOCAL_MODS` when `!withMods`. If `VITE_TZ_OWN_MODS=1` is exported in a developer's shell when running `tg web` (dev server) or `tg web --build` (default core-only build), it leaks `OWN_MODS = true` into a dev server (relaxing the temporary-only guard for mutable `./mods-external` mods) or into a core-only build (emptying the catalog).
2. **Default build (no `--with-mods`) and dev server**:
   - Aside from the `process.env.VITE_TZ_OWN_MODS` inheritance caveat above, default static builds (`OWN_MODS === false`, `DEV === false`) and the dev server (`OWN_MODS === false`, `DEV === true`) execute identical logic to before `8a71ea3`. (Cosmetic only: on the dev server with `./mods-external`, `local` labels now read `"มากับเว็บนี้"` instead of `"ในเครื่อง"`.)
3. **Mods pages (`routes/mods`, `routes/mod/...`) with `OWN_MODS`**:
   - `/mods` (`routes/mods/+page.svelte`): Loads `bundle/tinkerglass.zip` from own origin, skips `listKnownMods()` (**no request to `api.tinkerglass.org`**), and lists the 8 bundled mods. **However**, clicking any mod name is broken (always opens `aircraft_list` — see **MAJOR-1**), and the page still shows `"คลัง mod"` and marketplace-specific text/filters (see **MINOR-2**).
   - `/mod/local/[[dir]]`: Reads from `app.loadBundle()` (**no upstream request**), broken for 7 of 8 mods due to `directory: ""` (**MAJOR-1**).
   - `/mod/installed/[id]`: Linked from `ModCard.svelte:109` on Overview; reads from goggles + `app.bundle` (**no upstream request**).
   - `/mod/[host]/[owner]/[repo]` and `/mod/[host]/[owner]/[repo]/[tag]`: Not linked anywhere in the `OWN_MODS` UI, but if visited directly by URL, `ModDetail.svelte:49` passes `listKnownMods` unconditionally and **still fetches `https://api.tinkerglass.org`** (plus attestations via `<ModAttestations>`).

---

## 3. Verification of Round 1 Fixes (`b2d2e27`)

- **MAJOR-1 (`host/web/src/routes/+page.svelte:9`)**: **FIXED.** Now reads `"ดูภาพจาก VTX analog 5.8 GHz บน DJI Goggles 3 ด้วย mod Analog FPV (ติ๊กเลือก Analog FPV ตอนติดตั้งในหน้าแอป)"` — accurate and clear.
- **MAJOR-2 (`host/web/src/lib/core-th.ts:23,35`)**: **FIXED.** Now reads `"เริ่มติดกัน ${...} ครั้งแล้วเกิดปัญหาก่อนครบ ${device.limits.health_check_s} วินาที..."` — unambiguous, natural Thai; conditions in `bootStartPauseTh` still match `host/core/src/bootstart.ts` exactly.
- **MAJOR-3 (`host/web/src/lib/pwa.ts:49-50`, `host/web/test/pwa.test.ts:32`, `host/web/test/site.test.ts:98`, `host/web/src/routes/app/+page.svelte:4-5,69,72-74,82`)**: **FIXED** (with a small edge case in **MINOR-3**).
  - PWA manifest now uses `name: "TinkerGlass Mod Tangzlol_FPV"` and `short_name: "TG Tangzlol"`, matching tests updated.
  - CLI fallback uses `FORK_REPO_URL || REPO_URL`, and when `FORK_REPO_URL` is unset displays: `"คำสั่งด้านล่างติดตั้ง tinkerglass ต้นฉบับ (ภาษาอังกฤษ ไม่มี mod ของรุ่นนี้) เพราะ source ของรุ่นนี้ยังไม่ได้เผยแพร่"` — clear, accurate, plain Thai.
- **MINORs taken in `b2d2e27`**:
  - Mixed-language credits (`+layout.svelte:129-130`, `about/+page.svelte:32`): **FIXED.**
  - `app.svelte.ts:916` timeout message (`"แว่นไม่ตอบภายใน 10 วินาที"`): **FIXED.**
  - Unused `tap` variable removed (`Connect.svelte:11`), glossary `"เปิดเครื่อง"` → `"เปิดแว่น"` (`Connect.svelte:33`, `+page.svelte:15,114`), missing separator in `Install.svelte:135`: **FIXED.**
  - `site.test.ts:75` `TG_SITE_MODS === "1"` skip & `host/cli/src/web.ts:272` `VITE_TZ_REPO` build warning: **FIXED.**
  - `"มากับเว็บนี้"` wording (`AvailableMod.svelte:54`, `ModCatalog.svelte:413`, `ModReview.svelte:20,72,74`, `mod-catalog.ts:29`): Natural, clear Thai for a `--with-mods` site. Small glitch left in `ModReview.svelte:72` where `Current` / retained site mods still show `"ไฟล์ ZIP ในเครื่องนี้"` (see **MINOR-2**).

---

## 4. Analysis of First-Attempt "ADB did not answer" During Update

- **Verified by git diff**: Between upstream base `ccec4240` and `b2d2e27`, there are **zero logic changes** to `device/runtime/`, `host/core/src/install.ts`, `host/core/src/usb.ts`, `host/core/src/link.ts`, `host/web/src/lib/webadb.ts` (only Thai error strings changed), or the USB/ADB/control-link/reconnect methods in `host/web/src/lib/app.svelte.ts`.
- **Plausible mechanism in the code**:
  1. In test (a), the permanent install switched the goggles into tinkerglass USB mode (`install.ts:222-231`), and at the end of `app.install()`, `withAdb`'s `finally` (`app.svelte.ts:329-330`) called `releaseAdb()`, closing the ADB session and opening the control link on control 0.
  2. In test (b), reconnecting to the `b2d2e27` site connected over the control link (`tryLink()`, `app.svelte.ts:363,401-423`) with `this.dev === null`. Previewing also used the control link (`link.readWhole`).
  3. Clicking *"ติดตั้งตามรายการนี้"* called `app.install()` → `withAdb()` (`app.svelte.ts:316-323`) → `WebAdbDevice.connect(false, this.usb)` → `open(d)` (`webadb.ts:66-86`) **before** `install()` ran (which is why nothing on the goggles changed).
  4. `open(d)` hit the exact upstream quirk documented at `webadb.ts:72-74` (after a previous ADB session was closed, `adbd` can leave the next `CNXN` unanswered until closed/reset). On the first attempt, both 5 s `handshake()` tries timed out (with `d.raw.close()` + `clearHalt()` in between, `webadb.ts:75-78`, and another `d.raw.close()` at line 83), throwing the translated `"ADB ของแว่นไม่ตอบ..."` error. Having closed and cleared halts on the device left it clean for the second attempt, which succeeded.
- **Conclusion**: Upstream hardware/WebUSB/adbd quirk, **not caused by the developer's changes**.

---

## 5. Findings by Severity

### BLOCKER

#### [BLOCKER-1a] Updates (and downgrades) on a `--with-mods` site never update bundled mods — old mod binaries are copied back off the goggles
- **Locations**:
  - `host/web/src/lib/app.svelte.ts:139-152,661-715`
  - `host/web/src/lib/components/MarketplaceInstall.svelte:25,140-158`
  - `host/web/src/lib/components/ModCatalog.svelte:112-119,203-216,531`
  - `host/core/src/mod/plan.ts:364-370,381`
- **What is wrong**:
  1. `app.update` (`app.svelte.ts:139-144`) and `app.downgrade` (`app.svelte.ts:147-152`) call `platformUpdateFor` / `platformDowngradeFor` whenever any non-core mod is installed, ignoring all bundled non-core mods. A new site build that updates `mods/analog` (without bumping `package.json` version) offers no update at all.
  2. Even when the platform version *does* change (e.g. `8a71ea3` → `b2d2e27`, or a future release with Analog FPV latency fixes or Thai `device/lib/ui/draw.c` fixes compiled into `analog`/`background`/`osd_fonts`/`pcdisplay`/`sounds`), clicking *"ดูรายละเอียดรุ่นใหม่"* opens `<MarketplaceInstall />` with `selectedLocal = []`. Every installed mod appears checked (`localActive(id)` is `true`) and its dropdown even displays the new bundle's version (`ModCatalog.svelte:531`). Yet when the user clicks *"ดูก่อนติดตั้ง"*, `localIds` is `[]`, so `planMarketplace:364-370` puts every installed mod in `retained` and calls `retainedLocalMods` → `readInstalledLocalMod`, **reading the old mod binaries back off the goggles** and showing *"ไม่เปลี่ยน (mod N ตัว)"*. The only way a user could get the updated bundled mods is by manually unchecking and re-checking every installed mod.
- **Suggested fix**:
  1. In `host/web/src/lib/app.svelte.ts:705-715` (`previewMarketplace`): when `OWN_MODS` is `true`, compute `effectiveLocalIds` as the union of `localIds` and every `mod.id` in `snapshot?.mods` that is in `localModIds`, not in `remove`, not in `selections`, and not in `files`. Build `localBuildRelease(bundle, mod)` for every ID in `effectiveLocalIds` (and set `localBuild: effectiveLocalIds.length > 0`). In `host/core/src/mod/plan.ts:381`, `planMarketplace` already compares `mod.local?.sha256 === local.sha256`: unchanged bundled mods will automatically show `keep`, while any mod whose binary/manifest/panel changed in the new site bundle will automatically show `update` and install from the new site bundle.
  2. In `host/web/src/lib/app.svelte.ts:139-152`: when `OWN_MODS` is `true`, use `updateFor` / `downgradeFor` (or also check `mod.local?.sha256` against the site bundle's `mods/<id>/release.json` `sha256`) so updates to bundled mods are detected and surfaced on `Overview`.

#### [BLOCKER-1b] Goggles already carrying upstream `tinkerglass.org` marketplace mods (`mod.release` set) show duplicate cards and still fetch/reinstall upstream English builds from `https://api.tinkerglass.org`
- **Locations**:
  - `host/web/src/lib/components/ModCatalog.svelte:112-119,164-183`
  - `host/web/src/lib/app.svelte.ts:690-691,705-715`
  - `host/core/src/mod/plan.ts:364-369`
- **What is wrong**:
  1. When `OWN_MODS` is `true`, `permitted` is `[]`. For any installed mod with `mod.release` set (e.g. from official `tinkerglass.org`), `ModCatalog.svelte:164-166` emits a `{ kind: "local" }` card (unchecked, because `localActive(id)` requires `!!mod.local`), AND `ModCatalog.svelte:173` (`!(mod.local && localMods.some(...)) && !permitted.some(...)`) evaluates `true` and emits a second `{ kind: "installed" }` card (checked!). Every upstream-installed mod appears **twice** in the list.
  2. If the user clicks *"ดูก่อนติดตั้ง"* without manually ticking every unchecked duplicate local card, `planMarketplace:367-369` keeps all `mod.release` mods in `retained` and calls `fetchInstalledMods(..., readExact)` → `downloadBrowserMod` (`mod-proxy.ts:48-63`), which **fetches `https://api.tinkerglass.org` and reinstalls the upstream English builds** (or fails offline).
- **Suggested fix**:
  1. In `ModCatalog.svelte:167-183`: when `OWN_MODS` is `true`, exclude any installed mod whose `id` is present in `localMods` (`!localMods.some((item) => item.id === mod.id)`), regardless of whether it was installed as `mod.local`, `mod.release`, or legacy.
  2. In `ModCatalog.svelte:112-119`: when `OWN_MODS` is `true`, let `localActive(id)` match any installed mod with that `id` (`installed.some((mod) => mod.id === id && (OWN_MODS || !!mod.local))` && `!removed.includes(id)` && ...).
  3. Combined with the `previewMarketplace` fix in **BLOCKER-1a**, `planMarketplace:381` will automatically replace matching upstream `mod.release` mods with this site's bundled builds (`action: "replace-source"`) with zero requests to `api.tinkerglass.org`.
  4. For any third-party `mod.release` mod whose `id` is *not* in `localModIds`, decide whether `OWN_MODS` should disallow keeping it (asking the user to untick/remove it, preserving strict zero-upstream isolation) or explicitly note that keeping a non-bundled marketplace mod downloads it from `api.tinkerglass.org`.

#### [BLOCKER-2] AGPL-3.0-or-later Corresponding Source (known, still open until publish)
- **Locations**: `host/web/src/lib/site.ts:36`, `host/cli/src/web.ts:272`, `host/web/src/routes/about/+page.svelte:47`, `host/web/src/routes/+layout.svelte:111,128`, `host/web/src/routes/+page.svelte:39`.
- **Status**: Still open until the Owner publishes the fork's Git repository at the **exact commit deployed** (matching `{VERSION}` in the footer and `tinkerglass.zip`, including `LICENSE`, `NOTICE`, `THIRD-PARTY-NOTICES`, fonts, and build scripts) and builds with `VITE_TZ_REPO=<public fork URL>`.
- **Anything else needed for AGPL compliance?**: No other AGPL blocker. `NOTICE` carries the fork modification notice and year (`2026`, AGPL §5(a)), toolya's §7(b) attribution (`toolya — https://toolya.dev`) is in `/about` and footer, `OFL.txt` + `OFL-NotoSansThai.txt` are packaged into `tinkerglass.zip` (`build.ts:283`), and the PWA manifest now names the fork (`pwa.ts:49-50`). Two nice-to-have polish items: point `+layout.svelte:128`'s `LICENSE` link to `{FORK_REPO_URL || REPO_URL}/blob/main/LICENSE` and change `-` to em-dash `—` in `+layout.svelte:130` to match `NOTICE:21` verbatim.

---

### MAJOR

#### [MAJOR-1] Every mod detail link on `/mods` and `/app/install` opens `aircraft_list`
- **Locations**:
  - `host/cli/src/web.ts:269`
  - `host/web/src/lib/components/ModCatalog.svelte:534-539`
  - `host/web/src/routes/mod/local/[[dir]]/+page.svelte:6`
  - `host/web/src/lib/mod-details.ts:47-54`
- **What is wrong**:
  - `host/cli/src/web.ts:269` builds `VITE_TG_LOCAL_MODS` with `directory: ""` for all 8 bundled mods.
  - `ModCatalog.svelte:534-539` therefore links every single mod card to `/mod/local` (empty `dir`).
  - `mod-details.ts:48` looks up `deps.locals.find((item) => item.directory === target.directory)`, which always matches index 0 (`aircraft_list`). Clicking **Analog FPV**, **Background**, **PC Display**, **OSD Fonts**, **Network**, **Screen Cast**, or **Sounds** on `/mods` or `/app/install` always displays **Aircraft List**.
- **Suggested fix**: Change `host/cli/src/web.ts:269` to:
  ```ts
  env.VITE_TG_LOCAL_MODS = JSON.stringify(own.map(({ manifest }) => ({ id: manifest.id, directory: manifest.id })));
  ```
  `manifest.id` (`^[a-z][a-z0-9_]{1,31}$`) passes `checkTarget` (`mod-details.ts:75`), matches `vite.config.ts:33` (`_redirects`) and `host/cli/src/web.ts:184` (`staticServer`), and resolves uniquely per mod.

#### [MAJOR-2] Legacy mods (`!mod.release && !mod.local`) display as unchecked "will be removed" yet crash preview
- **Locations**:
  - `host/web/src/lib/components/MarketplaceInstall.svelte:204-210`
  - `host/web/src/lib/components/ModCatalog.svelte:112-119,170-172,260-274,297-298`
  - `host/core/src/mod/plan.ts:365-366`
- **What is wrong**:
  - For a legacy mod whose `id` exists in `localMods`, `ModCatalog.svelte:170-172` hides the `installed` card and renders only the `local` card.
  - Because `ModCatalog.svelte:265` skips `item.kind !== "remote"`, it is not preselected; `localActive(id)` is `false` (no `mod.local`), so the card renders unchecked with `"จะถูกลบออก"`, contradicting the banner at `MarketplaceInstall.svelte:205-208`.
  - Meanwhile `remove` is `[]`, so clicking *"ดูก่อนติดตั้ง"* crashes in `host/core/src/mod/plan.ts:366` with the untranslated error `"legacy mods need an explicit repository or removal: ..."`. To remove it, the user must tick it and then untick it again.
- **Suggested fix**: Solved automatically by the unified `OWN_MODS` fix in **BLOCKER-1a** & **BLOCKER-1b** (treating installed legacy mods with a matching bundled `id` as active/checked so they migrate via `localBuildRelease`, and unticking adds them to `remove`). Also update `MarketplaceInstall.svelte:205-208` and `AvailableMod.svelte:75` when `OWN_MODS` so they refer to `"รุ่นที่มากับเว็บนี้"` rather than `"คลัง mod"`.

#### [MAJOR-3] Clean first install preselects zero mods
- **Locations**:
  - `host/web/src/lib/components/Install.svelte:49-51`
  - `host/web/src/lib/components/MarketplaceInstall.svelte:220-221`
  - `host/web/src/lib/components/ModCatalog.svelte:276-290`
- **What is wrong**:
  - Because `localModIds.length` is 8, `Install.svelte:49` now routes even clean goggles to `<MarketplaceInstall />` (not tested on hardware in round 2).
  - `MarketplaceInstall.svelte:221` passes `recommended={app.status?.installed ? [] : DEFAULT_MODS}`, but `ModCatalog.svelte:281` only acts on `item.kind === "remote"`. Every mod on an `OWN_MODS` site is `item.kind === "local"`, so **zero mods are ticked on clean goggles**. A tester who connects clean goggles and clicks *"ดูก่อนติดตั้ง"* → *"ติดตั้งตามรายการนี้"* installs core-only (0 mods).
- **Suggested fix**: In `ModCatalog.svelte:276-290`, when `OWN_MODS && onselectLocal && !installed.length && recommended.length` (or pass a `recommendedLocal` list from `MarketplaceInstall`), preselect the site's default bundled mods once on first load (e.g. `item.mod.manifest?.default` — plus `"analog"` if desired for this fork, or matching `DEFAULT_MODS` IDs `analog`, `osd_fonts`, `background`, `sounds`).

---

### MINOR

#### [MINOR-1] `host/cli/src/web.ts` inherits stray `VITE_TZ_OWN_MODS` / `VITE_TG_LOCAL_MODS` from `process.env`
- **Locations**: `host/cli/src/web.ts:220,261-273`, `host/web/src/lib/site.ts:35`
- **What is wrong**: When `!withMods` (default `--build` or dev server), `web.ts` does not delete `env.VITE_TZ_OWN_MODS` or `env.VITE_TG_LOCAL_MODS`. If `VITE_TZ_OWN_MODS=1` is set in the caller's shell environment, it leaks into non-`--with-mods` builds or the dev server.
- **Suggested fix**: In `host/cli/src/web.ts` when `!withMods`, `delete env.VITE_TZ_OWN_MODS; if (staticBuild) delete env.VITE_TG_LOCAL_MODS;`. In `host/web/src/lib/site.ts:35`, also guard with `!import.meta.env.DEV && !!BUNDLE_SHA256 && import.meta.env.VITE_TZ_OWN_MODS === "1"`.

#### [MINOR-2] Stale marketplace wording/controls on `OWN_MODS` pages and mislabelled `Current`/retained source in `ModReview`
- **Locations**:
  - `host/web/src/routes/mods/+page.svelte:29,32` (says `"คลัง mod"` instead of `"mod ของรุ่นนี้"` when `OWN_MODS`)
  - `host/web/src/lib/components/ModCatalog.svelte:392-395` (says `"mod แต่ละตัวอยู่ใน repository ของตัวเอง ปกติจะแสดงเฉพาะ mod จากองค์กร tinkerglass-org..."` even when `OWN_MODS` is true and only bundled mods are listed)
  - `host/web/src/lib/components/ModCatalog.svelte:408-452` (marketplace-only filters `"ออนไลน์"`, `"มีรุ่นใหม่"`, `"ความน่าเชื่อถือ"` and sort options `"ดาว"`, `"ยอดดาวน์โหลด"`, `"การรับรอง"` do nothing under `OWN_MODS`)
  - `host/web/src/lib/components/ModReview.svelte:71-72` (`item.label === "Planned" && localIds.includes(change.id) ? "มากับเว็บนี้" : "ไฟล์ ZIP ในเครื่องนี้"` labels `Current` and retained bundled mods as `"ไฟล์ ZIP ในเครื่องนี้"` inside `<details>แหล่งที่มาและการตรวจสอบ</details>`)
- **Suggested fix**: Gate the `/mods` heading and `ModCatalog` intro/marketplace-only filters on `OWN_MODS`, and in `ModReview.svelte:72` show `"มากับเว็บนี้"` when `OWN_MODS && localModIds.includes(change.id)` (or when `localIds.includes(change.id)`).

#### [MINOR-3] `cliRepo` trailing slash / `.git` edge case on unsupported-browser fallback
- **Location**: `host/web/src/routes/app/+page.svelte:5,74,82`
- **What is wrong**: If `VITE_TZ_REPO` ends with `/` (e.g. `https://github.com/owner/repo/`), `cliRepo.split("/").pop()` is `""` (renders bare `cd `) and `{cliRepo}/blob/main/docs/dev.md` has `//blob/...`; if it ends with `.git`, both `cd` and the `/blob/main/docs/dev.md` URL break.
- **Suggested fix**: `const cliRepo = (FORK_REPO_URL || REPO_URL).replace(/\/+$/, "").replace(/\.git$/, "");`.

---

### NOTE

- **[NOTE-1] Untrusted-mod warning on every `OWN_MODS` review screen**: `host/web/src/lib/mod-review.ts:11` flags every mod with `to.localSha256` as untrusted, so `ModReview.svelte:95-101` always shows *"ตรวจดู mod จากผู้พัฒนาภายนอก — ... ไม่ได้มาจากทีม tinkerglass หรือผู้ดูแลโครงการ"*. This is factually accurate for a fork, just worth knowing so testers are not alarmed.
- **[NOTE-2] Direct `/mod/<host>/<owner>/<repo>` URLs & Developer-mode `<AddRepository />`**: Neither is reachable in normal `OWN_MODS` navigation, but direct visits to `/mod/github.com/...` (`ModDetail.svelte:49`) and pasting a GitHub URL in Developer mode + `allowUntrusted` (`MarketplaceInstall.svelte:246-256`) still query `https://api.tinkerglass.org`.
- **[NOTE-3] Static host URL rewrite for `/mod/local/:dir` and `/mod/installed/:id`**: `vite.config.ts:31-36` generates Cloudflare/Netlify `_redirects`. On `tangzlol-fpv.com/TinkerGlassModTangzlolFPV/`, opening mod details in a new tab (`target="_blank"` from `/app/install`, `AvailableMod.svelte:47`) will 404 unless the web server rewrites `/TinkerGlassModTangzlolFPV/mod/*` to `fallback.html`.
- **[NOTE-4] Unaddressed low-priority Round 1 MINORs**: Dark-mode `.note.info` vs `.note.bad` color similarity (`app.css`), English `trustReason` tooltip (`ModStats.svelte:10`), minor Thai glossary variants (`ลดรุ่น`/`ถอยรุ่น`, `ยังไงก็ติดตั้ง`), and duplicate Windows Zadig box (`Connect.svelte:72-98`) remain open but non-blocking.
- **[NOTE-5] Hardware tests still missing**: Clean first install (now via `<MarketplaceInstall />`), updating when a bundled mod binary actually changed, adding/removing a mod, boot start toggle, and uninstall have not yet been tested on real goggles.

---

## What Was Not Checked or Run

- `npx svelte-check --workspace host/web` — **NOT RUN** (`node_modules` absent in this clone).
- `npx tsx --test "host/web/test/*.test.ts"` — **NOT RUN** (`node_modules` absent in this clone).
- `tg web --build --with-mods` execution and live browser rendering/navigation.
- Real DJI Goggles 3 WebUSB/ADB testing on any install, update, boot-start, or uninstall path.

---

HOLD
