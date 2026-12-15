# Independent Review Report — Phase 4 Round 4 (Post-Round-3 Fixes & Live Deployment)

- **Reviewer**: Antigravity (independent, read-only)
- **Repository**: `C:\Users\thani\tzmod-review\p4r4\repo` (detached at `a865a90`, unmodified; verified `git status` clean)
- **Reviewed range**: `git diff 963b1e9..a865a90` (`8754736`, `dcc1ba2`, `2523bfd`, `88add06`, `a865a90`) plus cross-checks against `host/web/src/**`, `host/web/vite.config.ts`, `host/web/wrangler*.jsonc`, `host/web/test/site.test.ts`, `.github/workflows/site.yml`, `host/cli/src/web.ts`, `docs/tangzlol/DEPLOY.md`, `NOTICE`, `THIRD-PARTY-NOTICES`, and plain HTTP GET spot-checks of `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/` and `https://tangzlol-fpv.com/`.

---

## 1. Round 3 Fixes (`8754736`) & Default Build Check

| Round 3 Item | Status | Verification |
|---|---|---|
| **MAJOR-1** (Windows USB replug guidance: `linkStuck`, `Overview.svelte`, `Connect.svelte`) | **PARTIAL / BUGGY** | Thai wording is clear and follows `WEB_THAI_STYLE.md`, and `webadb.ts`/`link.ts` stay untouched upstream code. However, `linkStuck` has a false-positive bug on intentional Stop / End Try / Safe Mode and is never cleared on disconnect or ADB reconnect (**MAJOR-1** below). Also, the Connect hint is nested under `"Windows: ไม่เห็นแว่นในรายการ"` (**MINOR-5**). |
| **MINOR-1** (`fileIds` in `app.svelte.ts:706-721`) | **CLOSED** | `fileIds` collects `release.mod.meta.manifest.id` for uploaded ZIPs and excludes them from `ownIds`. Types (`string[]`) and logic are clean; default build (`OWN_MODS === false`) sets `ownIds = []` with zero regression. |
| **MINOR-2** (`MarketplaceInstall.svelte:8,14,76-78`) | **CLOSED** | Default preselection now filters with `!!mod.manifest && (mod.manifest.default \|\| mod.id === "analog") && compatibleManifest(mod.manifest, device.platform, app.fw?.version ?? "", false, app.bundle?.meta.sdk ?? device.sdk)` — matching `ModCatalog.svelte:69-70,146-153` identically. Gated on `OWN_MODS`, so default builds are unaffected. |
| **MINOR-3** (`routes/mods/+page.svelte:4,30,33`) | **CLOSED** | Both `<title>` and `<h1>` now check `OWN_MODS ? "mod ของรุ่นนี้" : "คลัง mod"`. Default build and dev server with `./mods-external` (`OWN_MODS === false`) both show `"คลัง mod"`. |
| **Default build (no `--with-mods`, no `--base`)** | **CLEAN** | All Round 3 and deployment changes are properly gated on `OWN_MODS` or `if (base)`. No type or logic regressions spotted by static inspection. |

---

## 2. `_headers`, Caching, Upstream Build Safety & `site.test.ts`

1. **`Permissions-Policy: usb=(self)` for `<base>/*` (`host/web/vite.config.ts:38-39`)**:
   - **Sufficient for WebUSB**: Confirmed live on `/`, `/app/`, `/about/`, `/mods/`, `/mod/local/analog`, `/mod/local/analog/`, `/fallback`, and `/service-worker.js` — every response returns a single `permissions-policy: usb=(self)` header with no zone-level `usb=()` override. WebUSB runs in the top-level document (`self`), never inside sandboxed `ExternalPanel.svelte` iframes, and `display-capture` (needed by `ExternalPanel.svelte:288`) remains allowed.
   - **Weakening vs. upstream and main site**: Does **not** weaken anything compared to upstream (`tinkerglass.org` sends no `Permissions-Policy`, whose browser default for `usb` is `self`). Compared to `tangzlol-fpv.com`'s main Worker (`Strict-Transport-Security`, `X-Content-Type-Options: nosniff`, `X-Frame-Options: SAMEORIGIN`, `Referrer-Policy: strict-origin-when-cross-origin`, and `camera=(), microphone=(), payment=(), geolocation=()`), the subpath Worker omits all of those hardening headers (**MINOR-2**).
