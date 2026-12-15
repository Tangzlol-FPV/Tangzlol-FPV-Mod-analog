# Independent Code Review — Phase 4 Round 5 (English Edition of the Site)

- **Reviewed commit**: `20bc383` (diff `661c923..20bc383`, 2 commits: `3f1be9d`, `20bc383`)
- **Repository**: `C:\Users\thani\tzmod-review\p4r5\repo` (read-only; clean detached `HEAD`, unmodified)
- **Method**: Static code review and read-only programmatic verification across all 10 changed files, all 48 files / 894 entries in `host/web/lang/en.json`, and related runtime/service-worker/deployment files.

---

## Summary by Review Area

1. **`lang-overlay.ts`**: Whole-line replacement in `enforce: "pre"` `load` is sound for production builds: line counts and `\r\n`/`\n` endings are preserved 1-to-1 (preserving source-map line numbers), Svelte virtual modules (`\0`, `?svelte`) are skipped after the parent `.svelte` file is overlaid, `import.meta.glob("../../../../../mods/*/web/LegacyPanel.svelte")` resolves to normal file IDs that are overlaid, both SSR/prerender and client builds share the plugin, and neither `service-worker/index.ts` nor `offline.ts`/`site.ts` contains Thai. A Thai build cannot accidentally ship English (`on = lang === "en"` and `web.ts` clears `TG_LANG`). However, a leaked `TG_LANG_MISSING` environment variable silently disables the fail-closed check and lets an English build ship untranslated Thai (**MAJOR-3**), and the 3 bundled mod `Panel.svelte` files (`background`, `osd_fonts`, `pcdisplay`) are compiled into the shared `tinkerglass.zip` bundle and therefore render in Thai inside the English web app (**MINOR-5**).
2. **`lang/en.json` behavioural check**: Programmatically audited all 48 files (894 entries) for string comparisons, regexes, keys, `{#each}` keys, HTML/Svelte attribute values, error matching, and cross-file contracts. **Zero behavioural mismatches found**:
   - `app.svelte.ts:962` (`"Switching USB"`) and `mods/screencast/web/LegacyPanel.svelte:124` (`app.busy === "Switching USB"`) agree in both Thai and English (fragile by design — see **NOTE-2**).
   - `host/web/src/lib/mod-th.ts`: verified all 114/114 entries in `en.json` are exact identity mappings (`key === value`).
   - `host/web/src/lib/core-th.ts`: `lastBootTextTh` is an exact identity mapping matching `host/core/src/bootstart.ts`, and `TRUST_LABELS_TH` matches `host/core/src/mod/trust.ts`.
   - `firmware.ts`, `webadb.ts`, `mod-details.ts`, `mod-catalog.ts`, `progress.ts`, `attestation-view.ts`, `ModCatalog.svelte` filter `value`s, and `ModReview.svelte` `{#each}` keys (`item.label` = `"Current"`/`"Planned"`) all preserve runtime semantics.
