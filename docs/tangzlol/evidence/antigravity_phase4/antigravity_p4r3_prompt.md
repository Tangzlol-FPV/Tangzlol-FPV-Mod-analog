# Review request — Phase 4 round 3 (the fork's Thai web installer, `host/web`)

You are the independent reviewer. Read-only: do not modify, commit or push anything in `C:\Users\thani\tzmod-review\p4r3\repo`
(detached at `963b1e9`). Do not install anything, do not run adb, do not touch any USB device. You may run read-only git commands.
node_modules is not in this clone; anything you cannot run is NOT RUN. Write your report to
`C:\Users\thani\tzmod-review\p4r3\antigravity_p4r3_report.md` and nothing else.

Context: your round 2 report (`docs/tangzlol/evidence/antigravity_phase4/antigravity_p4r2_report.md`, HOLD on `b2d2e27`) found
BLOCKER-1a (updates copied old mods back off the goggles), BLOCKER-1b (goggles with upstream marketplace mods still fetched
upstream), MAJOR-1 (every details link opened aircraft_list), MAJOR-2 (legacy mods broke the preview), MAJOR-3 (clean first install
ticked nothing), MINOR-1..3, and BLOCKER-2 (AGPL source, the Owner's step, still open). The developer's answer is
`git diff b2d2e27..963b1e9`: commit `b9250bf` (the fixes, and the mods' own web panels `mods/*/web/*.svelte` translated to Thai,
display text only), then `816a614` and its revert `963b1e9` (an ADB retry that did not help; the tree of `963b1e9` equals `b9250bf`).

Developer-reported results (not verified by you): svelte-check 0 errors; `host/web/test` 62 pass, 0 fail; static build with
`--with-mods` OK. On the Owner's real DJI Goggles 3 (Windows 10, Chrome) through the built site: update `b2d2e27` -> `963b1e9`: the
review screen listed the platform update, Background and PC Display as "update" (their panels changed) and 2 mods unchanged, no
request left the origin; installed, health check passed ("v0.5.0-dev-963b1e9 is running and healthy").
A USB problem was seen that the developer could not explain: after an install that used ADB while the goggles were in the
tinkerglass USB mode, the next step on the same plug-in fails until the goggles are replugged: either the next ADB connect gets no
answer to both handshakes (`webadb.ts` `open`; 5 of 6 update attempts stopped there before anything was changed), or, after the one
install done right after a replug, the control link could not be reopened ("the USB write to the control interface never completed
... replug the goggles") and the page shows the mods as stopped while the goggles run them. The developer did not change
`webadb.ts`, the link or the USB switch logic (only Thai strings). Not tested on hardware: add/remove a mod, boot start, uninstall,
a clean first install, goggles with upstream or legacy mods, the mod details pages.

Please check, in this order:
1. Are BLOCKER-1a, BLOCKER-1b, MAJOR-1, MAJOR-2, MAJOR-3 and MINOR-1..3 of round 2 closed by `b9250bf`? Walk the code again for:
   update with a changed and an unchanged bundled mod; downgrade; goggles with upstream marketplace mods the site carries, and ones it
   does not carry; legacy mods; clean first install (which mods start ticked: the manifest defaults plus `analog`); removing a mod;
   a temporary try. In `app.svelte.ts` `previewMarketplace`: is the `ownIds` rule right (interaction with `remove`, `selections`,
   `files`, `localIds`, RAM snapshot), and can it plan something the user did not see or agree to on the review screen? In
   `ModCatalog.svelte`: `localActive` and the `available` filter under `OWN_MODS` — one card per mod, the tick state true to the plan?
2. Did `b9250bf` break anything for a default build (no `--with-mods`) or the dev server?
3. The translated mod panels (`git diff b2d2e27..963b1e9 -- mods`): was any stored/compared/sent value, key, id, option value, command
   or logic changed? (`mods/screencast/web/LegacyPanel.svelte` now compares `app.busy` with the Thai label that
   `host/web/src/lib/app.svelte.ts` `switchUsb` sets — is that the right string?) Is the Thai clear and consistent with
   `docs/tangzlol/WEB_THAI_STYLE.md`?
4. The USB problem above: from the code (`host/web/src/lib/webadb.ts`, `app.svelte.ts` `withAdb`/`releaseAdb`/`openLink`/`findLink`,
   `host/core/src/install.ts`, `host/core/src/usb.ts`, `host/core/src/link.ts`, `docs/safety.md` rows on the USB mode, `docs/dev.md`),
   what is the most plausible cause, is there anything in the fork's changes that could contribute, and what would you do: a code
   fix you can justify from the code, or documenting "replug the goggles before the next step" as a known limitation? How severe is
   it for testers (first install vs. later update)?
5. Anything else that should stop the site from going online, besides BLOCKER-2.

For each finding give: severity (BLOCKER / MAJOR / MINOR / NOTE), file:line, what is wrong, and a concrete suggested fix. Say plainly
what you did not check or could not run. End with one line: PASS, CONDITIONAL PASS, or HOLD.