2. **Upstream caching & static asset behavior**:
   - Upstream (`host/web/wrangler.jsonc`) also deploys static assets only on Cloudflare Workers with no `_headers` file and default `html_handling: "auto-trailing-slash"`.
   - Verified live: Cloudflare Workers serves `_app/immutable/*`, `service-worker.js`, HTML, and JSON with `Cache-Control: public, max-age=0, must-revalidate` + `ETag`, and redirects `/fallback.html` → `307 /TinkerGlassModTangzlolFPV/fallback`.
   - This is compatible with upstream's service worker: `service-worker.js` benefits from `max-age=0, must-revalidate`; `offline.ts:67` precaches everything with `{ cache: "reload" }`; `offline.ts:72` unwraps redirected `fallback.html` responses into plain 200 copies; and once active, the SW serves `_app/immutable/*` from CacheStorage. (Adding long-lived `immutable` caching for `${base}/_app/immutable/*` is an optional optimization, not a requirement.)
3. **Writing `_headers` only when `base` is set**:
   - Safe for upstream builds without `--base` (`tinkerglass.org`, `dev.tinkerglass.org`, PR previews, default `./tg web --build`): `base` is `""`, so `build/_headers` is not written and build output is identical to upstream.
   - For subpath builds (`--base=/...`), `build/_headers` is written with `${base}/*`; hosts that ignore `_headers` (e.g., GitHub Pages) see only a harmless 2-line file, while Cloudflare/Netlify hosts require moving it to the assets root (as done in `wrangler.tangzlol.jsonc`).
4. **Service-worker precache test (`2523bfd`, `host/web/test/site.test.ts:49`)**:
   - **Does NOT hide a real problem.** `vite.config.ts:31-39` writes `_redirects` and `_headers` *after* `staticAdapter.adapt(builder)` has already generated `$app/manifest` and bundled `service-worker.js`. Neither file is served by Cloudflare Workers or listed in the SW precache manifest (verified live: `service-worker.js` contains neither `_headers` nor `_redirects`). Filtering out `_headers` alongside `_redirects` in `site.test.ts:49` is correct — attempting to precache `_headers` on Cloudflare would 404 and break SW installation.

---

## 3. `wrangler.tangzlol.jsonc`, `DEPLOY.md`, & Shared-Origin Boundaries

