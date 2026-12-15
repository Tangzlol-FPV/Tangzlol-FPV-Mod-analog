# Independent Review Report — Phase 4 Round 1 (`host/web` Thai Web Installer & `--with-mods`)

- **Reviewer**: Antigravity (independent, read-only)
- **Repository**: `C:\Users\thani\tzmod-review\p4r1\repo` (detached at `47c087a`)
- **Reviewed range**: `git diff f27ccb0..47c087a` (4 commits: `46fd03b`, `3376f9d`, `504cd4e`, `47c087a`, 55 files changed) + surrounding `host/web`, `host/cli`, `host/core`, `mods/`, `NOTICE`, `THIRD-PARTY-NOTICES`, `contract/device.json`, `docs/tangzlol/WEB_THAI_STYLE.md`, `device/lib/ui/lang/th.txt`
- **Automated checks**:
  - `npx svelte-check --workspace host/web`: **NOT RUN** (`node_modules` is absent in this clone; nothing installed per review rules)
  - `npx tsx --test "host/web/test/*.test.ts"`: **NOT RUN** (`node_modules` is absent in this clone)
  - Browser visual render / live WebUSB / hardware permanent install: **NOT RUN** (read-only static code review)
  - WCAG 2.1 contrast ratios: **RUN** (computed directly in PowerShell from `host/web/src/app.css` hex tokens)

---

## Executive Summary

The Thai translation itself is **clean and functionally safe**: no keys, IDs, stored `<option>` values, regex targets, protocol strings, storage keys, or device-facing values were broken in `host/web/src`. Safety warnings, Zadig Interface 4 instructions, third-party request isolation, and WCAG AA contrast ratios (4.5:1) are all preserved.

However, **two BLOCKERs prevent putting the site online tonight**:

1. **`--with-mods` only works for a first install on clean goggles**: the recommended **"ลอง" (Try) → "ติดตั้งถาวร" (Install to keep it)** flow, **"เพิ่มหรือลบ mod"** (required even to add Analog FPV after a default install), and updates all route into `<MarketplaceInstall />`, which strips the fork's mods via `localPlatformBundle` and replaces them with **upstream `tinkerglass-org` builds from `https://api.tinkerglass.org`** — silently losing Thai UI in `mods/analog` (`channels`/`quickbar`, which statically compile `device/lib/ui/draw.c` + `lang_th.h`) and the fork's `mods/analog/view/view.c` changes.
2. **AGPL-3.0-or-later Corresponding Source requirement**: deploying publicly with `VITE_TZ_REPO` unset (displaying *"กำลังเตรียมเผยแพร่ ติดต่อ Tangzlol_FPV เพื่อขอรับได้"* on `/about`, hiding the fork repo in the footer, and falling back to upstream `REPO_URL` on `/`) violates AGPL-3.0 §13 (network interaction) and §6(d) (distributed binary bundle `tinkerglass.zip`).

---

## Findings by Severity

### BLOCKER

#### [BLOCKER-1] `--with-mods` breaks after first install: "Try → Install to keep it", "Add or remove mods", and updates replace fork mods with upstream marketplace builds
- **Locations**:
  - `host/cli/src/web.ts:223-225,247,254-258`
  - `host/cli/src/build.ts:296-299,384-415`
  - `host/web/src/lib/components/Install.svelte:49-51`
  - `host/web/src/lib/app.svelte.ts:139-152,682,749-751,763-765`
  - `host/web/src/lib/components/BootStart.svelte:21,34`
  - `host/web/src/lib/components/Overview.svelte:71-82,172,188,261,281`
  - `host/web/src/lib/components/ModCatalog.svelte:258-273`
  - `mods/analog/mod.json:18,38-39`
- **What happens**:
  1. `tg web --build --with-mods` calls `build(ROOT, { coreOnly: false })`. In `host/cli/src/build.ts:384-414`, every non-core mod is packaged with `composeLocalMods` (`release.json` with `local: true`, no marketplace `release` identity).
  2. On **clean goggles** (`status.mods` has no non-core mods), `Install.svelte:49-51` evaluates false and renders the bundled installer (`{:else}`), installing the fork's core and bundled mods directly from `static/bundle/tinkerglass.zip`. (This is why the Owner's temporary "try" install on clean goggles worked.)
  3. As soon as **any non-core mod is installed or running in RAM**, `app.status?.mods?.some((mod) => mod.kind !== "core")` is **`true`**. Every subsequent install action routes straight to `<MarketplaceInstall />`:
     - Clicking **"ติดตั้งถาวร"** in `BootStart.svelte:21,34` right after trying the fork (the exact path encouraged by the landing page).
     - Clicking **"เพิ่มหรือลบ mod"** in `Overview.svelte:261,281` (e.g., to add Analog FPV, which has `"default": false` in `mods/analog/mod.json:18` and is unchecked on first install!).
     - Clicking **"ดูรายละเอียดรุ่นใหม่"** / **"ดูรายละเอียดการลดรุ่น"** (`Overview.svelte:74,80,188,225`) or **"ติดตั้งใหม่โดยไม่มีตัวนี้"** (`Overview.svelte:71,172`).
     - Connecting goggles that already have upstream tinkerglass or a previous fork version installed.
  4. Even if `Install.svelte:49` were bypassed, `app.svelte.ts:749-751` (`if (endsTry && !confirmed?.snapshot?.ram)`) and `app.svelte.ts:763-765` (`else if (snapshot?.mods.length)`) explicitly throw errors rejecting any non-marketplace install when a RAM try or any installed mod is present.
  5. Inside `<MarketplaceInstall />`, in a production static build `localModIds` is `[]` (`app.svelte.ts:41-43`) and `allowUntrusted` is `false`. Every fork-installed mod has `mod.local` set (`mod.release === null`), so `ModCatalog.svelte` puts all of them into `localUntrustedIds` and **`ModCatalog.svelte:258-273` automatically preselects upstream `tinkerglass-org` marketplace releases from `https://api.tinkerglass.org` to migrate (overwrite) them**.
  6. When the user clicks **"ดูก่อนติดตั้ง"**, `app.svelte.ts:682` runs `localPlatformBundle(bundle)`, **stripping all fork mods out of the site's bundle** (keeping only `core.*`), and `planMarketplace` downloads upstream mod binaries from `https://api.tinkerglass.org`.
  7. Because `device/lib/ui/draw.c` + `lang_th.h` is **statically compiled into every mod that declares `"use": ["ui"]`** (`host/cli/src/build.ts:296-299`), including `mods/analog`'s `channels` and `quickbar` (`mods/analog/mod.json:38-39`), installing upstream `analog` **silently removes Thai UI from Analog's channel list and quick bar AND removes the fork's `mods/analog/view/view.c` changes**. Any bundled mod not hosted on the upstream marketplace cannot be kept without enabling Developer mode + untrusted mods, and no bundled fork mod can be added once anything is installed without uninstalling first.
  8. Furthermore, `app.svelte.ts:139-152` uses `platformUpdateFor` / `platformDowngradeFor` when non-core mods are installed, so updates to fork-bundled mods (without a platform version bump) will not be offered; and offline installation fails on all post-install flows because `<MarketplaceInstall />` requires network access to `https://api.tinkerglass.org`.
