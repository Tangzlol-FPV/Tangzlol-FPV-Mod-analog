# Review request — Phase 4 round 6 (answer to your round 5; NOT deployed, NOT pushed)

You are the independent reviewer. Read-only: do not modify, commit or push anything in `C:\Users\thani\tzmod-review\p4r6\repo`
(detached at `a58af71`). Do not install anything, do not run adb, do not touch any USB device, do not deploy or call any Cloudflare
or GitHub API. You may run read-only git commands. Anything you cannot run is NOT RUN.
Write your report to `C:\Users\thani\tzmod-review\p4r6\antigravity_p4r6_report.md` and nothing else.

Your round 5 report (`docs/tangzlol/evidence/antigravity_phase4/antigravity_p4r5_report.md`) was CONDITIONAL PASS on `20bc383`
with MAJOR-1..4. The answer is one commit, `git diff 20bc383..a58af71`:
- MAJOR-1 `host/web/src/lib/update.svelte.ts`: only this edition's own worker (`sw.controller.scriptURL === worker.href`) counts as
  its controller.
- MAJOR-2 `host/web/src/routes/+layout.svelte`: the switch does nothing while `app.busy` (`aria-disabled`, `preventDefault`), and
  asks with `confirm()` when `connection.connected || app.dev`; MINOR-1 (query and hash kept in the browser, `startsWith(SITE_BASE)`),
  MINOR-2 (`rel="external alternate"`), MINOR-5 (the tooltip names the mods' settings panels).
- MAJOR-3 / MINOR-3 `host/cli/src/web.ts`: `TG_LANG_MISSING` and `TG_BASE` cleared, `--lang` and `--lang-other` validated.
- MAJOR-4 `docs/tangzlol/DEPLOY.md`, `host/web/wrangler.tangzlol.jsonc`: the two-edition build and the `/en/` checks.
- MINOR-4 `host/web/build-tangzlol.sh` (`cd` to the root, `trap`); MINOR-6 items 1 and 2 and the English wording of item 3
  (`ModCatalog.svelte`, `host/web/lang/en.json`); NOTE-1 `isAbsolute` in `lang-overlay.ts`.
Not done: the three bundled `Panel.svelte` panels stay Thai (MINOR-5, disclosed in the tooltip only); the Thai wording of MINOR-6
item 3; NOTE-2 (the `app.busy` string coupling); NOTE-3's pre-existing `mod/installed/:id` offline gap.
Developer-reported: svelte-check 0 errors; `host/web/test` 65 pass, 1 skipped, 0 fail; both editions built with the script;
`en/fallback.html` has `<html lang="en">`; in a real Chrome on 127.0.0.1, with the Thai worker in control and no `/en/` worker or
cache, clicking the switch on `/app/` opened `/en/app/`, which then stayed without a reload for 18 s (a marker on `window` survived),
showed no update banner, and ended controlled by the `/en/` worker with both caches present.
NOT RUN: hardware; the switch while connected or busy; Cloudflare with the nested layout; Linux/macOS.

Please check each fix: does it do what it says, is it complete, and did it break anything (in particular: a single-edition
upstream-style build's update flow in `update.svelte.ts`; the `controllerchange` logic when a real update of the same edition
arrives in this tab or another tab; the switch for keyboard users and when JavaScript has not hydrated yet; the `en.json` entries of
the changed lines)? List anything still open at BLOCKER or MAJOR, and anything new.

For each finding give: severity (BLOCKER / MAJOR / MINOR / NOTE), file:line, what is wrong, and a concrete suggested fix. Say plainly
what you did not check or could not run. End with one line: PASS, CONDITIONAL PASS, or HOLD.
