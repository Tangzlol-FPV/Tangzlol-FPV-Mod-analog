# Antigravity review — Phase 14 round 1: Tangzlol-FPV test pages (`analog 0.3.6-1.native`)

- **Reviewed commit**: `5bdf8460e862852bb6010bd093ceefc57d1e13e7` (base `c5700dea`)
- **Diff**: `changes_c5700dea_to_5bdf8460.diff` (3 commits, 6 files: `.gitignore`, `host/web/build-tangzlol-test.sh`, `host/web/build-tangzlol.sh`, `host/web/lang/en.json`, `host/web/src/lib/site.ts`, `host/web/src/routes/+layout.svelte`)
- **Built artifact reviewed**: `built-test-page/` (`wrangler.jsonc` + `assets/`)
- **Live config compared**: `live-site-wrangler.tangzlol.jsonc`

## Summary verdict

Nothing blocks deploying `built-test-page/` now. There are no `BLOCKER` or `MAJOR` findings. The generated Worker configuration, routes, bundle, service workers, banner, and empty tester-count API are all consistent and isolated from the live site. The findings below are `MINOR` hardening/hygiene items (mostly for future test builds and reuse of the scripts) and `NOTE`s.

## Checks performed (read-only)

1. Verified `git rev-parse HEAD` = `5bdf8460e862852bb6010bd093ceefc57d1e13e7` and `git status --porcelain` clean; `git diff c5700dea..5bdf8460 --stat` matches the diff file.
2. Verified bundle SHA-256 for both TH and EN `bundle/tinkerglass.zip`:
   `7E604AAD3E555406ED9A1A72BC2BA34F202946E444FA45008B8DB19112D0CC77` (matches prompt).
3. Inspected `files/mods/analog/release.json` inside `tinkerglass.zip`: `mod.manifest.id=analog`, `mod.manifest.version=0.3.6-1.native`, `mods/analog/bin/analog_view` `237888` bytes, `mods/analog/assets/radio_hook.bin` `23884` bytes.
4. Scanned all text files under `built-test-page/assets/`:
   - No occurrences of `Program Files`, `MSYS`, `/c/Users`, `VITE_TZ_`, or Windows user paths.
   - No `/api/testers` or test-path `/api` endpoint strings; compiled `testers.ts` in both TH (`_app/immutable/chunks/DYh20Biz.js`) and EN (`en/_app/immutable/chunks/BL2eEFAf.js`) has `api: `` ` (empty string). The only `/api` match is the upstream `https://api.tinkerglass.org` marketplace URL; `tz.tester` appears only in the `testers.ts` helper (unreachable when `api` is `""`) and in the `about/` prose.
   - Verified `<meta name="robots" content="noindex, nofollow"/>`, `data-testid="test-build"`, and commit link `.../tree/5bdf8460e862852bb6010bd093ceefc57d1e13e7` in SSR pages (`index.html`, `about/index.html`, `mods/index.html` for both TH and EN), and verified their absence in static HTML of CSR-only pages (`app/index.html`, `app/install/index.html`, `fallback.html` for both TH and EN).
   - Verified `_headers` covers `/TinkerGlassModTangzlolFPV/test/0.3.6-1/*` with `Permissions-Policy: ... usb=(self) ...`, and `_redirects` covers only `/TinkerGlassModTangzlolFPV/test/0.3.6-1/...` and `.../en/...`. No leftover `_headers`/`_redirects` in subdirectories.
   - Verified language switch links: TH `index.html` links `/TinkerGlassModTangzlolFPV/test/0.3.6-1/en/`, EN `index.html` links `/TinkerGlassModTangzlolFPV/test/0.3.6-1/`.
   - Verified back-links: TH banner links `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/`, EN banner links `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/en/`.
5. Ran `node --test repo/host/web/test/offline.test.ts repo/host/web/test/lang-overlay.test.ts` (Node `v24.20.0`): **9 pass / 0 fail**.
6. Loaded both built `service-worker.js` files (TH and EN) directly against `repo/host/web/test/fakeworker.ts` (in memory, no repo changes):
   - TH cache name: `tinkerglass /TinkerGlassModTangzlolFPV/test/0.3.6-1/ 1797734042002`, `64` entries, `missing: []`, `extra: []`, `swHasSha: true`, `appHasSha: true`, `hitOther: false`, `hitLive: false`, `hitLiveMod: false`, `modIsFallback: true`.
   - EN cache name: `tinkerglass /TinkerGlassModTangzlolFPV/test/0.3.6-1/en/ 1797734057834`, `64` entries, `missing: []`, `extra: []`, `swHasSha: true`, `appHasSha: true`, `hitOther: false`, `hitLive: false`, `hitLiveMod: false`, `modIsFallback: true`.
   - Separate Node invocations confirmed both TH and EN reject a mismatched `bundle/tinkerglass.zip` with `is not the bundle this version was built with (a deploy in progress?)`. (Note: importing the same `service-worker.js` path twice in a single Node process with different query strings only executed the first module load, so the second `fakeWorker` received 0 requests; separate invocations ran cleanly.)