- **Recommendation**:
  - In a `--with-mods` build (e.g., detected by the bundle carrying non-core mods, or an explicit `VITE_TZ_BUNDLED_ONLY` / bundle-mode flag), keep `Install.svelte` on the bundled installer for clean installs, Try → Permanent installs (`endsTry`), Add/Remove mods, and bundled updates (`updateFor` instead of `platformUpdateFor`), and allow `app.install` to handle `endsTry` and `reinstall` from the site's own full bundle (without requiring `opts.marketplace`).
  - If the fork does not intend to mix upstream English marketplace mods into this site, either gate `<MarketplaceInstall />` behind an explicit opt-in or clearly warn before switching to upstream marketplace builds.
  - Also test both **clean → permanent install** AND **clean → try → "ติดตั้งถาวร"** AND **"เพิ่มหรือลบ mod" (add `analog`)** on real goggles before going public.

#### [BLOCKER-2] AGPL-3.0-or-later source availability: site cannot go public with `VITE_TZ_REPO` unset
- **Locations**:
  - `host/web/src/lib/site.ts:32-33`
  - `host/web/src/routes/about/+page.svelte:64-65`
  - `host/web/src/routes/+layout.svelte:111,128`
  - `host/web/src/routes/+page.svelte:44`
- **What happens**:
  - This site deploys a modified AGPL-3.0-or-later web application over a network (**AGPL-3.0 §13**) AND serves a downloadable binary bundle (`static/bundle/tinkerglass.zip`) containing compiled AGPL-3.0, GPL-3.0, MIT, and SIL OFL works (**AGPL-3.0 §6(d)**).
  - AGPL-3.0 §13 requires prominently offering all remote network users access to the **Corresponding Source** of the modified version from a network server at no charge; §6(d) requires equivalent public network access to the Corresponding Source for conveyed object code.
  - When `VITE_TZ_REPO` is unset:
    - `about/+page.svelte:64` prints *"กำลังเตรียมเผยแพร่ ติดต่อ Tangzlol_FPV เพื่อขอรับได้"* ("being prepared, contact Tangzlol_FPV to request"), which does **not** satisfy AGPL-3.0 §13 or §6(d) for a public site.
    - `+layout.svelte:111` hides the fork source link in the footer completely.
    - `+page.svelte:44` falls back to `REPO_URL` (`https://github.com/tinkerglass-org/tinkerglass`), silently linking "โอเพนซอร์ส" to upstream source that lacks this fork's modifications.
- **Recommendation**:
  - Publish the fork's Git repository (at the exact commit deployed, including `LICENSE`, `NOTICE`, `THIRD-PARTY-NOTICES`, and all modified code/fonts) publicly **before** uploading the site.
  - Build with `VITE_TZ_REPO=<public fork repo URL>` set (consider failing a production `--with-mods` build if `VITE_TZ_REPO` is empty, or at minimum verify it is rendered in `/` hero, footer, and `/about`).

---

### MAJOR

#### [MAJOR-1] Landing page tells users to install Analog FPV from "หน้า Mod" (`/mods`), which is a read-only upstream catalog with no install button
- **Location**: `host/web/src/routes/+page.svelte:15`
  - Current: `{ icon: "image", title: "รับภาพ analog", text: "ดูภาพจาก VTX analog 5.8 GHz บน DJI Goggles 3 ด้วย mod analog ของ tinkerglass (เลือกติดตั้งในหน้า Mod)" }`
- **Problem**: The header nav item `"Mod"` (`+layout.svelte:90`) links to `/mods`, which is a **read-only browse page** fetching upstream `https://api.tinkerglass.org` with no install button. Meanwhile `mods/analog/mod.json:18` has `"default": false`, so a pilot installing via `/app` will not get Analog FPV unless they tick it during install in `/app`. Directing them to `(เลือกติดตั้งในหน้า Mod)` sends them to a dead end (and to upstream metadata).
- **Suggested wording**: `"ดูภาพจาก VTX analog 5.8 GHz บน DJI Goggles 3 ด้วย mod Analog FPV (ติ๊กเลือก Analog FPV ตอนติดตั้งในหน้าแอป)"` (and consider whether `analog` should be `"default": true` in this fork or highlighted in `Install.svelte`).