1. **Route pattern (`wrangler.tangzlol.jsonc:16`)**: `tangzlol-fpv.com/TinkerGlassModTangzlolFPV*` matches longer paths without a `/` separator. Verified live: `GET https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV_nonexistent` is captured by this Worker and returns a bare `404` instead of reaching the main Worker (**MINOR-1**). Also verified `https://www.tangzlol-fpv.com/TinkerGlassModTangzlolFPV/` redirects cleanly (`308`) to `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/`.
2. **`_redirects` / `_headers` at `./deploy` root**: Works as deployed (verified `/mod/local/analog` and `/mod/local/analog/` both return `200 OK` with `permissions-policy: usb=(self)`). However, `DEPLOY.md` Step 3 omits the `deploy/` assembly step, creating a stale-deploy trap on future updates (**MINOR-4**).
3. **Shared origin (`https://tangzlol-fpv.com`) with the main site**:
   - **WebUSB permission (`navigator.usb`)**: **Origin-wide**, not path-scoped. The main Worker's `Permissions-Policy: usb=()` prevents direct WebUSB calls on main-site documents, but because both apps share one origin, any XSS or compromised script on `tangzlol-fpv.com` can call `window.open("/TinkerGlassModTangzlolFPV/")` (a same-origin top-level window with `usb=(self)`) and access `w.navigator.usb.getDevices()`.
   - **Stored ADB RSA key (`AdbWebCredentialStore("tinkerglass")` in `webadb.ts:54`)**: Stored in **origin-wide IndexedDB** — fully accessible (usable for ADB AUTH signing or deletable) from any script on `https://tangzlol-fpv.com`. Same for `localStorage` (`tg.*`, panel preferences) and Web Locks (`tinkerglass-busy`), though prefixed keys avoid accidental name collisions.
   - **Service Worker & PWA scope**: **Path-bounded.** `update.svelte.ts:39-42` registers `/TinkerGlassModTangzlolFPV/service-worker.js` with `scope: "/TinkerGlassModTangzlolFPV/"`, `pwa.ts:52-53` sets `start_url: "app/"` and `scope: "./"`, and `offline.ts:48,90` namespaces CacheStorage entries by `tinkerglass /TinkerGlassModTangzlolFPV/ `, so this Worker does not intercept main-site traffic or delete main-site caches. (Conversely, a main-site script clearing all origin caches or unregistering all SWs would affect this app.)
   - **Cloudflare Web Analytics injection**: Zone-level analytics injects `static.cloudflareinsights.com/beacon.min.js` into *every* HTML page under `/TinkerGlassModTangzlolFPV/`, directly contradicting the footer's `"ไม่มีการติดตามผู้ใช้"` claim and running a third-party script inside the WebUSB/ADB origin (**MAJOR-2**).

---

## 4. AGPL-3.0-or-later, Credits, `NOTICE`, & Non-Endorsement

- **Corresponding source (`88add06` deployed vs. `a865a90` branch head)**: `git diff 88add06..a865a90` touches only `.gitignore`, `host/web/wrangler.tangzlol.jsonc`, and `docs/tangzlol/DEPLOY.md` (zero application, device, mod, or bundle changes). The live site displays exact version `0.5.0-dev-88add06` on the footer and `/about/`, and links `https://github.com/hyiplistchecker-gif/Tangzlol-FPV-Mod-analog` prominently on `/`, the footer, `/about/`, and `/app/`. Commit `88add06` in this clone includes `LICENSE`, `NOTICE`, `THIRD-PARTY-NOTICES`, all device/mod sources, and Noto Sans Thai font sources/license. **Adequate for AGPL-3.0 §§ 6 & 13**, provided commit `88add06` remains publicly reachable in `tangzlol/main` on GitHub (not directly verified from GitHub due to review constraints; never force-push/rewrite `88add06` out of history).
- **One broken link on `/app/` fallback**: `app/+page.svelte:82` links `{cliRepo}/blob/main/docs/dev.md`, which 404s on the fork because only `tangzlol/main` was pushed (**MINOR-3**).
- **Credits & `NOTICE`**: Upstream `NOTICE` (lines 9–35, including toolya's AGPL §7(b) notice) is preserved verbatim. `toolya - https://toolya.dev` is in the footer (`+layout.svelte:130`, matching upstream's format) and `toolya — https://toolya.dev` is on `/about/` (`about/+page.svelte:34`), alongside credits for Zuim, tinkerglass contributors, MacieGx, yi5, LAP87, grom-labs (`toolya`, `natartos`), and Noto Sans Thai (SIL OFL).
- **Endorsement**: No statement implies DJI or tinkerglass endorsement. Every page carries a sticky top fork banner (`+layout.svelte:36-41`) and footer disclaimer (`+layout.svelte:121,128-131`), reinforced on `/` and `/about/`, clearly stating this is Tangzlol_FPV's test fork and not affiliated with, authorized, or endorsed by DJI or tinkerglass.

---

## 5. Live Site Spot-Check Results (Plain HTTP GET, 2026-12-15)

