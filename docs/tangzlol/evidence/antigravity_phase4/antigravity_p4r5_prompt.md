# Review request — Phase 4 round 5 (an English edition of the site; NOT deployed, NOT pushed)

You are the independent reviewer. Read-only: do not modify, commit or push anything in `C:\Users\thani\tzmod-review\p4r5\repo`
(detached at `20bc383`). Do not install anything, do not run adb, do not touch any USB device, do not deploy or call any Cloudflare
or GitHub API. You may run read-only git commands. Anything you cannot run is NOT RUN.
Write your report to `C:\Users\thani\tzmod-review\p4r5\antigravity_p4r5_report.md` and nothing else.

Context: your round 4 report (`docs/tangzlol/evidence/antigravity_phase4/antigravity_p4r4_report.md`) was CONDITIONAL PASS on
`a865a90`; `119f150` and `661c923` answered it and are live at https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/ (Thai only).
The Owner then asked for a Thai/English switch on the website for people who prefer English while installing; the mod on the goggles
stays Thai. This round is `git diff 661c923..20bc383` (2 commits):
- `host/web/lang-overlay.ts`: a Vite plugin (`enforce: "pre"`, `load`). With `TG_LANG=en` it replaces every source line that has
  Thai characters with the line from `host/web/lang/en.json` (`{ file: { thaiLine: englishLine } }`, 48 files, 894 lines); a Thai
  line without an entry fails the build. The Thai sources are unchanged apart from the switch itself.
- `host/web/vite.config.ts`, `host/cli/src/web.ts` (`tg web --lang=th|en --lang-other=/path`), `host/web/src/lib/site.ts`
  (`SITE_LANG`, `OTHER_LANG_BASE`, `SITE_BASE`), `host/web/src/hooks.server.ts` (`<html lang>` of prerendered pages),
  `host/web/src/routes/+layout.svelte` (a link to the same page of the other edition; a full page load).
- `host/web/build-tangzlol.sh`: builds the Thai edition for `/TinkerGlassModTangzlolFPV` and the English one for
  `/TinkerGlassModTangzlolFPV/en` with the same mod bundle into `host/web/deploy` (the English edition nested in the Thai one's
  directory; `_redirects` of both concatenated; one `_headers` for `/TinkerGlassModTangzlolFPV/*`).
- `host/web/test/lang-overlay.test.ts`: every Thai line of every site source has an entry, no stale entry, the English line has the
  same indentation, tag sequence and innermost `{…}` expressions (strings removed), no Thai left except the switch label.
The English text was written by the developer's translation subagents from the upstream English originals (`upstream/main`) where
they exist, new text for fork-only strings. It has not been reviewed by a person.
Developer-reported: svelte-check 0 errors; `host/web/test` 65 pass, 1 skipped, 0 fail; `host/cli/test` 82 pass, 4 fail, the same 4
with and without this change; both editions built with the script; in a real Chrome on 127.0.0.1 each edition got its own service
worker (scopes `/TinkerGlassModTangzlolFPV/` and `/TinkerGlassModTangzlolFPV/en/`), its own cache, and its pages were controlled by
its own worker; the switch went th→en→th on the same page; the only Thai left in the English build output is the switch label.
NOT RUN: anything on hardware with the English edition; the nested layout on Cloudflare (`_redirects`, `_headers`, routes); an
update from the currently live Thai-only version; Linux/macOS.

Please check:
1. `lang-overlay.ts`: is replacing whole lines in `load` sound (ids with queries, Svelte virtual modules, source maps, line endings,
   files outside the repo, the mods' `web/` panels pulled in by `import.meta.glob`, the service worker build, SSR/prerender vs client
   builds both seeing the same text)? Can an English build silently ship a Thai or half-translated page, or a Thai build ship English?
2. `lang/en.json` against the sources: find lines where the English changes behaviour and not only text: a string that is compared,
   matched by a regex, used as a key or `{#each}` key, an error message another module tests, `app.busy` labels
   (`app.svelte.ts` `guard(...)`) versus their readers (e.g. `mods/screencast/web/LegacyPanel.svelte` `app.busy === ...`),
   `core-th.ts` and `mod-th.ts` now being identity tables in the English edition, `firmware.ts`, `webadb.ts`, `mod-details.ts`,
   `mod-catalog.ts`. Report every mismatch between two files that must agree.
3. Meaning: spot-check at least 60 lines across the app flow (Connect, Install/MarketplaceInstall, Overview, BootStart, ModReview,
   Developer, the home and About pages, the footer) for wrong, misleading or unsafe English: especially safety text (Try vs Install
   to keep, boot start, uninstall, Zadig/WinUSB Interface 4, replug after ADB silence), the disclaimers (not endorsed by DJI or
   tinkerglass), credits and licence text (tinkerglass, toolya - https://toolya.dev, natartos, the mods' authors, AGPL), and any
   claim that the fork improves reception (must not be claimed). Known rough spot: "Showing 8 of 8 mod" / "Selected: 3 mod".
4. Two editions on one origin: service worker scopes and caches (`host/web/src/lib/offline.ts`, `update.svelte.ts`): can the Thai
   worker serve or delete anything of `/en/` or the reverse, including on the first visit to `/en/` before its worker is active and
   during an update; `mod/` navigations and the `fallback` page under `/en/`; `_redirects` order; the web manifest / installed-app
   scope of both; shared localStorage/IndexedDB (ADB key, settings) between editions: any harm when a user switches language?
5. The switch link: correct target on every route including `mod/...` detail pages (fallback), with a connected device (the page
   reloads and the USB connection is dropped: is the user warned, can a running operation be interrupted by one click?), `rel`,
   `hreflang`, `lang`, and what a default upstream-style build without `--lang-other` shows (must be nothing).
6. `build-tangzlol.sh` and `tg web`: anything wrong or risky (env leaking from the shell, the bundle being identical in both
   editions, the clean-tree check, Git Bash path conversion, leftover `deploy-bundle.zip`), and does `DEPLOY.md` now mislead
   (it still describes the single-edition steps)?
7. AGPL and attribution in the English edition: is everything the Thai edition states still stated?
8. Anything that should stop the Owner from deploying this.

For each finding give: severity (BLOCKER / MAJOR / MINOR / NOTE), file:line, what is wrong, and a concrete suggested fix. Say plainly
what you did not check or could not run. End with one line: PASS, CONDITIONAL PASS, or HOLD.