#### [MAJOR-2] Boot-start auto-pause safety text in `core-th.ts` reads backwards/ambiguous in Thai
- **Locations**: `host/web/src/lib/core-th.ts:23` and `host/web/src/lib/core-th.ts:35`
  - Current: `` `เริ่มติดกัน ${...} ครั้งแล้วทำงานไม่ถึง ${device.limits.health_check_s} วินาทีโดยไม่มีปัญหา` ``
  - English source (`host/core/src/bootstart.ts:24,56`): `two starts in a row failed to run 35 s without trouble`
- **Problem**: In Thai, `"ทำงานไม่ถึง 35 วินาทีโดยไม่มีปัญหา"` attaches `"โดยไม่มีปัญหา"` ("without trouble") to `"ทำงานไม่ถึง 35 วินาที"` rather than negating it — it reads as *"started 2 times in a row and ran under 35 s without any problem"*, which sounds like a **good** run rather than a crash/failure! Because this explains the boot-loop protection safety trigger, the wording should be completely unambiguous.
- **Suggested wording**:
  - Line 23: `` `เริ่มติดกัน ${device.limits.boot_attempts_max} ครั้งแล้วเกิดปัญหาก่อนครบ ${device.limits.health_check_s} วินาที (ล่ม ค้าง หรือไฟดับ/ปิดแว่นในช่วงนั้น)` ``
  - Line 35: `` `เริ่มติดกัน ${s.attempts} ครั้งแล้วเกิดปัญหาก่อนครบ ${device.limits.health_check_s} วินาที` ``

#### [MAJOR-3] Installed PWA manifest names itself upstream `"tinkerglass"`, and CLI fallback clones upstream repo
- **Locations**:
  - `host/web/src/lib/pwa.ts:48-49` (and tests `host/web/test/pwa.test.ts:32`, `host/web/test/site.test.ts:96`)
  - `host/web/src/routes/app/+page.svelte:67-79`
- **Problem**:
  1. `webManifest()` returns `name: "tinkerglass"` and `short_name: "tinkerglass"`. If a tester installs this fork site as a PWA on Windows/Android, the app icon on their desktop/home screen is titled `"tinkerglass"` — indistinguishable from official tinkerglass, weakening AGPL §5(a) modified-version notice clarity.
  2. On unsupported browsers (Safari/Firefox/iOS), `routes/app/+page.svelte:67-79` instructs users to `git clone https://github.com/tinkerglass-org/tinkerglass` and `./tg install`, which installs **upstream English tinkerglass**, not this Thai fork (without warning that it is upstream).
- **Recommendation**:
  - Update `webManifest` production `name` / `short_name` to identify the fork (e.g. `FORK_NAME` / `"TG Tangzlol"`) and update `pwa.test.ts` and `site.test.ts` accordingly.
  - In `routes/app/+page.svelte:67-79`, use `FORK_REPO_URL` when set (or note explicitly when linking to upstream `tinkerglass`).

---

### MINOR

#### [MINOR-1] Red `--accent` vs `--bad` (errors) are visually confusable — especially in dark mode and warning dialogs
- **Locations**: `host/web/src/app.css:17-28,51-62,122-129,154-157`, `host/web/src/lib/components/FirmwareDialog.svelte:44-45`
- **Details**:
  - All WCAG AA contrast pairs pass 4.5:1 (see Section 7 table below).
  - However, replacing teal `--accent` with red (`#c8141b` light / `#ff7a7d` dark) puts `--accent` in the same red/red-orange hue family as `--bad` (`#b8360f` light / `#ff9470` dark):
    - In **dark mode**, `--accent-soft` (`#3a1a1c`) and `--bad-soft` (`#3a1f1c`) differ by only 5 green units, and `--accent` (`#ff7a7d`) / `--accent-2` (`#ffa48f`) sit right next to `--bad` (`#ff9470`). Neutral informational banners using `.note.info` (`Connect.svelte:31` "ตัดการเชื่อมต่อแล้ว", `Overview.svelte:180` "มีรุ่นใหม่", `MarketplaceInstall.svelte:190`) look nearly identical to `.note.bad` error/crash/root-warning banners!
    - In `FirmwareDialog.svelte:44-45`, the **safe** action (`หยุดแค่นี้`) uses `.primary` (solid red gradient) while the **dangerous** override (`ยังไงก็ติดตั้ง`) uses `.danger` (white/dark surface with vermilion text/border), which can visually read as inverted.
- **Recommendation**: Give `.note.info` a distinct neutral or cool-slate/blue-grey tint (`--info` / `--info-soft`) instead of `--accent-soft`, and visually separate `.danger` (e.g., distinct warning/crimson-outline or dark-red filled destructive styling with icon) from brand `.primary`.

