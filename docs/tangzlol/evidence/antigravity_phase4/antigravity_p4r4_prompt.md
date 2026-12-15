# Review request — Phase 4 round 4 (changes after your round 3, now deployed)

You are the independent reviewer. Read-only: do not modify, commit or push anything in `C:\Users\thani\tzmod-review\p4r4\repo`
(detached at `a865a90`). Do not install anything, do not run adb, do not touch any USB device, do not deploy or call any Cloudflare
or GitHub API. You may run read-only git commands and plain HTTP GET requests to the public site. Anything you cannot run is NOT RUN.
Write your report to `C:\Users\thani\tzmod-review\p4r4\antigravity_p4r4_report.md` and nothing else.

Context: your round 3 report (`docs/tangzlol/evidence/antigravity_phase4/antigravity_p4r3_report.md`) was CONDITIONAL PASS on
`963b1e9`. The developer's answer and the deployment are `git diff 963b1e9..a865a90`:
- `8754736`: round 3 fixes: MAJOR-1 as user guidance only (`app.svelte.ts` `linkStuck`, `Overview.svelte`, `Connect.svelte`),
  MINOR-1 (`fileIds`), MINOR-2 (`MarketplaceInstall.svelte` defaults use `compatibleManifest`), MINOR-3 (`routes/mods/+page.svelte`).
- `dcc1ba2`, `2523bfd`, `88add06`, `a865a90`: `host/web/vite.config.ts` writes `build/_headers` when a base path is set,
  `host/web/wrangler.tangzlol.jsonc`, `docs/tangzlol/DEPLOY.md`, `.gitignore`, one test line.
On the Owner's order the site built at `88add06` with `--with-mods --base=/TinkerGlassModTangzlolFPV` and
`VITE_TZ_REPO=https://github.com/hyiplistchecker-gif/Tangzlol-FPV-Mod-analog` is live at
https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/ (a static-assets Cloudflare Worker on a route of that path; the main site is another
Worker on the same domain and sends `Permissions-Policy: ... usb=()`). The fork's source is public at that GitHub URL, branch
`tangzlol/main`. Developer-reported: svelte-check 0 errors; `host/web/test` 62 pass, 1 skipped, 0 fail; curl checks of the live pages
200 with `Permissions-Policy: usb=(self)`; the Owner connected the goggles from the live site. Not tested on hardware from the live
site: any install. One request to static.cloudflareinsights.com was seen on a mod details page (Cloudflare's zone-level analytics).

Please check:
1. Do the round 3 fixes do what they say, and did they break anything (types, logic, a default build without `--with-mods`)?
   `linkStuck`: is it set and cleared at the right places, can the Overview note show wrongly or stay forever? Is the Thai clear?
2. `_headers`: is `Permissions-Policy: usb=(self)` for `<base>/*` right and sufficient for WebUSB on that path, and does it weaken
   anything (the upstream site sends no such header; are there headers upstream relies on from its host that this deployment lacks,
   e.g. caching of `_app/immutable`, the service worker, `fallback.html`)? Is writing `_headers` only when `base` is set safe for
   upstream-style builds? Does the service-worker precache test change hide a real problem?
3. `wrangler.tangzlol.jsonc` and `DEPLOY.md`: anything wrong or risky (route pattern `tangzlol-fpv.com/TinkerGlassModTangzlolFPV*`
   also matches longer names; `_redirects` at the assets root; one origin shared with the main site: the WebUSB permission, the
   stored ADB key in the origin's storage and the service worker scope are now shared with or bounded from the main site how)?
4. AGPL-3.0-or-later for the live site: with the public repository and the links the pages show (About page, footer, app page),
   is the corresponding-source offer adequate, given the site is built from `88add06` while the branch head is `a865a90`
   (config and docs only after `88add06`)? Are the credits and upstream NOTICE intact? Any statement that implies DJI or tinkerglass
   endorsement?
5. Optionally, with plain GET requests, spot-check the live site against the repository (version string, source link, headers).
6. Anything that should make the Owner take the site down or restrict it now.

For each finding give: severity (BLOCKER / MAJOR / MINOR / NOTE), file:line, what is wrong, and a concrete suggested fix. Say plainly
what you did not check or could not run. End with one line: PASS, CONDITIONAL PASS, or HOLD.