7. Verified Cloudflare Workers route-precedence and Worker naming rules against `developers.cloudflare.com` documentation via web search.
8. Verified `MSYS2_ARG_CONV_EXCL` / `MSYS2_ENV_CONV_EXCL` semicolon-delimited prefix-matching syntax via web search.

## Answers to review questions

### 1. Live site impact
- **Build (`host/web/build-tangzlol.sh`)**: With `TZ_BASE`, `TZ_OUT`, `TZ_API`, and `TZ_MAIN` unset in a clean shell, `BASE` defaults to `/TinkerGlassModTangzlolFPV`, `VITE_TZ_API` defaults to `/TinkerGlassModTangzlolFPV/api` (`${TZ_API-$BASE/api}` without colon, so empty `TZ_API=` yields `""` while unset yields `$BASE/api`), `OUT` defaults to `host/web/deploy`, and the deploy hint prints when `TZ_OUT` is unset. `MSYS2_ARG_CONV_EXCL="--base=;--lang-other="` and `MSYS2_ENV_CONV_EXCL=VITE_TZ_` use valid MSYS2 prefix syntax and preserve the base/lang/VITE_TZ values while still converting `./tg`'s `$MAIN` path for Windows Node. See **MINOR 1** for leaked `VITE_TZ_TEST*` env vars in a dirty shell.
- **Routes**: Live Worker routes (`live-site-wrangler.tangzlol.jsonc:22-25`) are `tangzlol-fpv.com/TinkerGlassModTangzlolFPV` and `tangzlol-fpv.com/TinkerGlassModTangzlolFPV/*`. Test Worker routes (`built-test-page/wrangler.jsonc:8-11`) are `tangzlol-fpv.com/TinkerGlassModTangzlolFPV/test/0.3.6-1` and `tangzlol-fpv.com/TinkerGlassModTangzlolFPV/test/0.3.6-1/*`. Cloudflare routes the most specific pattern regardless of order. Because the wildcard is strictly after `0.3.6-1/`, the test Worker cannot capture any live-site path (`/`, `/en/*`, `/api/*`, `/app/*`, `/mods/*`, `/about/*`) or sibling test version (e.g., `/test/0.3.6-10`). The test Worker has no `main`, no `d1_databases`, and no `ratelimits`, so it cannot touch the live Worker or its D1 tester count.

### 2. Same origin, nested path (SW, caches, controller, update prompt, `mod/` fallback, storage, ADB key)
- **Caches & activation (`host/web/src/lib/offline.ts:48,57,90`)**: Prefixes are `tinkerglass /TinkerGlassModTangzlolFPV/ `, `tinkerglass /TinkerGlassModTangzlolFPV/en/ `, `tinkerglass /TinkerGlassModTangzlolFPV/test/0.3.6-1/ `, and `tinkerglass /TinkerGlassModTangzlolFPV/test/0.3.6-1/en/ `. The trailing `/` and space keep every prefix strictly disjoint, so no SW can delete another's cache (including future `0.3.6-1` vs `0.3.6-10`).
- **Fetch & `mod/` fallback (`host/web/src/lib/offline.ts:98-113`)**: `precached` matches only that build's URLs, and the `mod/` fallback checks `url.pathname.startsWith(`${base.pathname}mod/`)`. The live SW will not intercept `/test/0.3.6-1/...`, and the test TH SW will not intercept `/en/` or live paths.
- **Controller & update prompt (`host/web/src/lib/update.svelte.ts:48-71`)**: `own()` compares `sw.controller?.scriptURL === worker.href`. On first visit to the test page when the live SW already controls the path, `own()` is `false` until the test SW activates and claims the client; `this.waiting` is not set and `controllerchange` does not set `this.stale = true`. Once claimed, the live SW's `clients.claim()` does not affect clients matching the more specific test scope. See **MINOR 2** on `sw.ready`.
- **`localStorage`, ADB key, Web Locks**:
  - `AdbWebCredentialStore("tinkerglass")` (`host/web/src/lib/webadb.ts:54`): same origin intentionally shares the WebUSB grant and IndexedDB ADB key across live and test pages. Concurrent USB access is already guarded by `DeviceBusyError` (`webadb.ts:42-45`).
  - `BUSY_LOCK = "tinkerglass-busy"` (`host/web/src/lib/update.svelte.ts:10`, `host/web/src/lib/app.svelte.ts:1112`): shared per origin, which is beneficial — prevents a SW switch reload in one tab while another tab (live or test) is busy.
  - `localStorage` keys (`tg.dev`, `tg.scan`, `tg.rate`, `tg.crash.dismissed`, `tinkerglass.panel.<id>.preferences`): benign preferences shared across live and test pages (`tg.dev`/`tg.scan` toggled on one also apply to the other; `tg.crash.dismissed` hides the same `last_crash` across both). `tz.tester` is never read or written on the test page because `VITE_TZ_API` is compiled to `""`.