#### [MINOR-2] Untranslated English strings & mixed-language fragments still visible to users
- `host/web/src/routes/+layout.svelte:129-130`: `"ดัดแปลงจาก tinkerglass ซึ่ง based on toolya - https://toolya.dev and natartos"` — English connectors `"based on"` and `"and"` left mid-sentence (and `-` instead of em-dash `—` from `NOTICE`). Better: `"ดัดแปลงจาก tinkerglass ซึ่งพัฒนาต่อจาก toolya — https://toolya.dev และ natartos"`.
- `host/web/src/routes/about/+page.svelte:41`: `"tinkerglass is based on two projects by grom-labs:"` — left in English. Better: `"tinkerglass พัฒนาต่อจากสองโครงการของ grom-labs:"`.
- `host/web/src/lib/components/ModStats.svelte:10`: calls `trustReason(trust, attestations)` from `#core/mod/trust.ts`, which returns English (`"Trusted: ..."` / `"Not trusted: ..."`) inside the Thai tooltip and `aria-label`. Mirror `trustReason` in `core-th.ts`.
- `host/web/src/lib/app.svelte.ts:913`: `throw new Error("no answer within 10 s")` — shown in UI if USB reconnect times out during permanent install/USB switch. Better: `"แว่นไม่ตอบภายใน 10 วินาที"`.
- `host/web/src/lib/mod-proxy.ts`: error strings (`"cannot reach the marketplace"`, `"marketplace: ..."`, `"No non-yanked variants..."`) are untouched and appear in `ErrorNote` if marketplace fetches fail.
- `host/web/src/routes/+layout.svelte:47-60`: preview banner (`SOURCE === "preview"`) remains English (only shown on preview builds).
- `mods/{background,osd_fonts,pcdisplay}/web/Panel.svelte` and `mods/{network,screencast}/web/LegacyPanel.svelte`: mod-owned web panels remain English inside `Overview → Mod`, making `about/+page.svelte:30` (*"หน้าเว็บนี้ทั้งหมด ... จึงมีภาษาไทยครบ"*) slightly overstated.

#### [MINOR-3] Thai phrasing, missing separator, and glossary inconsistencies
- `host/web/src/lib/components/Install.svelte:135`: `"เลือกแล้ว {selected - hidden} จาก {mods.length} บริการจอภาพและเมนูมาพร้อมทุกการติดตั้ง"` — missing classifier/separator after `{mods.length}`, so it reads as *"3 of 7 display services"*. Better: `"เลือกแล้ว {selected - hidden} จาก {mods.length} mod · บริการจอภาพและเมนูจะติดตั้งให้พร้อมกันเสมอ"`.
- `host/web/src/lib/components/FirmwareDialog.svelte:45`: `"ยังไงก็ทำต่อ"` / `"ยังไงก็ติดตั้ง"` — overly casual slang for a firmware warning dialog. Better: `"ทำต่อแม้ยังไม่ทดสอบ"` / `"ติดตั้งต่อแม้ยังไม่ทดสอบ"`.
- `host/web/src/lib/components/Connect.svelte:34` & `host/web/src/routes/+page.svelte:22,115`: uses `"การเริ่มตอนเปิดเครื่อง"` / `"เปิดเครื่อง"` instead of glossary `"เริ่มเองตอนเปิดแว่น"` / `"เปิดแว่น"`.
- `host/web/src/lib/components/MarketplaceInstall.svelte:370`: `"ลองจนกว่าจะปิดแว่น"` vs glossary `"ปิดแล้วเปิดแว่นใหม่"` used in `Install.svelte:132` and `Overview.svelte:202,227`.
- **Three different words for `Downgrade`**: `"ลดรุ่น"` (`app.svelte.ts:213,249`, `Overview.svelte:225,228`, `Working.svelte:26`), `"ถอยรุ่น"` (`ModReview.svelte:15,20`), and `"ถอยกลับไปรุ่นเก่ากว่า"` / `"ถอยกลับรุ่นเก่าแบบถาวร"` (`MarketplaceInstall.svelte:334,357`). Pick one (e.g., `"ลดรุ่น"` or `"ถอยรุ่น"`).
- **Two different words for `Built by`**: `"build โดย ..."` (`core-th.ts:55,57`, `ModAttestations.svelte:99`) vs `"สร้างโดย ..."` (`ModCatalog.svelte:204-205`).
- `host/web/src/lib/components/ModCard.svelte:128`: `"เฉพาะครั้งนี้"` (for `"Session only"`) is vague. Better: `"มีผลเฉพาะรอบนี้"` or `"ไม่เก็บค่าข้ามครั้ง"`.
- `host/web/src/lib/components/ModAttestations.svelte:78`: `"การเปิดเผย"` (for GitHub repo `visibility`) is unnatural. Better: `"สถานะ repo"` or `"การเข้าถึง"`.
- `host/web/src/lib/components/Overview.svelte:199`: `"ลองจะรันรุ่นนี้..."` starts with bare verb `"ลอง"` without quotes/noun. Better: `"โหมด \"ลอง\" จะรันรุ่นนี้..."`.
- `host/web/src/lib/components/Developer.svelte:90` & `ExternalPanel.svelte:296`: `"ปิดแว่นเลยไหม?"` (casual) and `"เริ่ม UI ของแว่นใหม่?"` (missing question word). Better: `"ปิดแว่นหรือไม่?"` / `"เริ่มหน้าจอแว่นใหม่หรือไม่?"` (consistent with `device/lib/ui/lang/th.txt:94,106`).
- `host/web/src/lib/mod-th.ts:22,23,27,37,64`: heavy English transliterations (`"ทีละแซมเปิล"`, `"อิมพัลส์เฟส"`, `"ซิงก์ฟลายวีล"`) and `"เม็ดรบกวน"` are unfamiliar to non-programmer FPV pilots; also `"join": "เข้าร่วม"` has no companion entry for `"hotspot"`, mixing lowercase `"hotspot"` with Thai `"เข้าร่วม"` in the `Network` mode dropdown.

