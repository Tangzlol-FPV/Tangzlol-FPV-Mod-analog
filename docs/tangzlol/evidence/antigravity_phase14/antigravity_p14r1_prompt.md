# Antigravity review, phase 14 round 1 — Tangzlol-FPV Mod: test pages for co-developers (analog 0.3.6-1.native)

You are the only reviewer. Be careful and independent; read-only. Do not modify the repository, install anything, run adb,
touch USB devices, push or deploy. You may build and run tests in a scratch folder outside the repo.

## What this is
The Owner wants a separate install page for the test build analog `0.3.6-1.native` (antenna presets; you passed its code
in phase 13 round 3 on `7c5e901f`), for a few co-developers only, not linked from the live site, and the same scheme for
future test versions. Chosen layout: `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/test/<version>/` (Thai, English
under `.../en/`), each version its own Cloudflare Worker (static assets only) with routes more specific than the live
site's `tangzlol-fpv.com/TinkerGlassModTangzlolFPV/*` (Cloudflare docs: the most specific route pattern wins). The live
site, its Worker `tinkerglass-mod-tangzlol-fpv` and its D1 tester count are not changed or redeployed.

## Files (this folder)
- `repo/` — detached at `5bdf8460` (branch `tz/test-site-0.3.6-1`, pushed to the public source). Base `c5700dea`
  = `7c5e901f` + evidence docs only.
- `changes_c5700dea_to_5bdf8460.diff` — the whole change (3 commits): `host/web/build-tangzlol-test.sh` (new),
  `host/web/build-tangzlol.sh` (TZ_BASE / TZ_OUT / TZ_API / TZ_MAIN; Git Bash path conversion: `MSYS_NO_PATHCONV=1`
  made node get `/c/Users/...` for `./tg`'s own path, so now `MSYS2_ARG_CONV_EXCL` for `--base=`/`--lang-other=` and
  `MSYS2_ENV_CONV_EXCL=VITE_TZ_`), `host/web/src/lib/site.ts`, `host/web/src/routes/+layout.svelte` (test banner +
  `noindex`), `host/web/lang/en.json` (English lines), `.gitignore`.
- `built-test-page/` — what will be deployed: `assets/` and the generated `wrangler.jsonc`, built on Windows by
  `VITE_TZ_REPO=https://github.com/hyiplistchecker-gif/Tangzlol-FPV-Mod-analog sh host/web/build-tangzlol-test.sh 0.3.6-1 "analog 0.3.6-1.native"`.
  Bundle sha256 `7e604aad3e555406ed9a1a72bc2ba34f202946e444fa45008b8db19112d0cc77`; analog `release.json` version
  `0.3.6-1.native`; `analog_view` 237888 and `radio_hook.bin` 23884 bytes (as in phase 13).
- `live-site-wrangler.tangzlol.jsonc` — the live site's config, for the route comparison.

Developer ran (Windows): typecheck clean; `lang-overlay`, `site`, `offline` tests 12 pass / 1 skipped (site validation
not requested); the build above exit 0; checked by hand in the output: banner and `noindex` in both editions, back-links to
`/TinkerGlassModTangzlolFPV/` and `/TinkerGlassModTangzlolFPV/en/`, source link `.../tree/5bdf8460...`, `_headers` for
`/TinkerGlassModTangzlolFPV/test/0.3.6-1/*` with `usb=(self)`, no `C:/Program Files/Git` in any file, both editions'
bundles equal. NOT RUN: Linux test suite, the page in a browser, deploy, goggles.

## Check
1. The live site: can this change alter what the live site serves or how it builds (build-tangzlol.sh with the TZ_*
   variables unset, the Git Bash conversion change), or can the test Worker's routes take any live-site path?
2. Same origin, nested path: the live site's service worker (scope `/TinkerGlassModTangzlolFPV/`, `host/web/src/lib/offline.ts`,
   `update.svelte.ts`) and the test page's own one — can either break the other (caches, controller, update prompt,
   the `mod/` fallback rule)? Shared localStorage and the stored ADB key: any conflict?
3. The test page itself: banner text (Thai and English) true and complete for a tester (installing replaces the usual mod
   on the goggles; going back = install again from the live site); `noindex`; no tester count (VITE_TZ_API empty);
   AGPL source link to the exact commit; generated `wrangler.jsonc` (assets-only, no workers.dev, routes).
4. `build-tangzlol-test.sh`: version argument check, pushed-commit check, Worker name, anything that could deploy or
   overwrite something it should not.
5. Whether anything should stop deploying `built-test-page/` now.

Label every finding BLOCKER / MAJOR / MINOR / NOTE with file:line, origin and a fix. Anything you did not run is NOT RUN.
Write the report only to `C:\Users\thani\tzmod-review\p14r1-ag\antigravity_p14r1_report.md` and end it with one line:
PASS, CONDITIONAL PASS or HOLD.
