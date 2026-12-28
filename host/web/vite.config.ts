// SvelteKit static output: pages are prerendered except dynamic mod details;
// /app runs client-only (WebUSB). TG_BASE sets the base path, e.g.
// /tinkerglass for a GitHub project page or /pr-42 for a preview.
import adapter from "@sveltejs/adapter-static";
import { sveltekit } from "@sveltejs/kit/vite";
import { createHash } from "node:crypto";
import { existsSync, readFileSync, writeFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { defineConfig } from "vite";
import { buildVersion } from "../cli/src/build.ts";
import { bundleFileName } from "../core/src/bundle.ts";
import { KNOWN_PLATFORMS } from "../core/src/contract.ts";
import { livePanels } from "../cli/src/panel-dev.ts";
import { modProxy } from "../cli/src/proxy-dev.ts";
import { langOverlay } from "./lang-overlay.ts";

const repo = fileURLToPath(new URL("../..", import.meta.url));
// the mod bundles `tg web` / CI copied in: the app and the service worker accept only these
// (site.ts BUNDLES), so a page never installs a bundle from another deploy
const bundles = Object.fromEntries(KNOWN_PLATFORMS.map((platform) => {
  const path = `bundle/${bundleFileName(platform)}`, file = fileURLToPath(new URL(`static/${path}`, import.meta.url));
  return [platform, { path, sha256: existsSync(file) ? createHash("sha256").update(readFileSync(file)).digest("hex") : "" }];
}));
const base = (process.env.TG_BASE ?? "") as "" | `/${string}`;
const staticAdapter = adapter({ strict: true, fallback: "fallback.html" });

export default defineConfig({
  plugins: [
    // Tangzlol-FPV Mod: TG_LANG=en builds the English edition from lang/en.json (lang-overlay.ts)
    langOverlay(repo, process.env.TG_LANG, new URL("lang/en.json", import.meta.url)),
    modProxy(),
    livePanels(repo, JSON.parse(process.env.TG_LIVE_PANEL_MODS ?? "[]"), process.env.TG_LIVE_BUNDLE_DIR),
    sveltekit({
      adapter: {
        ...staticAdapter,
        async adapt(builder) {
          await staticAdapter.adapt(builder);
          writeFileSync(fileURLToPath(new URL("build/_redirects", import.meta.url)),
            `${base}/mod/local ${base}/fallback 200\n${base}/mod/local/ ${base}/fallback 200\n` +
            `${base}/mod/local/:dir ${base}/fallback 200\n${base}/mod/local/:dir/ ${base}/fallback 200\n` +
            `${base}/mod/installed/:id ${base}/fallback 200\n${base}/mod/installed/:id/ ${base}/fallback 200\n` +
            `${base}/mod/:host/:owner/:repo ${base}/fallback 200\n${base}/mod/:host/:owner/:repo/ ${base}/fallback 200\n` +
            `${base}/mod/:host/:owner/:repo/:tag ${base}/fallback 200\n${base}/mod/:host/:owner/:repo/:tag/ ${base}/fallback 200\n`);
          // under a path of a site that forbids WebUSB for itself: this part allows it for its own pages
          if (base) writeFileSync(fileURLToPath(new URL("build/_headers", import.meta.url)),
            `${base}/*\n  Permissions-Policy: camera=(), microphone=(), usb=(self), payment=(), geolocation=()\n` +
            `  X-Content-Type-Options: nosniff\n  X-Frame-Options: SAMEORIGIN\n` +
            `  Referrer-Policy: strict-origin-when-cross-origin\n  Strict-Transport-Security: max-age=31536000\n`);
        },
      },
      paths: { base },
      // registered by the page (lib/update.svelte.ts): production builds only, with an update prompt
      serviceWorker: { register: false },
    }),
  ],
  define: {
    "import.meta.env.VITE_TG_BUNDLES": JSON.stringify(JSON.stringify(bundles)),
    // the mod bundle's version rule (buildVersion: -dev-/-pr- suffixes), so the footer matches it
    "import.meta.env.VITE_TG_VERSION": JSON.stringify(buildVersion(repo)),
    "import.meta.env.VITE_TZ_LANG": JSON.stringify(process.env.TG_LANG === "en" ? "en" : "th"),
    // the base path of the other edition (TG_LANG_OTHER), for the language switch; empty: no switch
    "import.meta.env.VITE_TZ_LANG_OTHER": JSON.stringify(process.env.TG_LANG_OTHER ?? ""),
    "import.meta.env.VITE_TZ_BASE": JSON.stringify(base),
  },
  // host/core, contract/ and mods/*/web live outside host/web
  server: { fs: { allow: [repo] }, port: 5173 },
});