#### [MINOR-4] `site.test.ts` incompatible with `--with-mods`; duplicated Zadig UI & minor HTML hygiene on `Connect.svelte`
- `host/web/test/site.test.ts:73-78`: test `built site: bundle contains only core modules` asserts `bundle.meta.mods.every(({ manifest }) => isCore(manifest.id))`, which will fail whenever `TG_SITE_TEST=1` runs against a `--with-mods` build.
- `host/web/src/lib/components/Connect.svelte:72-98`: on Windows, `.zadig` (lines 72-89, with a second `.btn.primary` red CTA) and `<details>Windows: ไม่เห็นแว่นในรายการ</details>` (lines 91-98) appear back-to-back with duplicated Zadig steps. Consider hiding the duplicate Windows `<details>` when `windows` is true (or folding the "still missing / adb kill-server" note into `.zadig`), and making the Zadig download button secondary (not `.primary`) so `"เชื่อมต่อ"` stays the sole primary action.
- `host/web/src/lib/components/Connect.svelte:11`: unused `const tap = mobile ? "tap" : "click";` left behind after translation.
- `host/web/src/lib/components/Connect.svelte:93` and `host/web/src/routes/+page.svelte:150`: external Zadig links omit `target="_blank" rel="noopener"` (unlike the new links at `Connect.svelte:76,80` and `+page.svelte:97,104`).

---

### NOTE

- **[NOTE-1] Permanent install not yet hardware-tested**: As noted in the context, only a temporary ("try") install was run on real goggles; a permanent install (and especially Try → Permanent, Add/Remove mods, and Boot Start toggle) has not yet been tested end-to-end through the built web site.
- **[NOTE-2] Platform name `"tinkerglass"` in operational UI**: `Install.svelte:76` (`ติดตั้ง tinkerglass`), `app.svelte.ts:249` (`กำลังติดตั้ง tinkerglass`), `Overview.svelte:135,300` keep `"tinkerglass"`. Acceptable because the underlying platform/paths (`/vendor/tinkerglass`) are still tinkerglass and the sticky `.fork-note` banner names the fork on every page.
- **[NOTE-3] `host/web/src/app.css:35` system Thai font stack**: `"Leelawadee UI", "Noto Sans Thai", system-ui, ...` uses local system fonts with zero network requests.
- **[NOTE-4] Default `tg web --build` (without `--with-mods`)**: Verified in `host/cli/src/web.ts:225,247,254`: `withMods` is `false` when `--with-mods` is omitted, leaving `coreOnly: staticBuild` and the core-only bundle check completely unchanged.

---

## Detailed Checklist (Prompt Items 1–7)

### 1. Functional Regressions from Translation — **PASS (no regressions found)**
Checked every diffed `.ts` and `.svelte` file line by line:
- `host/web/src/lib/app.svelte.ts`: Only `guard()` display labels, `op.title`, and UI-displayed `Error` messages changed. Storage keys (`tg.dev`, `tg.scan`, `tg.rate`), `this.log(...)` lines, `tgd` commands (`"stop"`, `"leave-ram"`), `hostLog` serial-masking regex, and all control flow/conditions are untouched.
- `host/web/src/lib/webadb.ts`: Only thrown `Error` messages changed; `AdbWebCredentialStore("tinkerglass")`, USB filters, `HandshakeTimeout`, and `label = USB ${serial}` untouched.
- `host/web/src/lib/progress.ts`: `STEPS` keys (`check`, `prepare`, `upload`, `commit`, `start`, `health`) and calculations untouched; only labels, `detail` strings, and `formatRemaining` units translated.
- `host/web/src/lib/firmware.ts`: Only `title` and `body` translated; `fw.status === "supported"` logic intact.
- `host/web/src/lib/mod-catalog.ts`: `LOCAL_VERSION`, `modVariantKey`, `modSelectionKey`, `filterMods` filter keys untouched; only `label` text, error text, and `maturityLabel` translated.
- `host/web/src/lib/mod-details.ts`: All route-parameter regexes (`checkTarget`) and `origin` values untouched; only thrown `Error` messages translated.
- `host/web/src/lib/attestation-view.ts`: All predicate URIs, `ISSUERS`, `RUNNERS` keys (`"github-hosted"`, `"self-hosted"`), and `selfHosted` flags intact; only display labels/notes translated.
- `host/web/src/lib/components/ModCard.svelte:160`: Verified `<option value={o}>{modText(o)}</option>` explicitly sets `value={o}`, keeping the English option value stored/sent to the goggles while displaying Thai via `modText(o)`.
- `host/web/src/lib/components/ModReview.svelte:64-75`: Verified `item.label` stays `"Current"` / `"Planned"` for the Svelte `(item.label)` key and `item.label === "Planned"` / `item.label === "Current"` checks, while `item.text` (`"ตอนนี้"` / `"จะเป็น"`) is rendered.
- `host/web/src/lib/components/BootStart.svelte` & `host/web/src/lib/core-th.ts`: Verified `bootStartPauseTh(s)` (`core-th.ts:32-39`) has the **exact same conditions** (`!s?.armed`, `s.attempts >= s.attempts_max`, `s.build.installed && s.build.current !== s.build.installed`, `s.boot_trigger === false`) and returns non-null in the exact same cases as `host/core/src/bootstart.ts:53-60`. `lastBootTextTh` matches all 5 fixed strings and `^Skipped: ` / `^Failed` prefixes of `host/core/src/bootstart.ts:75-83`.
- `Logs.svelte`, `ModCatalog.svelte`, `Remote.svelte`: All `<option value=...>`, `MultiSelect` values, `KEYMAP`, and `press("BACK"|"UP"|"DOWN"|"LEFT"|"RIGHT"|"OK")` values preserved.
- `host/web/test/*.test.ts`: Updated assertions match the new Thai strings in `attestation-view.ts`, `mod-catalog.ts`, `mod-details.ts`, `progress.ts`, `firmware.ts`, `webadb.ts`.