3. **Meaning & safety check**: Inspected all 48 files (well over 300 user-facing lines across `+layout.svelte`, `+page.svelte`, `about/+page.svelte`, `app/+page.svelte`, `Connect.svelte`, `UsbClaimNote.svelte`, `FirmwareDialog.svelte`, `Install.svelte`, `MarketplaceInstall.svelte`, `Overview.svelte`, `BootStart.svelte`, `ModReview.svelte`, `Developer.svelte`, `ModCatalog.svelte`, `ModDetail.svelte`, `ModCard.svelte`, `AvailableMod.svelte`, `ModAttestations.svelte`, `ExternalPanel.svelte`, `Logs.svelte`, `Remote.svelte`, `UpdateNotice.svelte`, `Working.svelte`, and legacy panels). Safety instructions (Try vs Install to keep, Start at power-on, Uninstall keep/remove settings, Zadig/WinUSB `BULK Interface (Interface 4)` `2CA3 0020 04`, replug after ADB silence, root shell warnings), disclaimers (not affiliated/authorized/endorsed by DJI or tinkerglass; ADB/warranty/DJI account warning; Cloudflare Web Analytics notice), and credits are accurate and safe. Neither `+page.svelte` nor `about/+page.svelte` claims the fork currently improves reception (raw-signal recording is described as a developer tool; lower latency / reception work is explicitly marked "In development"). Rough spots noted in **MINOR-6** (`Showing 8 of 8 mod` / `Selected: 3 mod`, `Build by`, and `"A Thai web installer — this whole website"` shown on the English edition).
4. **Two editions on one origin**:
   - **Bug found (MAJOR-1)**: On a user's first visit to `/TinkerGlassModTangzlolFPV/en/` while the Thai service worker (`/TinkerGlassModTangzlolFPV/`) is active, `update.svelte.ts` mistakes the Thai controller for `/en/`'s own controller, causing an unwanted reload or a false `"tinkerglass was updated in another tab."` banner.
   - Cache isolation (`offline.ts:48,57,90`) is safe because `cacheName` appends a trailing space after `base.pathname` (`"tinkerglass /TinkerGlassModTangzlolFPV/ "` does not prefix `"tinkerglass /TinkerGlassModTangzlolFPV/en/ "`).
   - Thai SW `fetch` lets `/en/*` pass through to the network untouched.
   - Concatenated `_redirects` rules have disjoint prefixes (`/TinkerGlassModTangzlolFPV/mod/...` vs `/TinkerGlassModTangzlolFPV/en/mod/...`, 20 rules total).
   - Shared `localStorage` (`tg.dev`, `tg.scan`, `tg.rate`, `dismissedKey`, `PanelPreferences`, screencast format), IndexedDB (`AdbWebCredentialStore("tinkerglass")`), and Web Lock (`BUSY_LOCK`) are safe and beneficial across editions.
5. **Language switch link**: Default build without `--lang-other` renders nothing (verified). However, clicking the switch during `app.busy` interrupts a running goggles operation in one click, and the connected-device warning both misses normal control-link connections (`app.dev` is `null`) and relies on a `title` tooltip (**MAJOR-2**). It also drops query strings on `/mod/:host/:owner/:repo` (**MINOR-1**) and omits `rel="alternate"` (**MINOR-2**).
6. **`build-tangzlol.sh` & `tg web`**: Bundle byte-identity (`--bundle="$ZIP"` + `cmp`), `MSYS_NO_PATHCONV=1` with in-repo relative `$ZIP`, and `git status --porcelain` check are sound. Issues: `TG_LANG_MISSING` env leak (**MAJOR-3**), stale single-edition instructions in `DEPLOY.md` and `wrangler.tangzlol.jsonc` (**MAJOR-4**), missing validation on `--lang` / `--lang-other` and `TG_BASE` leak (**MINOR-3**), and no `EXIT` trap for `deploy-bundle.zip` (**MINOR-4**).
7. **AGPL & attribution**: Everything the Thai edition states is preserved in the English edition — AGPL-3.0-or-later and license links, `FORK_REPO_URL` and upstream `REPO_URL`, `toolya - https://toolya.dev` (AGPL section 7(b) notice in footer and About), `natartos`, Zuim & tinkerglass contributors, Analog FPV authors (MacieGx, yi5, LAP87), `NOTICE` and `THIRD-PARTY-NOTICES` (including Noto Sans Thai / OFL), no-warranty notice, and DJI/tinkerglass non-endorsement disclaimers.
8. **What should stop deployment right now**: **MAJOR-1** (false stale banner / unexpected reload on first visit to `/en/` from the live Thai site), **MAJOR-2** (one-click language switch aborting active `app.busy` operations and missing control-link disconnect warning), **MAJOR-3** (`TG_LANG_MISSING` env leak silently shipping Thai in English builds), and **MAJOR-4** (`DEPLOY.md` still instructing a Thai-only deploy). Fix these four before deploying.

---

## Findings