### 3. The test page itself
- **Banner (TH & EN)**: `host/web/src/routes/+layout.svelte:58-69` and `host/web/lang/en.json:819-822` accurately warn that `analog 0.3.6-1.native` is for co-developers, not yet tried on goggles or test-flown, installing replaces the usual version on the goggles, and going back means installing again from the main site, with links to the matching language edition of the live site and the exact commit. See **MINOR 4**, **MINOR 5**, and **NOTE 3** for minor nuances.
- **`noindex`**: Present as `<meta name="robots" content="noindex, nofollow"/>` in SSR pages (`index.html`, `about/index.html`, `mods/index.html` in both editions), but absent from static HTML of CSR-only pages and from `_headers`. See **MINOR 3**.
- **No tester count**: Verified `api: `` ` in both TH and EN bundles (`DYh20Biz.js`, `BL2eEFAf.js`). Neither `reportTester` nor `testerCounts` will make network calls or touch `tz.tester`.
- **AGPL source link**: Banner links `https://github.com/hyiplistchecker-gif/Tangzlol-FPV-Mod-analog/tree/5bdf8460e862852bb6010bd093ceefc57d1e13e7` (exact commit). See **NOTE 4** for repo-root and `release.json` links.
- **Generated `wrangler.jsonc`**: Assets-only (`assets.directory: "./assets"`), `name: "tinkerglass-mod-tangzlol-fpv-test-0-3-6-1"` (41 chars, valid), `workers_dev: false`, `preview_urls: false`, specific routes only, no `main`, no D1, no rate limits. See **NOTE 1** for `compatibility_date` and `observability`.

### 4. `build-tangzlol-test.sh`
- Writes only to `host/web/deploy-test/$VER` (gitignored via `.gitignore:9`) and deploys nothing.
- Does not overwrite live-site outputs (`host/web/deploy/`) or live `wrangler.tangzlol.jsonc` (still writes shared scratch outputs `host/web/static/bundle/tinkerglass.zip` and `host/web/build/` during build, both gitignored).
- Version validation, Worker-name collision/validity rules, remote-push check, and JSONC comment interpolation have edge-case gaps for future invocations; see **MINOR 6**, **MINOR 7**, and **MINOR 8**.

### 5. Should anything stop deploying `built-test-page/` now?
No. None of the findings affect the safety or correctness of `built-test-page/` for `0.3.6-1` right now.

---

## Findings

### MINOR

- **MINOR 1 — `host/web/build-tangzlol.sh:14,22,28`** — *Origin: new in `dfad6965`*
  `build-tangzlol.sh` sets `VITE_TZ_TEST_MAIN` only when `TZ_MAIN` is non-empty, and never clears `VITE_TZ_TEST`, `VITE_TZ_TEST_MAIN`, or `VITE_TZ_TEST_SOURCE` when building the live site. Reusing a shell that already exported any of those variables would leak the test banner, `noindex, nofollow`, or test source link into a live-site build.
  **Fix**: When `TZ_MAIN` is empty/unset (or unless explicitly building a test page), run `unset VITE_TZ_TEST VITE_TZ_TEST_MAIN VITE_TZ_TEST_SOURCE` before invoking `./tg web --build`.