| URL | Status | Key Observations |
|---|---|---|
| `https://tangzlol-fpv.com/` | `307` → `/th` | Main Worker sends `Strict-Transport-Security`, `Permissions-Policy: camera=(), microphone=(), usb=(), payment=(), geolocation=()`, `Referrer-Policy`, `X-Content-Type-Options: nosniff`, `X-Frame-Options: SAMEORIGIN`. |
| `https://www.tangzlol-fpv.com/TinkerGlassModTangzlolFPV/` | `308` → apex | Cleanly redirects to `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/`. |
| `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV` | `307` → `/TinkerGlassModTangzlolFPV/` | Reaches site cleanly. |
| `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/` | `200` | `permissions-policy: usb=(self)`, `0.5.0-dev-88add06`, links `https://github.com/hyiplistchecker-gif/Tangzlol-FPV-Mod-analog`. **Contains `static.cloudflareinsights.com/beacon.min.js`**. |
| `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/app/` | `200` | `permissions-policy: usb=(self)`. **Contains `static.cloudflareinsights.com/beacon.min.js`**. |
| `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/about/` | `200` | `permissions-policy: usb=(self)`, `0.5.0-dev-88add06`, fork repo URL, `toolya.dev`, `natartos`, non-endorsement text. **Contains `static.cloudflareinsights.com/beacon.min.js`**. |
| `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/mods/` | `200` | `permissions-policy: usb=(self)`. |
| `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/mod/local/analog` & `/analog/` | `200` | `_redirects` rewrite to `fallback` works for both forms; `permissions-policy: usb=(self)`. **Contains `static.cloudflareinsights.com/beacon.min.js`**. |
| `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/fallback.html` / `/fallback` | `307` → `/fallback` (`200`) | Matches Cloudflare Workers default `html_handling`; handled by `offline.ts:72`. |
| `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/service-worker.js` | `200` | `Cache-Control: public, max-age=0, must-revalidate`, `4754` bytes, embeds `bundle/tinkerglass.zip` sha256 `4b5d0ea7...8ceba`, does **not** list `_headers` or `_redirects`. |
| `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/manifest.webmanifest` | `200` | `name: "TinkerGlass Mod Tangzlol_FPV"`, `start_url: "app/"`, `scope: "./"`. |
| `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/_app/immutable/entry/start.Dj5v7xQJ.js` | `200` | `Cache-Control: public, max-age=0, must-revalidate` + `ETag`. |
| `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV_nonexistent` | `404` | Intercepted by this Worker (no main-site headers) due to `TinkerGlassModTangzlolFPV*`. |

---

## 6. Should the Owner Take the Site Down or Restrict It Now?

- **Take down immediately? No.** There is no hardware-safety/brick risk, no broken WebUSB policy, no leaked config/secrets, and no AGPL source omission (assuming `88add06` is publicly reachable on the linked GitHub repo).
- **Act promptly / restrict wide promotion until done**:
  1. **Right now (Cloudflare dashboard, no code redeploy needed)**: Exclude `/TinkerGlassModTangzlolFPV*` from Cloudflare Web Analytics so `static.cloudflareinsights.com/beacon.min.js` stops being injected into the WebUSB/ADB pages and contradicting `"ไม่มีการติดตามผู้ใช้"` (**MAJOR-2**).
  2. **Before advertising broadly**: Keep sharing limited to controlled testers until at least one end-to-end install/try has been verified on hardware from the live URL, and deploy the `linkStuck` fix (**MAJOR-1**) on the next update.

---

## Findings

### MAJOR