### MAJOR-1 — First visit to `/en/` under an active Thai service worker triggers an unwanted reload or a false "updated in another tab" banner
- **Location**: `host/web/src/lib/update.svelte.ts:45-60`
- **What is wrong**: Because `/TinkerGlassModTangzlolFPV/en/` sits inside the Thai service worker's scope (`/TinkerGlassModTangzlolFPV/`), when a user visits the Thai edition first (including every user updating from the currently live Thai-only site) and switches to `/en/`, the `/en/` document initially loads controlled by the Thai worker (`navigator.serviceWorker.controller.scriptURL` ends in `/TinkerGlassModTangzlolFPV/service-worker.js`). `updates.start()` uses `!!sw.controller` (lines 45 and 54) assuming any controller belongs to *this* registration:
  - When the brand-new `/en/` worker finishes installing (`w.state === "installed"`), `sw.controller` is truthy (the Thai worker), so `this.waiting = w` is set. If idle and within `AUTO_MS` (10 s), `this.reload()` runs, posting `SKIP_WAITING` and causing an unnecessary extra full-page reload right after switching to English.
  - If precaching the `/en/` bundle takes ≥ 10 s (slow connection, since `fill()` uses `cache: "reload"`) or `!this.idle()` (user already clicked Connect / is busy), `this.switching` remains `false`; because `/en/` has no `reg.active` yet, the new worker immediately activates and calls `clients.claim()`, firing `controllerchange` with `controlled === true` and setting `this.stale = true` — displaying a false `"tinkerglass was updated in another tab."` banner on the user's first visit to `/en/`.
- **Suggested fix**: Check whether `sw.controller` actually belongs to this edition's worker URL (`workerUrl.href`):
  ```ts
  const workerUrl = new URL("service-worker.js", scope);
  reg = await sw.register(workerUrl, { scope: scope.pathname, type: "module" });
  const isOwn = () => sw.controller?.scriptURL === workerUrl.href;

  let controlled = isOwn();
  sw.addEventListener("controllerchange", () => {
    if (this.switching) location.reload();
    else if (controlled && isOwn()) this.stale = true;
    controlled = isOwn();
  });
  const track = (w: ServiceWorker | null) => {
    if (!w) return;
    const check = () => {
      if (w.state === "installed" && isOwn()) {
        ...
  ```

### MAJOR-2 — Language switch can interrupt a running goggles operation (`app.busy`) in one click, and its connected-device warning misses control-link connections and is tooltip-only
- **Location**: `host/web/src/routes/+layout.svelte:94-97`
- **What is wrong**:
  1. Unlike `UpdateNotice.svelte:14` (`disabled={!!app.busy}`), the language switch `<a class="lang">` stays enabled while `app.busy` is active (install, update, uninstall, boot-start write, config save). One accidental click/tap triggers `data-sveltekit-reload`, tearing down the WebUSB session mid-operation.
  2. The warning condition checks `app.dev` (`title={app.dev ? ... : ...}`), which is `null` during normal connected operation over the control link (`app.link` / `app.g` / `connection.connected`, see `host/web/src/lib/app.svelte.ts:69-77, 257-260`). So when mods are running normally over USB, even the tooltip gives the disconnected message.
  3. A `title` tooltip never appears on touchscreens (Android Chrome + USB OTG) and does not stop a single click on desktop.
- **Suggested fix**:
  - Track connected state via `connection.connected || !!app.dev || !!app.link` (also worth aligning `updates.idle` on line 18 to `!connection.connected && !app.dev && !app.busy`).
  - While `app.busy` is truthy, disable navigation (render a disabled `<span>` or set `aria-disabled="true"` and call `e.preventDefault()` in `onclick`).
  - When connected (and not busy), ask for confirmation in `onclick` (e.g. `if (connected && !confirm(switchWarn)) e.preventDefault()`) so a single tap cannot silently drop the goggles' USB connection.

### MAJOR-3 — Leaked `TG_LANG_MISSING` environment variable silently disables the fail-closed translation check
- **Location**: `host/web/lang-overlay.ts:30, 44-48`; `host/cli/src/web.ts:283`; `host/web/build-tangzlol.sh:15, 20`
- **What is wrong**: `lang-overlay.ts` only throws on missing translations when `process.env.TG_LANG_MISSING` is unset. `host/cli/src/web.ts:283` deletes `TG_LANG` and `TG_LANG_OTHER`, but neither `web.ts` nor `build-tangzlol.sh` clears `TG_LANG_MISSING`. If `TG_LANG_MISSING` is exported in the shell from earlier translation work, an English build silently succeeds and ships untranslated Thai lines.
- **Suggested fix**: Delete `env.TG_LANG_MISSING` in `host/cli/src/web.ts` (alongside `TG_LANG` and `TG_LANG_OTHER`) unless explicitly opted in, and clear `TG_LANG_MISSING` (plus `VITE_TG_SOURCE`, `VITE_TG_PR`, `VITE_TG_DEV`, `TG_BASE`) at the top of `host/web/build-tangzlol.sh` with `unset`.