- **MINOR 2 — `host/web/src/lib/update.svelte.ts:72`** — *Origin: pre-existing*
  `void sw.ready.then(() => (this.offline = true));` resolves immediately to the live site's active registration if one already controls the nested URL, before the test page's own service worker finishes caching. Currently `updates.offline` is not read anywhere in `host/web/src/`, so there is no user-visible effect today.
  **Fix**: Set `this.offline = true` when `reg.active?.state === "activated"` (or on `reg.installing`/`reg.waiting` `statechange` to `"activated"`), rather than awaiting `navigator.serviceWorker.ready`.

- **MINOR 3 — `host/web/src/routes/+layout.svelte:48` and `host/web/vite.config.ts:41-44` (`built-test-page/assets/_headers:1-6`)** — *Origin: new in `dfad6965` (interaction with pre-existing CSR routes)*
  Because `routes/app/+page.ts:1` and `routes/app/install/+page.ts:1` set `ssr = false`, the prerendered HTML of `/app/`, `/app/install/`, and `fallback.html` (both TH and EN) contains no `<meta name="robots" content="noindex, nofollow"/>` until client JS executes. `_headers` also has no `X-Robots-Tag`, so non-JS crawlers or requests for static assets (e.g., `tinkerglass.zip`) receive no `noindex` signal.
  **Fix**: When building a test page, emit `X-Robots-Tag: noindex, nofollow` under `${base}/*` in `_headers` (e.g., in `vite.config.ts` when `process.env.VITE_TZ_TEST` is set, or appended in `build-tangzlol-test.sh`).

- **MINOR 4 — `host/web/src/routes/+layout.svelte:64-65`, `host/web/lang/en.json:821` (and `host/web/src/lib/mod-review.ts:17-20`, `host/web/src/lib/app.svelte.ts:143-156`)** — *Origin: new in `dfad6965` (interaction with existing review flow)*
  The banner states "To go back to the usual version, install again from the main site." With `analog 0.3.6-1.native` installed, `app.update` uses `platformUpdateFor` (core/platform only), and `0.5.0-dev-5bdf8460` vs another `0.5.0-dev-<sha>` compares as `0` in `compareVersions` (`host/core/src/plan.ts:275`), so the main site can replace `analog` via the `/app/install` marketplace review flow (`app.svelte.ts:733-742`), where `changeAction` (`mod-review.ts:17-20`) labels going back to an older semver (such as `0.3.5`) as a `"downgrade"`. If a future test build ever bumps the platform or a core module version ahead of the live site, the live site would instead require Developer Mode to downgrade (`app.svelte.ts:679,785-786`).
  **Fix**: Optionally clarify in the banner that going back opens the review/replace step (and may be shown as a downgrade / require Developer Mode if the platform version moved ahead). Also clarify that "Try" ("ลอง") lasts only until reboot while "Install" ("ติดตั้ง") replaces the installed mod.

- **MINOR 5 — `host/web/src/routes/about/+page.svelte:70-74`, `host/web/src/routes/+page.svelte:92-100` (built `about/index.html`, `en/about/index.html`, `index.html`, `en/index.html`)** — *Origin: pre-existing pages, surfaced by test build*
  On the test page, `about/` unconditionally says that trying/installing sends `tz.tester` to `tangzlol-fpv.com` even though `VITE_TZ_API` is `""` and nothing is sent. Also, the "Latest updates" / changelog sections still stop at `Analog FPV 0.3.5`, and `manifest.webmanifest` keeps the live site's `name`/`short_name` (`TinkerGlass Mod Tangzlol_FPV` / `TG Tangzlol`; distinct `start_url` scopes it as a separate PWA, but it is visually indistinguishable if installed).
  **Fix**: Gate the `about/` tester-count paragraph on `TEST_LABEL` (or `TESTERS_API`), and optionally reflect `TEST_LABEL` in `manifest.webmanifest` (`pwa.ts`).

