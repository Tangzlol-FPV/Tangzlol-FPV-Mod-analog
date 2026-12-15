# Review request — Phase 4 round 1 (the fork's Thai web installer, `host/web`)

You are the independent reviewer. Read-only: do not modify, commit or push anything in `C:\Users\thani\tzmod-review\p4r1\repo`
(detached at `47c087a`). Do not install anything, do not run adb, do not touch any USB device. You may run read-only git commands and
may run `npx svelte-check --workspace host/web` and `npx tsx --test "host/web/test/*.test.ts"` from the repo root if node tooling works
(node_modules is not in this clone; if it does not work, say NOT RUN). Write your report to
`C:\Users\thani\tzmod-review\p4r1\antigravity_p4r1_report.md` and nothing else.

Context: this repo is "Tangzlol-FPV Mod analog", a fork of tinkerglass (AGPL-3.0-or-later, a mod platform for DJI Goggles 3) by
Tangzlol_FPV. The web app (SvelteKit static site, WebUSB/ADB to the goggles) was changed in `git diff f27ccb0..47c087a` (4 commits)
so that the Owner's friends in Thailand can test the fork from `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/`. The Owner wants
to put it online tonight if the review has no BLOCKER/MAJOR open. Changes:
- `host/cli/src/web.ts`: new `--with-mods` flag: a static build may carry a full bundle (the fork's own mods) instead of core-only.
- `host/web/src/app.css`, `lib/pwa.ts`, `static/favicon.svg`: palette of tangzlol-fpv.com (red accent).
- Every user-visible text in `host/web/src` translated to Thai (rules: `docs/tangzlol/WEB_THAI_STYLE.md`); tests' expected strings updated.
- `host/web/src/lib/mod-th.ts`: Thai for the bundled mods' mod.json texts, display only; `lib/core-th.ts`: Thai mirrors of some host/core texts.
- Landing/About/layout: fork notice, what this version changes, credits, Zadig instructions for Windows.

Please check, in this order of importance:
1. **Functional regressions from the translation** (most important: a mistake here can break an install on real goggles). In the diff of
   `host/web/src/lib/app.svelte.ts`, `lib/webadb.ts`, `lib/progress.ts`, `lib/firmware.ts`, `lib/mod-catalog.ts`, `lib/mod-details.ts`,
   `lib/attestation-view.ts` and every `.svelte` file: was any string changed that is a key, an id, a stored or compared value, an option
   value, a regex target, a value sent to or read from the goggles, or matched elsewhere in `host/` (including host/core and host/cli)?
   Was any logic, condition, placeholder (`${...}`, `{...}`) or HTML structure changed or lost? Check `<option>` values in
   `ModCard.svelte` (the stored value must stay the English option), `ModReview.svelte` (`item.label` key vs displayed `text`),
   `BootStart.svelte` (now uses `core-th.ts`: does `bootStartPauseTh` return non-null exactly when core's `bootStartPause` does?).
2. **`--with-mods`** in `host/cli/src/web.ts` and its effect in `Install.svelte` / `app.svelte.ts` (`localPlatformBundle`): with a full
   bundle in a static build, which install path runs, what gets installed, can the marketplace path still replace the fork's mods with
   upstream tinkerglass builds (which have no Thai), and is the service worker / `BUNDLE_SHA256` / offline handling still sound? Is the
   default (no flag) behaviour unchanged?
3. **Safety wording**: do the Thai texts keep every warning the English had (experimental software, own risk, firmware 01.00.1600 only,
   temporary vs permanent install, boot start and the BACK escape, what uninstall restores)? Any place where the Thai says something
   safer-sounding or different from the English it replaced? Is the Zadig instruction correct and safe (only Interface 4, WinUSB)?
4. **Licence and attribution** (AGPL-3.0-or-later, upstream NOTICE with toolya's section 7(b) term: the attribution
   "toolya — https://toolya.dev" must stay in the about/footer area): are tinkerglass, toolya, natartos and the Analog FPV authors still
   credited in the footer and About page; is it clear the site is a modified version, not tinkerglass's own, and not endorsed by
   tinkerglass or DJI; is the statement of what the fork changed accurate against the repo; what must be true about source availability
   before the site goes public (the About page currently says the fork's source is "being prepared" when `VITE_TZ_REPO` is unset)?
5. **Third-party requests and privacy**: does the built site still make no request other than to its own origin and the upstream mod
   proxy `https://api.tinkerglass.org`? Anything that leaks the user's data?
6. **Thai quality**: sample at least 40 strings across the app. Is it natural, plain Thai a non-programmer FPV pilot understands, and
   consistent with the glossary? List wrong or confusing ones with file:line and a better wording.
7. Colour contrast: with `--accent: #c8141b` on `#ffffff`/`#f5f6f7`, `--accent-ink #ffffff` on the accent and on `--accent-2 #8e0f14`,
   and the dark-scheme pairs in `app.css`, is WCAG AA (4.5:1) kept, as the file's header comment claims? Is the red accent now confusable
   with `--bad` (errors)?

Developer's own results (not independent): svelte-check 0 errors; `host/web/test` 62 passed, 1 skipped, 0 failed; `host/core/test`
1 failed (`schema.test.ts:96`, a Windows path-separator mismatch in the assertion, host/core untouched by this diff); the Owner ran a
temporary ("try") install through the built site on real goggles and reported it works; a permanent install through the site is NOT RUN yet.

Classify findings BLOCKER / MAJOR / MINOR / NOTE with file:line. State what you did not check or run. End with one verdict line:
PASS, CONDITIONAL PASS or HOLD.