### MAJOR-4 — `DEPLOY.md` and `wrangler.tangzlol.jsonc` still document single-edition Thai-only deploy steps
- **Location**: `docs/tangzlol/DEPLOY.md:17-29`; `host/web/wrangler.tangzlol.jsonc:2-6`
- **What is wrong**: Both files still show the old single-edition commands (`./tg web --build --with-mods --base=/TinkerGlassModTangzlolFPV` and manual `cp` into `deploy/TinkerGlassModTangzlolFPV/`). Following `DEPLOY.md` on a future release would silently remove the English edition and the language switch. The post-deploy verification checklist also omits `/en/`.
- **Suggested fix**: Update `docs/tangzlol/DEPLOY.md` steps 2–4 and `host/web/wrangler.tangzlol.jsonc:2-6` to run `VITE_TZ_REPO=<URL> sh host/web/build-tangzlol.sh`, describe the nested `deploy/TinkerGlassModTangzlolFPV/en/` layout, and add post-deploy checks for `/en/`, `/en/app/`, `/en/mod/local/analog`, `/en/service-worker.js`, `Permissions-Policy: usb=(self)` under `/en/`, and th↔en switching.

---

### MINOR-1 — Language switch drops query string on remote mod detail pages (and assumes `SITE_BASE` prefix)
- **Location**: `host/web/src/routes/+layout.svelte:25`
- **What is wrong**: `host/web/src/routes/mod/[host]/[owner]/[repo]/+page.svelte:8-9` and `[tag]/+page.svelte:8-9` read `?mod=...&sha256=...` from `page.url.searchParams`. `otherLang` only slices `page.url.pathname`, dropping query parameters (and hash), and slices blindly without verifying `page.url.pathname.startsWith(SITE_BASE)`.
- **Suggested fix**: Import `browser` from `$app/environment` (required so SvelteKit prerendering does not throw when accessing `page.url.search`):
  ```ts
  const relPath = $derived(
    SITE_BASE && page.url.pathname.startsWith(SITE_BASE)
      ? page.url.pathname.slice(SITE_BASE.length)
      : page.url.pathname
  );
  const otherLang = $derived(
    OTHER_LANG_BASE ? `${OTHER_LANG_BASE}${relPath}${browser ? page.url.search + page.url.hash : ""}` : ""
  );
  ```

### MINOR-2 — Language switch uses `rel="external"` without standard `rel="alternate"`
- **Location**: `host/web/src/routes/+layout.svelte:95`
- **What is wrong**: The link sets `hreflang` and `lang`, but uses `rel="external"` (a SvelteKit hint already covered by `data-sveltekit-reload`) instead of standard HTML `rel="alternate"`.
- **Suggested fix**: Use `rel="external alternate"` (or `rel="alternate"` alongside `data-sveltekit-reload`).

### MINOR-3 — `tg web` flag validation gaps (`--lang`, `--lang-other`) and `TG_BASE` env leak
- **Location**: `host/cli/src/web.ts:280-289`
- **What is wrong**:
  - Passing `--lang` with no value (`a.flags.get("lang") === true`) is silently ignored instead of throwing a usage error.
  - `--lang-other` is not validated: a trailing `/` (e.g. `--lang-other=/TinkerGlassModTangzlolFPV/en/`) produces double-slash hrefs (`.../en//app/`), and a path without a leading `/` produces broken relative URLs.
  - `env.TG_BASE` is not deleted when `--base` is omitted, allowing a stale shell `TG_BASE` to leak into `vite.config.ts`.
- **Suggested fix**: Validate `a.flags.has("lang")`, normalize/validate `--lang-other` (must start with `/` and strip any trailing `/`), and `delete env.TG_BASE` before checking `--base`.