#### [MAJOR-1] `linkStuck` triggers falsely on intentional Stop / End Try / Safe Mode and can persist permanently across reconnects
- **Locations**: `host/web/src/lib/app.svelte.ts:252,256,343-358,362-396,441-456,553-586,1048-1070`, `host/web/src/lib/components/Overview.svelte:117-120`
- **What is wrong**:
  1. **False positive when mods are intentionally stopped**: `releaseAdb()` (`app.svelte.ts:354`) unconditionally sets `this.linkStuck = true` whenever `openLink(this.usb)` fails — without checking whether `this.status?.session.running` was `true` before `releaseAdb()` ran. In tinkerglass USB mode, `app.stop()`, `app.endTry()` (when no `/vendor` session runs), `app.safeMode(true)`, `app.remove()`, and toggling `bootStart` while stopped all finish inside `withAdb()` with `this.status.session.running === false`, then `withAdb()`'s `finally` (`app.svelte.ts:334-335`) still calls `releaseAdb()` because `tinkerglassDevice()` stays present until reboot. `openLink()` necessarily throws because `core.link` is stopped, setting `this.linkStuck = true` and telling the user *"mod อาจยังทำงานอยู่บนแว่นก็ได้..."* right after they intentionally clicked **หยุด**.
  2. **Never cleared on disconnect or ADB reconnect; shown on wrong phases**: `linkStuck` is cleared *only* inside `openLink()` (`app.svelte.ts:256`). It is not reset in `disconnect()` (`1048-1070`), `connect()` (`362-396`), `afterConnect()` (`441-456`), or `restore()`'s ADB path (`574-580`). If `linkStuck` becomes `true` and the user disconnects, replugs in stock USB mode, or reconnects over ADB with mods stopped (even on different goggles), the banner stays forever. Furthermore, `Overview.svelte:117` checks `app.linkStuck && phase !== "running"`, so it also displays during `phase === "lost"` (alongside the *"ขาดการเชื่อมต่อกับแว่น"* text), `"paused"`, and `"starting"`, and says *"จากนั้นกดเชื่อมต่อ"* even though Overview's button after replug is *"เชื่อมต่อใหม่"* (or auto-reconnects).
- **Suggested fix**:
  1. In `app.svelte.ts:343-357` (`releaseAdb()`), record `const wasRunning = !!this.status?.session.running;` before `openLink()`, and set `this.linkStuck = wasRunning;` in the `catch` block (only when a running session was overwritten to stopped).
  2. Clear `this.linkStuck = false` in `disconnect()` (`1053`), `connect()` (`364`), `afterConnect()` (`442`), and `restore()` upon ADB reconnect (`577`).
  3. In `Overview.svelte:117-120`, narrow the condition to `{#if app.linkStuck && phase === "stopped"}` and adjust *"จากนั้นกดเชื่อมต่อ"* to *"จากนั้นรอหน้านี้เชื่อมต่อกลับ หรือกดเชื่อมต่อใหม่"*.

#### [MAJOR-2] Cloudflare Web Analytics beacon is injected into every live HTML page, contradicting "ไม่มีการติดตามผู้ใช้" and adding a third-party script to the WebUSB/ADB origin
- **Locations**: Live responses on `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/`, `/app/`, `/about/`, `/mods/`, `/mod/local/analog`; `host/web/src/routes/+layout.svelte:131`; `docs/tangzlol/DEPLOY.md:33`
- **What is wrong**: Zone-level Cloudflare Web Analytics automatically injects `<script type="module" src="https://static.cloudflareinsights.com/beacon.min.js/..." ...>` into every HTML document served by the Worker (not only mod detail pages). This directly contradicts the footer claim **"ไม่มีการติดตามผู้ใช้"** (`+layout.svelte:131`) and `DEPLOY.md:33` (*"ไม่มีคำขอออกนอก origin"*), expands the script trust boundary of the WebUSB/root-ADB page to `static.cloudflareinsights.com`, and bakes the external beacon tag into the service worker's offline-cached HTML.
- **Suggested fix**: In Cloudflare Dashboard (Web Analytics → Manage site / Rules for `tangzlol-fpv.com`), exclude `/TinkerGlassModTangzlolFPV*` from automatic Web Analytics injection (or move the installer to a dedicated subdomain without Web Analytics). Alternatively, if the Owner wants analytics enabled here, remove `"ไม่มีการติดตามผู้ใช้"` from `+layout.svelte:131` and update `DEPLOY.md:33`.