- **MINOR 6 — `host/web/build-tangzlol-test.sh:17,30`** — *Origin: new in `dfad6965`*
  The `<version>` check allows trailing `-`/`.`, leading `-`, and unbounded length, even though Cloudflare Worker names must be `<= 63` characters, `[a-z0-9-]`, and cannot start or end with `-` (the prefix `tinkerglass-mod-tangzlol-fpv-test-` is 34 chars, leaving 29 chars for `<version>`). Worse, `tr 'A-Z.' 'a-z-'` collapses distinct versions onto the same Worker name: e.g., `0.3.6-1` and `0.3.6.1` (or `v1` and `V1`) both become `tinkerglass-mod-tangzlol-fpv-test-0-3-6-1`, so deploying the second silently overwrites the first Worker and replaces its routes. (Does not affect `0.3.6-1` today.)
  **Fix**: Reject `<version>` longer than 29 chars, ending in `-` or `.`, starting with `-`, or containing `..`/`--`; restrict `<version>` to lowercase or avoid mapping `.` and `-` ambiguously (e.g., encode `.` as `p` or `dot`, or normalize and reject duplicates / check `wrangler` name length).

- **MINOR 7 — `host/web/build-tangzlol-test.sh:22`** — *Origin: new in `dfad6965`*
  `git branch -r --contains "$HEAD"` accepts any local remote-tracking ref — including a stale ref, a private remote, or a remote different from `VITE_TZ_REPO` — rather than confirming `HEAD` is actually published on `VITE_TZ_REPO`.
  **Fix**: Check reachability against the remote matching `VITE_TZ_REPO` (or document that the caller must `git fetch` and confirm `HEAD` is pushed to the public `VITE_TZ_REPO` remote before building).

- **MINOR 8 — `host/web/build-tangzlol-test.sh:32`** — *Origin: new in `dfad6965`*
  `$LABEL` is written unescaped into a JSONC `//` comment line; a newline in `$LABEL` would break out of the comment and inject JSONC. (Not triggered by `"analog 0.3.6-1.native"`.)
  **Fix**: Reject control characters/newlines in `LABEL` (e.g., strip `\r`/`\n` with `tr -d '\r\n'` before writing the comment).

### NOTE

- **NOTE 1 — `built-test-page/wrangler.jsonc:4` / `host/web/build-tangzlol-test.sh:35`** — *Origin: new in `dfad6965`*
  `compatibility_date` is set to `"2026-12-03"` (matching `live-site-wrangler.tangzlol.jsonc:11`) rather than today's date (`2026-12-20`), and `observability.enabled` / `observability.traces.enabled` are not set. Per Cloudflare Workers defaults, flagging this for awareness; impact is minimal because this Worker is static-assets-only with no `main` script.

- **NOTE 2 — `host/web/build-tangzlol.sh:21,32`** — *Origin: pre-existing / `dfad6965`*
  Line 21 runs `rm -rf "$OUT"` without guarding a manually passed dangerous `TZ_OUT` (safe when called by `build-tangzlol-test.sh`, which enforces `host/web/deploy-test/$VER`). Line 32's comment still reads `# /TinkerGlassModTangzlolFPV/* in _headers covers /en`, which is slightly stale when `TZ_BASE` is set (the generated `_headers` actually uses `${TZ_BASE}/*`, which still covers `${TZ_BASE}/en`).

- **NOTE 3 — `host/web/src/routes/+layout.svelte:62`** — *Origin: new in `dfad6965`*
  The banner text ("not yet tried on goggles or test-flown") accurately matches current status. Once hardware testing occurs on a future test build, consider making that phrasing configurable if the test page stays up for co-developers.

- **NOTE 4 — `built-test-page/assets/TinkerGlassModTangzlolFPV/test/0.3.6-1/index.html:32,35` and `files/mods/analog/release.json` in `tinkerglass.zip`** — *Origin: pre-existing / `dfad6965`*
  The test banner links the exact commit (`.../tree/5bdf8460e862852bb6010bd093ceefc57d1e13e7`), satisfying AGPL exact-source linking. The hero/about/footer links (`FORK_REPO_URL`) point to the repo root, and `analog`'s `release.json` inside the bundle carries `links.source` pointing to `.../tree/tangzlol/main/mods/analog` (pre-existing in `mods/analog/mod.json`).

## NOT RUN

- `host/web/test/site.test.ts` (failed to import `fflate` because `repo/` has no `node_modules`; nothing was installed per read-only rules). Built `service-worker.js` files were checked directly via `fakeworker.ts` as noted above instead.
- `build-tangzlol.sh` / `build-tangzlol-test.sh` execution (clean live-site rebuild in Git Bash on Windows, and Linux test suite).
- Typecheck (`tsc` / `svelte-check`).
- Browser rendering, live service-worker registration/update transitions across live and test tabs, Cloudflare route deployment behavior, `wrangler deploy`, remote git check of `5bdf8460` on GitHub, and any goggles/USB/flight tests.

PASS