### 2. `--with-mods`, Bundle, Marketplace, Service Worker & Offline — **FAIL (BLOCKER-1)**
- Default (`tg web --build`, no `--with-mods`): unchanged (`host/cli/src/web.ts:225,247,254`).
- Service worker & `BUNDLE_SHA256`: **Sound**. `host/cli/src/web.ts:260` copies the bundle to `host/web/static/bundle/tinkerglass.zip` before `vite build`; `host/web/vite.config.ts:17-18` hashes that exact file into `VITE_TG_BUNDLE_SHA256`; both `service-worker/index.ts` → `lib/offline.ts:69` and `app.svelte.ts:210` verify the SHA-256 against the fetched zip.
- **Broken post-install / Try→Permanent / Add-Remove / Update path**: Detailed in **[BLOCKER-1]** above. Clean goggles install the fork's bundled mods; every subsequent install/change/Try→Permanent/update path routes into `<MarketplaceInstall />`, strips fork mods via `localPlatformBundle(bundle)`, and replaces them with upstream `https://api.tinkerglass.org` builds (losing Thai UI in `analog`'s `channels`/`quickbar` and the fork's `analog/view/view.c` changes, and breaking offline use).

### 3. Safety Wording & Zadig Instructions — **PASS WITH ONE MAJOR WORDING FIX (MAJOR-2)**
- **Experimental software / own risk / firmware 01.00.1600 only**: Preserved accurately in `ExperimentalWarning.svelte:7-13`, `FirmwareDialog.svelte:12-30`, `firmware.ts:12-17`, and `+page.svelte:152-155` (ADB unauthorized modification, warranty, DJI account terms, own goggles only, no warranty).
- **Temporary vs permanent install**: Preserved in `Install.svelte:81-87,132`, `BootStart.svelte:30-35`, `ModReview.svelte:107-115`, `Overview.svelte:112,137,199`.
- **Boot start & BACK escape**: Preserved in `core-th.ts:10-28` and `BootStart.svelte:43-95` — **except** `[MAJOR-2]` where `"ทำงานไม่ถึง 35 วินาทีโดยไม่มีปัญหา"` reads backwards in Thai.
- **Root terminal brick warning**: All prohibitions (`/system`, `dd` to `/dev/block`, remount `/vendor`, `/data`/`/cache`, DJI test scripts, `setprop`/`kill`/`/sys`/`/proc`) preserved verbatim in `Developer.svelte:119-145`.
- **Uninstall**: Preserved in `Overview.svelte:299-308` (removes tinkerglass, restores normal menu, keeps settings/pictures unless user chooses to delete).
- **Zadig instructions (`+page.svelte:91-105`, `Connect.svelte:72-98`, `UsbClaimNote.svelte:15-17`)**: Accurate and safe — official `https://zadig.akeo.ie`, `Options → List All Devices`, **only `BULK Interface (Interface 4)` (`2CA3 0020 04`)**, `WinUSB`, explicit warning not to change any other interface's driver, and reminder to close DJI Assistant 2. Matches `contract/device.json:194-198`.

### 4. Licence & Attribution (AGPL-3.0-or-later + `NOTICE` §7(b)) — **FAIL (BLOCKER-2, MAJOR-3)**
- **Attribution preserved**:
  - `tinkerglass` (Zuim & contributors), `toolya — https://toolya.dev` (grom-labs), `natartos` (grom-labs), and Analog FPV authors (`MacieGx, yi5, LAP87 และผู้ร่วมพัฒนา`) are credited in `/about` (`about/+page.svelte:38-45`) and footer (`+layout.svelte:128-131`).
  - `THIRD-PARTY-NOTICES:508-603` includes full Noto Sans Thai copyright and SIL OFL 1.1 text.
- **Fork notice & non-endorsement**: Clearly stated in the sticky top banner (`+layout.svelte:36-41`), footer (`+layout.svelte:128-131`), `/about` (`about/+page.svelte:12-17`), and `/` (`+page.svelte:108-110`), stating it is modified from tinkerglass and not made/authorized/endorsed by tinkerglass or DJI.
- **Accuracy of "what this version changes" (`about/+page.svelte:26-34`, `+page.svelte:79-86`)**:
  - Base `tinkerglass 0.5.0`: verified accurate (`package.json` = `0.5.0` at fork point `ccec4240`).
  - Thai on goggles (`device/lib/ui`, Noto Sans Thai, positional forms, line breaks, language setting): verified accurate against `git diff ccec4240..47c087a`.
  - Analog FPV raw I/Q recorder (`iqrec.h`, SD card, `iqreplay.c`, 4-antenna `analog_view -r` fix) and latency still "กำลังพัฒนา": verified accurate.
  - *"เว็บติดตั้งภาษาไทย — หน้าเว็บนี้ทั้งหมด พร้อม mod ที่ build จากโค้ดของรุ่นนี้เอง (จึงมีภาษาไทยครบ)"*: inaccurate while `[BLOCKER-1]` replaces fork mods via marketplace and `[MINOR-2]` leaves mod web panels & a few core/proxy strings in English.
