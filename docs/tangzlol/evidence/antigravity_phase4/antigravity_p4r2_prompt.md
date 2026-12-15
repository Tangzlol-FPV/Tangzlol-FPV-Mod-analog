# Review request — Phase 4 round 2 (the fork's Thai web installer, `host/web`)

You are the independent reviewer. Read-only: do not modify, commit or push anything in `C:\Users\thani\tzmod-review\p4r2\repo`
(detached at `b2d2e27`). Do not install anything, do not run adb, do not touch any USB device. You may run read-only git commands.
node_modules is not in this clone; anything you cannot run is NOT RUN. Write your report to
`C:\Users\thani\tzmod-review\p4r2\antigravity_p4r2_report.md` and nothing else.

Context: round 1 (your report: `docs/tangzlol/evidence/antigravity_phase4/antigravity_p4r1_report.md`, verdict HOLD on `47c087a`)
found BLOCKER-1 (a `--with-mods` site sent every install after the first one to upstream's marketplace), BLOCKER-2 (AGPL: the
fork's source must be public before the site is), MAJOR-1..3 and MINOR-1..4. The developer's answer is `git diff 47c087a..b2d2e27`
(2 commits: `8a71ea3`, `b2d2e27`).

What the developer did for BLOCKER-1 (commit `8a71ea3`): instead of your suggested route (keep `Install.svelte` on the bundled
installer), the build now reuses upstream's "local mods" mechanism, which so far only the dev server used:
- `host/cli/src/web.ts`: with `--with-mods`, the bundle's non-core mods are named in `VITE_TG_LOCAL_MODS` and `VITE_TZ_OWN_MODS=1` is set
  (fails if a mod is not schema 3; warns if `VITE_TZ_REPO` is unset).
- `host/web/src/lib/site.ts`: `OWN_MODS`. `lib/app.svelte.ts`: `localMods` is read when `import.meta.env.DEV || OWN_MODS`; `install()`
  allows a plan built from local builds (`confirmed.localBuild`) to be installed to keep when `OWN_MODS` (before: temporary only).
- `lib/components/ModCatalog.svelte`: with `OWN_MODS` the marketplace is not fetched (`listKnownMods` is skipped), so the list holds
  only the site's own mods. `MarketplaceInstall.svelte`: the install-to-keep button is shown for a local-build plan when `OWN_MODS`.

Developer-reported results on `b2d2e27` (not verified by you): svelte-check 0 errors; `host/web/test` 62 pass, 1 skipped, 0 fail;
static build with `--with-mods` OK. On the Owner's real DJI Goggles 3 through the built site in Chrome: (a) temporary try →
"install to keep": the review screen showed the platform update and "4 mods unchanged", all from the site's bundle, no request left the
origin, install and the 35 s health check passed; (b) after reconnecting, update `8a71ea3` → `b2d2e27` through "see the new version":
first attempt stopped with "ADB did not answer" before anything was changed (the goggles stayed on `8a71ea3`), the second attempt
installed and passed the health check. Not tested on hardware: adding or removing a mod, boot start, uninstall, a clean first install.

Please check, in this order:
1. **Is BLOCKER-1 closed?** Walk every install path of a `--with-mods` build in the code: clean first install (`Install.svelte`), try →
   keep, "add or remove mods", update, downgrade, "reinstall without this one", goggles that already carry upstream tinkerglass with
   marketplace-installed mods (`mod.release` set), and goggles with legacy mods (neither `release` nor `local`). In each: which code
   runs, where do the mod files come from, can anything still fetch `https://api.tinkerglass.org` or install an upstream build, and
   does `planMarketplace` / `localBuildRelease` / `localPlatformBundle` (`host/core/src/mod/plan.ts`) do the right thing for a persistent
   install of bundle-local releases (what is recorded for the installed mod, and how is it treated on the next connect and the next
   update)? Is anything in `app.svelte.ts` still DEV-only that this path needs (`checkLocalRevision`, `liveBundle`, `readLocal`)?
2. **New risks from the change**: is relaxing "local previews are only valid for temporary installs" safe when `OWN_MODS` (the bundle is
   pinned by `BUNDLE_SHA256`)? Could a default build (no `--with-mods`) or the dev server behave differently now? Mods pages
   (`routes/mods`, `routes/mod/...`) with `OWN_MODS`: do they still work, and do they still reach upstream?
3. **MAJOR-1, MAJOR-2, MAJOR-3 and the MINORs the developer took** (`b2d2e27`): fixed correctly, nothing broken? Is the new Thai wording
   right (`core-th.ts` pause reason; "มากับเว็บนี้" for the site's own mods; the CLI fallback note)?
4. **The first-attempt "ADB did not answer"** during the update of an installed system (`host/web/src/lib/webadb.ts` `open`, the USB mode
   switch in `host/core/src/install.ts`): from the code, is this plausibly the upstream handshake quirk the comment describes, or could
   the developer's changes have caused it? (The developer did not change that logic; say if you see otherwise.)
5. Anything else that should stop the site from going online. BLOCKER-2 is known and stays open until the Owner publishes the source
   and builds with `VITE_TZ_REPO`; you need not repeat it at length, but say whether anything else is needed for AGPL compliance.

For each finding give: severity (BLOCKER / MAJOR / MINOR / NOTE), file:line, what is wrong, and a concrete suggested fix. Say plainly
what you did not check or could not run. End with one line: PASS, CONDITIONAL PASS, or HOLD.
