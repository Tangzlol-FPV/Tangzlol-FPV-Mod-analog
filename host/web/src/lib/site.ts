// What this build of the site is, fixed at build time: where it comes from (CI sets the VITE_TG_*
// variables) and which mod bundle belongs to it (vite.config.ts hashes static/bundle/).
import type { Source } from "#core/bundle.ts";

/** package.json's version plus the build's suffix, as the mod bundle gets it (vite.config.ts) */
export const VERSION: string = import.meta.env.VITE_TG_VERSION;

/** "official" on the production site, "preview" on PR and main development builds. */
export const SOURCE: Source = import.meta.env.VITE_TG_SOURCE === "preview" ? "preview" : "official";
export const IS_DEV = SOURCE === "preview" && import.meta.env.VITE_TG_DEV === "1";
export const PREVIEW_PR: string | undefined = import.meta.env.VITE_TG_PR || undefined;
/** the pull request's title when the preview was built (shown in the preview banner) */
export const PREVIEW_TITLE: string | undefined = import.meta.env.VITE_TG_PR_TITLE?.trim() || undefined;
/** this site's source repository (CI sets it) */
export const SOURCE_URL: string | undefined = import.meta.env.VITE_TG_REPO || undefined;
/** the pull request a preview was built from */
export const PREVIEW_URL: string | undefined = PREVIEW_PR && SOURCE_URL ? `${SOURCE_URL}/pull/${PREVIEW_PR}` : undefined;

/** the mod bundle for each platform, relative to the base path (copied into static/ by `tg web` and
 *  CI), and the sha256 of the one this build was made with; "" when it was built without it */
export const BUNDLES: Record<string, { path: string; sha256: string }> = JSON.parse(import.meta.env.VITE_TG_BUNDLES || "{}");

/** the project's main site, GitHub home and community chat (linked, never embedded: no third-party requests) */
export const SITE_URL = "https://tinkerglass.org";
export const REPO_URL = "https://github.com/tinkerglass-org/tinkerglass";
export const DISCORD_URL = "https://discord.gg/VDQUHDF6An";

/* ---- Tangzlol-FPV Mod: this site is a fork's, not tinkerglass's ---- */
export const FORK_NAME = "TinkerGlass Mod Tangzlol_FPV";
export const FORK_SITE_URL = "https://tangzlol-fpv.com";
/** where this fork's source is published (AGPL: must be set before the site goes public); CI or the build sets it */
/** Tangzlol-FPV Mod: this site carries its own mods in its bundle (`tg web --build --with-mods`) and installs those,
 *  for a try and to keep, in place of the marketplace's releases. */
export const OWN_MODS: boolean = import.meta.env.VITE_TZ_OWN_MODS === "1";
export const FORK_REPO_URL: string = import.meta.env.VITE_TZ_REPO || "";
/** this edition's language, and the base path of the edition in the other one ("": there is none) */
export const SITE_LANG: "th" | "en" = import.meta.env.VITE_TZ_LANG === "en" ? "en" : "th";
export const OTHER_LANG_BASE: string = import.meta.env.VITE_TZ_LANG_OTHER || "";
/** the path this edition is built for ("": the root); the prerendered pages know their base only as a relative path */
export const SITE_BASE: string = import.meta.env.VITE_TZ_BASE || "";
/** where testers send feedback; empty until the Owner names one */
export const FORK_FEEDBACK_URL: string = import.meta.env.VITE_TZ_FEEDBACK || "";
/** a test page for co-developers (build-tangzlol-test.sh): the version it carries ("": the live site), the live site's
 *  edition to go back to, and the source of the commit it was built from; the page asks search engines not to list it */
export const TEST_LABEL: string = import.meta.env.VITE_TZ_TEST || "";
export const TEST_MAIN_URL: string = import.meta.env.VITE_TZ_TEST_MAIN || "";
export const TEST_SOURCE_URL: string = import.meta.env.VITE_TZ_TEST_SOURCE || "";
/** the source of this very build (AGPL): a test page carries its own, the public repository need not have it yet */
export const BUILD_SOURCE_URL: string = TEST_SOURCE_URL || FORK_REPO_URL;