---

### MINOR

#### [MINOR-1] Worker route wildcard `tangzlol-fpv.com/TinkerGlassModTangzlolFPV*` shadows unrelated longer paths
- **Locations**: `host/web/wrangler.tangzlol.jsonc:16`, `docs/tangzlol/DEPLOY.md:22,35`
- **What is wrong**: Any path starting with `/TinkerGlassModTangzlolFPV` without a `/` (verified live with `/TinkerGlassModTangzlolFPV_nonexistent`) is hijacked by this Worker and returns a bare `404` instead of reaching the main site.
- **Suggested fix**: Replace the single route in `host/web/wrangler.tangzlol.jsonc:16` with two exact routes:
  ```jsonc
  "routes": [
    { "pattern": "tangzlol-fpv.com/TinkerGlassModTangzlolFPV", "zone_name": "tangzlol-fpv.com" },
    { "pattern": "tangzlol-fpv.com/TinkerGlassModTangzlolFPV/*", "zone_name": "tangzlol-fpv.com" }
  ]
  ```

#### [MINOR-2] Generated `_headers` omits the main site's standard security headers on `/TinkerGlassModTangzlolFPV/*`
- **Locations**: `host/web/vite.config.ts:38-39`
- **What is wrong**: Because this Worker replaces the main Worker on `/TinkerGlassModTangzlolFPV*`, responses currently send only `Permissions-Policy: usb=(self)` and drop `Strict-Transport-Security`, `X-Content-Type-Options: nosniff`, `X-Frame-Options: SAMEORIGIN`, `Referrer-Policy: strict-origin-when-cross-origin`, and the other `Permissions-Policy` restrictions (`camera=(), microphone=(), payment=(), geolocation=()`), leaving the subpath framable by third-party origins.
- **Suggested fix**: Emit those headers in `host/web/vite.config.ts:38-39` alongside `usb=(self)` (keeping `display-capture` unrestricted for `ExternalPanel.svelte:288`):
  ```ts
  if (base) writeFileSync(fileURLToPath(new URL("build/_headers", import.meta.url)),
    `${base}/*\n` +
    `  Permissions-Policy: camera=(), microphone=(), usb=(self), payment=(), geolocation=()\n` +
    `  X-Content-Type-Options: nosniff\n` +
    `  X-Frame-Options: SAMEORIGIN\n` +
    `  Referrer-Policy: strict-origin-when-cross-origin\n` +
    `  Strict-Transport-Security: max-age=31536000\n`);
  ```

#### [MINOR-3] Broken `docs/dev.md` link (`blob/main`) on `/app/` non-WebUSB fallback page
- **Locations**: `host/web/src/routes/app/+page.svelte:82` (and minor polish at `host/web/src/routes/+layout.svelte:128`)
- **What is wrong**: `app/+page.svelte:82` hardcodes `{cliRepo}/blob/main/docs/dev.md`, which points to a non-existent `main` branch on the fork (`DEPLOY.md:16-17` pushed only `tangzlol/main`, intentionally omitting `main`). Firefox/Safari/iOS users clicking that link will hit 404. (In `+layout.svelte:128`, the footer AGPL link also points to upstream's `{REPO_URL}/blob/main/LICENSE` rather than the fork's `LICENSE`, though the license text is identical.)
- **Suggested fix**: Change `blob/main/docs/dev.md` to `blob/HEAD/docs/dev.md` (GitHub resolves `HEAD` to the repo's default branch for both upstream and the fork), and optionally use `{FORK_REPO_URL || REPO_URL}/blob/HEAD/LICENSE` in `+layout.svelte:128`.

#### [MINOR-4] `docs/tangzlol/DEPLOY.md` is stale and Step 3 omits the `deploy/` assembly step
- **Locations**: `docs/tangzlol/DEPLOY.md:1,13-14,21-22,38-40`, `host/web/wrangler.tangzlol.jsonc:5-6`
- **What is wrong**: `DEPLOY.md` still says "ยังไม่ได้ทำ" / no remote / no wrangler, and Step 3 (`line 21`) instructs running `wrangler deploy --config wrangler.tangzlol.jsonc` without recreating `host/web/deploy/` from `host/web/build/` (only noted later on line 40). On a future redeploy, following Steps 2 → 3 would silently upload a stale `deploy/` directory. Also, the commands in `wrangler.tangzlol.jsonc:5-6` use POSIX syntax (`rm -rf`, `cp -r`, `mv`) that fails in Windows PowerShell.
- **Suggested fix**: Update `DEPLOY.md` status notes and fold the `deploy/` directory creation (using cross-platform Node or explicit PowerShell/bash commands) directly into Step 3 so `wrangler deploy` can never upload stale assets.

#### [MINOR-5] Windows replug hint on Connect screen is hidden under `"Windows: ไม่เห็นแว่นในรายการ"`
- **Locations**: `host/web/src/lib/components/Connect.svelte:90-100`
- **What is wrong**: The new replug guidance (`lines 97-99`) is clear Thai, but sits inside a `<details>` titled *"Windows: ไม่เห็นแว่นในรายการ"* — a user who already installed once and hits *"ADB ของแว่นไม่ตอบ"* is unlikely to open a section about the device not appearing in the picker.
- **Suggested fix**: Retitle `<summary>` to `"Windows: ไม่เห็นแว่น หรือ ADB ไม่ตอบ"`, or give the post-install replug note its own `<details>` item.

---

### NOTE

- **[NOTE-1] Shared-origin trust boundary (`https://tangzlol-fpv.com`)**: While `workers_dev: false` and `preview_urls: false` keep the app on one origin and the Service Worker + PWA are cleanly path-scoped to `/TinkerGlassModTangzlolFPV/`, sharing `https://tangzlol-fpv.com` with the main site means WebUSB device permissions and the IndexedDB ADB private key (`AdbWebCredentialStore`) share the same origin trust boundary as the main site. Acceptable while the Owner controls both Workers, but migrating to a dedicated subdomain (e.g., `tg.tangzlol-fpv.com`) later would provide full browser-enforced origin isolation matching upstream's design (`wrangler.jsonc:13-14`).
- **[NOTE-2] Keep commit `88add06` permanently in `tangzlol/main` history**: Since the live build advertises `0.5.0-dev-88add06`, never squash or force-push away `88add06` on the public GitHub repository; on the next code deploy, build from a clean pushed commit so the advertised version and branch head match again.
- **[NOTE-3] Live-site installs still untested on hardware**: Only connecting goggles has been verified from the live URL; run at least one end-to-end try/install, boot-start toggle, and mod panel check on hardware from `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/` before opening it widely.

---

## What Was Not Checked or Run

- `svelte-check` — **NOT RUN** (read-only review; developer-reported 0 errors).
- `host/web/test/*.test.ts` (including `site.test.ts` against a built site) — **NOT RUN** (read-only review; developer-reported 62 pass, 1 skipped, 0 fail).
- `./tg web --build --with-mods --base=...` and default `./tg web --build` — **NOT RUN** (read-only review).
- Public GitHub repository (`https://github.com/hyiplistchecker-gif/Tangzlol-FPV-Mod-analog`) availability, branch `tangzlol/main`, and reachability of commit `88add06` on GitHub — **NOT RUN** (prohibited by review scope: no GitHub API / external non-site checks).
- Cloudflare dashboard configuration (Transform Rules, Web Analytics settings, custom domains, route bindings) — **NOT RUN** (prohibited by review scope: no Cloudflare API).
- Hardware / WebUSB / ADB / live-site install / mod panel / Service Worker browser runtime checks — **NOT RUN** (prohibited by review scope).

---

CONDITIONAL PASS
