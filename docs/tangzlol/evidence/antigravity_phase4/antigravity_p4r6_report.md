# Independent Code Review — Phase 4 Round 6 (Answer to Round 5)

- **Reviewed commit**: `a58af71` (diff `20bc383..a58af71`, 1 commit)
- **Repository**: `C:\Users\thani\tzmod-review\p4r6\repo` (read-only; clean detached `HEAD`, unmodified)
- **Method**: Static code review of the full diff `20bc383..a58af71` and surrounding files (`update.svelte.ts`, `+layout.svelte`, `web.ts`, `build-tangzlol.sh`, `lang-overlay.ts`, `ModCatalog.svelte`, `DEPLOY.md`, `wrangler.tangzlol.jsonc`), plus read-only programmatic verification of all 48 files / 894 entries in `host/web/lang/en.json`.

---

## Verification of Round 5 Fixes

| Round 5 Item | Status | Verification |
|---|---|---|
| **MAJOR-1** (`update.svelte.ts:40-63`) | **FIXED** | `own = () => sw.controller?.scriptURL === worker.href` accurately distinguishes this edition's service worker from an enclosing scope's worker. Verified all cases statically: (1) **Single-edition upstream-style build**: first visit (`own()` false → `controlled` false → activation claims cleanly without reload or stale banner), same-tab update (`own()` true → `this.waiting` set → auto-reload or Reload button → `this.switching` reloads on `controllerchange`), other-tab update (`controlled && own()` true with `this.switching` false → `this.stale = true`), unregister (`own()` false → no false stale banner). (2) **Nested `/en/` first visit under Thai SW**: `sw.controller.scriptURL` is Thai's worker, so `own()` is false, preventing spurious `this.waiting`/reload and preventing `this.stale = true` when `/en/`'s worker claims the page; subsequent updates to `/en/` work normally. |
| **MAJOR-2** (`+layout.svelte:31-34, 104-106, 189`) | **FIXED** | `switchLang` blocks navigation (`e.preventDefault()`) whenever `app.busy` is truthy (`aria-disabled="true"` styled dimmed / `not-allowed`) and prompts with `confirm()` whenever `connection.connected || app.dev` is true (verified `connection.connected` is set for both control-link and ADB connections in `app.svelte.ts:424, 449, 562, 576` and cleared in `disconnect()` at `1069`). **Keyboard users**: Tab reaches `<a href>` (announced disabled via `aria-disabled="true"` when busy) and pressing `Enter` fires `click`, invoking `switchLang` and calling `e.preventDefault()`. **Before JS hydration**: prerendered HTML has a valid `href={otherLang}` and neither `app.busy` nor `connection.connected` can be true before JS runs, so the link works cleanly without hydration. |
| **MAJOR-3** (`web.ts:283`) | **FIXED** | `delete env.TG_LANG; delete env.TG_LANG_OTHER; delete env.TG_LANG_MISSING;` prevents a leaked `TG_LANG_MISSING` from silently disabling the fail-closed check in `tg web` and `build-tangzlol.sh`. |
| **MAJOR-4** (`DEPLOY.md:17-31`, `wrangler.tangzlol.jsonc:1-6`) | **FIXED** | Both now document `VITE_TZ_REPO=<URL> sh host/web/build-tangzlol.sh`, the two-edition layout (`deploy/TinkerGlassModTangzlolFPV/` and `/en/`), the `lang/en.json` update requirement, and post-deploy checks for `/en/`. |
| **MINOR-1** (`+layout.svelte:4, 27-28`) | **FIXED** | Guards `page.url.pathname.startsWith(SITE_BASE)` and appends `browser ? page.url.search + page.url.hash : ""` using `import { browser } from "$app/env"` (consistent with `update.svelte.ts` and `service-worker/index.ts`), preserving `?mod=` / `?sha256=` on mod detail routes without breaking prerendering. |
| **MINOR-2** (`+layout.svelte:104`) | **FIXED** | Uses `rel="external alternate"` with `lang={otherCode}` and `hreflang={otherCode}`. |
| **MINOR-3** (`web.ts:280, 284-294`) | **FIXED** | Clears `env.TG_BASE`, rejects bare `--lang`, and validates `--lang-other` against `/^\/[^?#]*[^/?#]$/`. |
| **MINOR-4** (`build-tangzlol.sh:8, 15`) | **FIXED** | Added `cd "$(dirname "$0")/../.."` and `trap 'rm -f "$ZIP"' EXIT`. |
| **MINOR-5** (`+layout.svelte:106`) | **PARTIALLY ADDRESSED (accepted)** | Switch tooltip now discloses that both the goggles' menu and some mods' settings panels stay Thai. The three bundled `Panel.svelte` panels remain Thai by design. |
| **MINOR-6** (`ModCatalog.svelte:470, 474`, `en.json`) | **FIXED** | `ModCatalog.svelte` now produces `Showing X of Y mod(s)` / `Selected: N mod(s)`; `ModAttestations.svelte` fixed to `Built by`; English `+page.svelte` and `about/+page.svelte` updated to "in Thai and English". Programmatic check of all 48 files / 894 entries in `en.json`: **0 missing entries, 0 stale entries, 0 indentation/tag/expression mismatches, 0 unintended Thai left in English**. |
| **NOTE-1** (`lang-overlay.ts:9, 38`) | **FIXED** | Added `isAbsolute(file)` alongside `file.startsWith("..")`. |