### MINOR-4 — `build-tangzlol.sh` has no `EXIT` trap for `deploy-bundle.zip` and assumes repo-root CWD
- **Location**: `host/web/build-tangzlol.sh:11-25`
- **What is wrong**: If line 20 (`--lang=en` build) or lines 21–24 fail under `set -eu`, `host/web/deploy-bundle.zip` stays behind until the next full run. Also, running the script from any directory other than the repo root fails ambiguously.
- **Suggested fix**: Add `cd "$(dirname "$0")/../.."` (or check `[ -x ./tg ]`) and `trap 'rm -f "$ZIP"' EXIT` right after `ZIP=$WEB/deploy-bundle.zip`.

### MINOR-5 — Bundled mod web panels (`background`, `osd_fonts`, `pcdisplay`) stay Thai inside the English web app, without disclosure
- **Location**: `mods/background/web/Panel.svelte`, `mods/osd_fonts/web/Panel.svelte`, `mods/pcdisplay/web/Panel.svelte`, `host/web/src/routes/+layout.svelte:96`
- **What is wrong**: These three `Panel.svelte` files (61 Thai lines total) are compiled into the shared `tinkerglass.zip` bundle rather than by `host/web/vite.config.ts` (intentional per `lang-overlay.test.ts:31-32`). Consequently, users of the English website who open **Background**, **OSD Fonts**, or **PC Display** in the web app (`ExternalPanel.svelte`) see Thai UI inside the panel iframe, whereas the switch tooltip only mentions `(the menu on the goggles stays Thai)`.
- **Suggested fix**: Note in the switch tooltip and About page that the goggles' menus and bundled mods' custom settings panels stay in Thai (or localize those 3 panels in a later pass if full English panel UI is desired).

### MINOR-6 — English wording / pluralization rough spots
- **Location**:
  1. `host/web/src/lib/components/ModCatalog.svelte:470-476` (known rough spot): `mod` sits on its own non-Thai line (`L471`, `L476`), producing `"Showing 8 of 8 mod"` and `"Selected: 3 mod"`.
  2. `host/web/src/lib/components/ModAttestations.svelte:108` (`en.json`): `<h4>Build by</h4>` should be `<h4>Built by</h4>`.
  3. `host/web/src/routes/about/+page.svelte:21` and `host/web/src/routes/+page.svelte:85` (`en.json` and Thai source): On the English edition itself, `"A Thai web installer — this whole website, with mods built from this version's own code (so they are fully in Thai)"` / `"A Thai-language install site"` is stale now that the site is bilingual.
- **Suggested fix**:
  1. Move `mod` onto the same line as the count in `ModCatalog.svelte` (`แสดง {visible.length} จาก {available.length} mod` / `เลือกแล้ว {selectedCount} mod`) and translate with pluralization in `en.json` (`{available.length === 1 ? "mod" : "mods"}` / `{selectedCount === 1 ? "mod" : "mods"}`, or simply `mods`).
  2. Change `<h4>Build by</h4>` to `<h4>Built by</h4>` in `host/web/lang/en.json`.
  3. Update both Thai and English copy on `+page.svelte:85` and `about/+page.svelte:21` to describe a Thai/English web installer with Thai-language mods built from this fork's code.

---

### NOTE-1 — Design characteristics & edge cases of `lang-overlay.ts`
- **Location**: `host/web/lang-overlay.ts:16-50`
- **Observation**:
  - `relative(repo, id)` on Windows returns an absolute path (not starting with `".."`) if `id` is on another drive; adding `isAbsolute(file)` alongside `file.startsWith("..")` hardens the out-of-repo guard.
  - `id.includes("?")` is safe for production builds (the only `?` imports in `host/web/src` and `mods/*/web` are `app.css?inline` and `../assets/*.jpg?url`, neither containing Thai), though in `vite dev` HMR a `?t=...` query could bypass the overlay.
  - Whole-line keying prevents giving two identical Thai lines in the same file different English translations (currently only 2 duplicate Thai lines exist, both in `app.svelte.ts` with identical meanings, so no collision today), and any Thai comment added to a source file will fail the English build unless mapped in `en.json`.