- **Source availability before going public**: **[BLOCKER-2]** — `VITE_TZ_REPO` must be set to a live public source repo containing the exact deployed commit's Corresponding Source before the site goes public.
- **PWA identity & CLI fallback**: **[MAJOR-3]** — `pwa.ts` still calls the installed app `"tinkerglass"`.

### 5. Third-Party Requests & Privacy — **PASS**
- Scanned all `.ts`, `.svelte`, `.css`, `.html` under `host/web/src` for URLs, `fetch(`, `@import`, and `url(`.
- No third-party fonts, scripts, images, analytics, or trackers.
- Runtime network requests go **only** to own origin (`bundle/tinkerglass.zip`, static assets, service worker precache) and the upstream mod proxy `https://api.tinkerglass.org` (`lib/mod-proxy.ts:23`, invoked on `/mods`, `/mod/...`, and `<MarketplaceInstall />`).
- Serial-number masking in diagnostic reports (`app.svelte.ts:132`, `Logs.svelte`) is intact.

### 6. Thai Quality Audit (42 strings sampled across `host/web/src`)

Overall quality is **good**: plain, direct, no polite particles (`ครับ/ค่ะ`), second person `"คุณ"`, Thai spacing rules mostly followed. Summary of 42 sampled strings (16 flagged for improvement, 26 good):

| # | Location | Current Thai | Assessment / Better Wording |
|---|---|---|---|
| 1 | `core-th.ts:23,35` | `เริ่มติดกัน 2 ครั้งแล้วทำงานไม่ถึง 35 วินาทีโดยไม่มีปัญหา` | **MAJOR-2** — reads backwards. Fix: `เริ่มติดกัน 2 ครั้งแล้วเกิดปัญหาก่อนครบ 35 วินาที` |
| 2 | `routes/+page.svelte:15` | `...ด้วย mod analog ของ tinkerglass (เลือกติดตั้งในหน้า Mod)` | **MAJOR-1** — points to read-only `/mods`. Fix: `...ด้วย mod Analog FPV (ติ๊กเลือก Analog FPV ตอนติดตั้งในหน้าแอป)` |
| 3 | `routes/+layout.svelte:129-130` | `...ซึ่ง based on toolya - https://toolya.dev and natartos` | **MINOR-2** — English connectors mid-sentence. Fix: `...ซึ่งพัฒนาต่อจาก toolya — https://toolya.dev และ natartos` |
| 4 | `routes/about/+page.svelte:41` | `tinkerglass is based on two projects by grom-labs:` | **MINOR-2** — untranslated. Fix: `tinkerglass พัฒนาต่อจากสองโครงการของ grom-labs:` |
| 5 | `components/Install.svelte:135` | `เลือกแล้ว {selected - hidden} จาก {mods.length} บริการจอภาพและเมนูมาพร้อมทุกการติดตั้ง` | **MINOR-3** — missing separator/noun. Fix: `เลือกแล้ว {selected - hidden} จาก {mods.length} mod · บริการจอภาพและเมนูจะติดตั้งให้พร้อมกันเสมอ` |
| 6 | `components/FirmwareDialog.svelte:45` | `ยังไงก็ทำต่อ` / `ยังไงก็ติดตั้ง` | **MINOR-3** — too slangy for safety dialog. Fix: `ทำต่อแม้ยังไม่ทดสอบ` / `ติดตั้งต่อแม้ยังไม่ทดสอบ` |
| 7 | `components/Connect.svelte:34` | `การเริ่มตอนเปิดเครื่อง` | **MINOR-3** — glossary mismatch. Fix: `การเริ่มเองตอนเปิดแว่น` |
| 8 | `routes/+page.svelte:22,115` | `ทุกครั้งที่เปิดเครื่อง` | **MINOR-3** — glossary prefers `เปิดแว่น`. Fix: `ทุกครั้งที่เปิดแว่น` |
| 9 | `components/MarketplaceInstall.svelte:370` | `ลองจนกว่าจะปิดแว่น` | **MINOR-3** — inconsistent with `ลองจนกว่าจะปิดแล้วเปิดแว่นใหม่` (`Overview.svelte:202`) |
| 10 | `components/MarketplaceInstall.svelte:334,357` & `ModReview.svelte:15,20` | `ถอยกลับไปรุ่นเก่ากว่า` / `ถอยรุ่น` vs `ลดรุ่น` (`Overview.svelte:225`) | **MINOR-3** — 3 terms for `Downgrade`; standardize on one (`ลดรุ่น` or `ถอยรุ่น`) |
| 11 | `components/ModCatalog.svelte:204-205` | `สร้างโดย GitHub Actions` / `สร้างโดย tinkerglass` | **MINOR-3** — inconsistent with `core-th.ts:55,57` (`build โดย ...`) |
| 12 | `components/ModCard.svelte:128` | `เฉพาะครั้งนี้` (`Session only`) | **MINOR-3** — vague. Fix: `มีผลเฉพาะรอบนี้` |
| 13 | `components/ModAttestations.svelte:78` | `การเปิดเผย` (`visibility`) | **MINOR-3** — unnatural. Fix: `สถานะ repo` or `การเข้าถึง` |
| 14 | `components/Overview.svelte:199` | `ลองจะรันรุ่นนี้จนกว่าจะปิดแล้วเปิดแว่นใหม่` | **MINOR-3** — bare verb at sentence start. Fix: `โหมด "ลอง" จะรันรุ่นนี้จนกว่าจะปิดแล้วเปิดแว่นใหม่` |
| 15 | `components/Developer.svelte:90` & `ExternalPanel.svelte:296` | `ปิดแว่นเลยไหม?` / `เริ่ม UI ของแว่นใหม่?` | **MINOR-3** — casual / missing question word. Fix: `ปิดแว่นหรือไม่?` / `เริ่มหน้าจอแว่นใหม่หรือไม่?` |
| 16 | `lib/mod-th.ts:22,23,27,37,64` | `ทีละแซมเปิล`, `อิมพัลส์เฟส`, `ซิงก์ฟลายวีล`, `เม็ดรบกวน`, `join`→`เข้าร่วม` (no `hotspot`) | **MINOR-3** — technical transliterations hard for non-programmers; add `"hotspot": "Hotspot"` or align casing |
| 17–42 | **Good / natural samples (26 strings)**: `+layout.svelte:38-39` (fork banner), `+page.svelte:32-35` (hero copy), `+page.svelte:94-103` (Zadig steps), `+page.svelte:152-155` (warranty/ADB disclaimer), `Connect.svelte:26,52-54,108-109`, `ExperimentalWarning.svelte:7-13`, `BootStart.svelte:31,45-49,65-67`, `Overview.svelte:98,109-115,153,299-307`, `Developer.svelte:121-145` (root shell warning), `Working.svelte:46-49,68`, `ModReview.svelte:99,111-113`, `ModAttestations.svelte:36-38`, `Logs.svelte:79-80`, `UsbClaimNote.svelte:15-17`, `UpdateNotice.svelte:10-11`, `progress.ts:12-17,135-145`, `webadb.ts:16,43-45,84`, `app.svelte.ts:182-183,211`. | Clear, plain, accurate Thai matching the glossary. |