---

## Findings (0 BLOCKER, 0 MAJOR, 0 MINOR, 5 NOTE)

Nothing remains open at **BLOCKER** or **MAJOR**, and no regressions were introduced. Only minor polish notes remain:

### NOTE-1 — Modifier-key clicks on the language switch (`Ctrl`/`Cmd`/`Shift`+click) and pre-existing `updates.idle`
- **Location**: `host/web/src/routes/+layout.svelte:19, 31-34`
- **What is wrong**:
  - `switchLang` triggers `confirm()` (when connected) or blocks (when busy) even on `Ctrl+click` / `Cmd+click` / `Shift+click`, which open the other edition in a new tab/window without reloading the current tab or dropping its USB session.
  - Pre-existing line 19 (`updates.idle = () => !app.dev && !app.busy`) still checks `!app.dev` rather than `!connection.connected && !app.dev`, so a newly connected control-link tab within `AUTO_MS` (10 s) of page load could still auto-reload on an update.
- **Suggested fix**: Optionally add `if (e.metaKey || e.ctrlKey || e.shiftKey || e.altKey) return;` at the top of `switchLang`, and align line 19 to `!connection.connected && !app.dev && !app.busy`.

### NOTE-2 — `build-tangzlol.sh` inherits `VITE_TG_SOURCE` / `VITE_TG_PR` / `VITE_TG_DEV` if exported in the caller's shell
- **Location**: `host/web/build-tangzlol.sh:8-16`
- **What is wrong**: `TG_LANG*` and `TG_BASE` are now cleanly cleared in `host/cli/src/web.ts`, but if a developer has `VITE_TG_SOURCE=preview` or `VITE_TG_DEV=1` exported in their shell, `build-tangzlol.sh` would pass them through and build a preview-banner production site.
- **Suggested fix**: Optionally add `unset VITE_TG_SOURCE VITE_TG_PR VITE_TG_DEV VITE_TG_PR_TITLE` near the top of `host/web/build-tangzlol.sh`.

### NOTE-3 — `--lang-other` regex permits a protocol-relative `//host` path
- **Location**: `host/cli/src/web.ts:285`
- **What is wrong**: `/^\/[^?#]*[^/?#]$/` rejects relative paths, trailing slashes, `?`, `#`, and bare `/`, but still matches `//example.com` (low risk since it is a trusted build-time CLI flag).
- **Suggested fix**: Optionally tighten to `/^\/(?!\/)[^?#]*[^/?#]$/`.

### NOTE-4 — `DEPLOY.md` post-deploy checklist can also mention `/en/` headers and service worker
- **Location**: `docs/tangzlol/DEPLOY.md:31`
- **What is wrong**: Step 4 checks `/TinkerGlassModTangzlolFPV/en/`, `/en/app/`, `/en/mod/local/analog` = 200 and the switch, which is good; explicitly checking `Permissions-Policy: usb=(self)` on `/en/app/` and `/en/service-worker.js` = 200 ensures Cloudflare's single `_headers` rule and nested SW work as expected in production.
- **Suggested fix**: Optionally add `Permissions-Policy: usb=(self)` on `/en/app/` and `/en/service-worker.js` = 200 to bullet 5 of step 4.

### NOTE-5 — Acknowledged round 5 items left as-is
- **Location**: `mods/{background,osd_fonts,pcdisplay}/web/Panel.svelte`; `host/web/src/routes/+page.svelte:85`; `host/web/src/routes/about/+page.svelte:21`; `host/web/src/lib/app.svelte.ts:962` & `mods/screencast/web/LegacyPanel.svelte:124`; `host/web/src/lib/offline.ts:108`
- **Observation**: The 3 bundled `Panel.svelte` files stay Thai (now disclosed in the switch tooltip); the Thai source copy on `+page.svelte:85` and `about/+page.svelte:21` still says `เว็บติดตั้งภาษาไทย` (Thai-only wording) while the English says `in Thai and English`; `app.busy === "Switching USB"` remains a cross-file string match (currently in agreement); and `offline.ts:108` has the pre-existing `mod/installed/:id` offline regex omission. None of these block deployment.

---

## NOT RUN / Not Checked

- **Builds and test suites**: NOT RUN (`node_modules` is not installed in the review checkout; strictly read-only). Specifically NOT RUN: `svelte-check`, `host/web/test`, `host/cli/test`, `sh host/web/build-tangzlol.sh`, and inspection of built `en/fallback.html`.
- **Live browser / Service Worker runtime**: NOT RUN (developer-reported passing in Chrome on `127.0.0.1` for the th→en first-visit SW transition; switch behaviour while connected or `app.busy` not runtime-tested).
- **Cloudflare Workers deployment**: NOT RUN (nested `deploy/` layout, concatenated `_redirects`, single `_headers` covering `/en/*`).
- **Hardware / WebUSB / ADB**: NOT RUN (no goggles, USB, or `adb` touched).
- **Linux / macOS shell compatibility**: NOT RUN (`build-tangzlol.sh` checked by inspection only).

---

PASS