### NOTE-2 — Cross-file `app.busy` string coupling between `app.svelte.ts` and `mods/screencast/web/LegacyPanel.svelte`
- **Location**: `host/web/src/lib/app.svelte.ts:962`; `mods/screencast/web/LegacyPanel.svelte:124`
- **Observation**: Both currently match (`"กำลังสลับโหมด USB"` / `"Switching USB"`), so behaviour is intact today. However, `lang-overlay.test.ts` does not enforce agreement between the two files; if one translation is reworded later, the button stops showing `"Switching…"`.
- **Suggested fix**: In a future cleanup, drive that label from a non-localized state (e.g. a boolean or `op.kind`) rather than comparing against `app.busy`'s display string.

### NOTE-3 — Nested-edition offline, `_redirects`, PWA manifest, and origin storage notes
- **Location**: `host/web/src/lib/offline.ts:48, 90, 106-111`; `host/web/src/lib/pwa.ts:46-59`
- **Observation**:
  - `offline.ts:48, 57, 90`: `cacheName(base, "")` ends with a space (`"tinkerglass /TinkerGlassModTangzlolFPV/ "`), so `key.startsWith(prefix)` in the Thai worker's `activate` handler does **not** match or delete `/en/` caches (`"tinkerglass /TinkerGlassModTangzlolFPV/en/ ..."`).
  - Pre-existing gap (both editions): `offline.ts:108` does not match `mod/installed/:id`, whereas `vite.config.ts:37` `_redirects` does; offline navigation to `/mod/installed/:id` therefore falls through to the network.
  - PWA manifests (`pwa.ts`): Both editions have distinct implicit `id`s (`.../app/` vs `.../en/app/`), while sharing `"TinkerGlass Mod Tangzlol_FPV"` / `"TG Tangzlol"`. The Thai PWA's `scope` (`./` → `/TinkerGlassModTangzlolFPV/`) encloses `/en/`, whereas `/en/`'s scope encloses only `/en/`.
  - Shared origin storage (`localStorage`, `AdbWebCredentialStore("tinkerglass")` in IndexedDB, `BUSY_LOCK` in `navigator.locks`) has no conflicts across editions and preserves ADB pairing and settings when switching languages.

### NOTE-4 — `<html lang="en">` on `fallback.html` before client hydration
- **Location**: `host/web/src/app.html:2`; `host/web/src/hooks.server.ts:6-7`; `host/web/src/routes/+layout.svelte:17`
- **Observation**: Prerendered routes get `<html lang="en">` via `hooks.server.ts`, and `+layout.svelte:17` sets `document.documentElement.lang = SITE_LANG` in `onMount`. Whether SvelteKit's `adapter-static` passes `fallback.html` through `hooks.server.ts` could not be verified without building; after building, confirm `deploy/TinkerGlassModTangzlolFPV/en/fallback.html` has `<html lang="en">` (if it stays `th`, client hydration still updates it on mount).

---

## NOT RUN / Not Checked

- **Builds and test suites**: NOT RUN (`node_modules` is not installed in the review checkout, and review is strictly read-only). Specifically NOT RUN: `svelte-check`, `host/web/test` (including `lang-overlay.test.ts` and `site.test.ts`), `host/cli/test`, `sh host/web/build-tangzlol.sh`, and inspection of generated `host/web/deploy/` files (including `en/fallback.html`).
- **Live browser / Service Worker runtime**: NOT RUN (the **MAJOR-1** `update.svelte.ts` finding is derived by static trace against the W3C Service Worker lifecycle; runtime verification of th→en first visit and Thai-only → bilingual upgrade in Chrome is NOT RUN).
- **Cloudflare Workers deployment**: NOT RUN (nested `deploy/` layout, concatenated `_redirects`, single `_headers` covering `/en/*`, Cloudflare Web Analytics injection on `/en/*`).
- **Hardware / WebUSB / ADB**: NOT RUN (no goggles, USB, or `adb` touched; switching language while connected over control link vs ADB not runtime-tested).
- **Linux / macOS shell compatibility**: NOT RUN (`build-tangzlol.sh` tested by inspection only).

---

CONDITIONAL PASS