### 7. Colour Contrast & Red Accent vs `--bad` — **WCAG AA PASS, VISUAL CONFUSABILITY MINOR-1**

Exact WCAG 2.1 contrast ratios computed from `host/web/src/app.css`:

| Scheme & Pair | Foreground | Background | Ratio | WCAG AA (4.5:1) |
|---|---|---|---|---|
| Light `--ink` on `--surface` | `#101114` | `#ffffff` | **18.88:1** | PASS |
| Light `--ink` on `--bg` | `#101114` | `#f5f6f7` | **17.45:1** | PASS |
| Light `--muted` on `--surface` / `--bg` / `--surface-2` | `#5b6068` | `#ffffff` / `#f5f6f7` / `#e8e9ea` | **6.33 / 5.85 / 5.21:1** | PASS |
| Light `--accent` on `--surface` / `--bg` / `--surface-2` | `#c8141b` | `#ffffff` / `#f5f6f7` / `#e8e9ea` | **5.88 / 5.43 / 4.84:1** | PASS |
| Light `--accent` on `--accent-soft` | `#c8141b` | `#fff1f1` | **5.35:1** | PASS |
| Light `--accent-ink` on `--accent` / `--accent-2` / `--accent-hover` | `#ffffff` | `#c8141b` / `#8e0f14` / `#a81017` | **5.88 / 9.42 / 7.63:1** | PASS |
| Light `--bad` on `--surface` / `--bad-soft` | `#b8360f` | `#ffffff` / `#fde9e2` | **5.88 / 5.02:1** | PASS |
| Light `--warn` on `--warn-soft` | `#8a5300` | `#fbf1de` | **5.65:1** | PASS |
| Light `--ok` on `--ok-soft` | `#1a7a3a` | `#dcf5e3` | **4.68:1** | PASS |
| Dark `--ink` on `--surface` / `--bg` / `--surface-2` | `#f1f2f4` | `#191b1f` / `#101114` / `#23262b` | **15.39 / 16.85 / 13.55:1** | PASS |
| Dark `--muted` on `--surface` / `--bg` / `--surface-2` | `#a3a8b0` | `#191b1f` / `#101114` / `#23262b` | **7.21 / 7.90 / 6.35:1** | PASS |
| Dark `--accent` on `--surface` / `--bg` / `--surface-2` | `#ff7a7d` | `#191b1f` / `#101114` / `#23262b` | **6.84 / 7.49 / 6.02:1** | PASS |
| Dark `--accent` on `--accent-soft` | `#ff7a7d` | `#3a1a1c` | **6.20:1** | PASS |
| Dark `--accent-ink` on `--accent` / `--accent-2` / `--accent-hover` | `#2a0507` | `#ff7a7d` / `#ffa48f` / `#ffa3a5` | **7.42 / 9.76 / 9.82:1** | PASS |
| Dark `--bad` on `--surface` / `--bad-soft` | `#ff9470` | `#191b1f` / `#3a1f1c` | **7.98 / 6.98:1** | PASS |
| Dark `--warn` on `--warn-soft` / `--ok` on `--ok-soft` | `#f2b74f` / `#86e08f` | `#33270f` / `#14301f` | **8.11 / 8.88:1** | PASS |

All pairs satisfy WCAG AA 4.5:1. However, `--accent` and `--bad` are visually confusable in both schemes, especially dark mode (`#3a1a1c` vs `#3a1f1c` and `#ff7a7d` vs `#ff9470`) — see **[MINOR-1]**.

---

## What Was Not Checked or Run

- `npx svelte-check --workspace host/web` — **NOT RUN** (`node_modules` not present in clone).
- `npx tsx --test "host/web/test/*.test.ts"` — **NOT RUN** (`node_modules` not present in clone).
- `tg web --build --with-mods` execution and live browser rendering (light/dark visual layout, Thai line wrapping, mobile viewport, PWA install prompt).
- Real-device testing on DJI Goggles 3 (permanent install, Try → Permanent transition, Add/Remove mods, Boot Start toggle, Uninstall).

---

HOLD
