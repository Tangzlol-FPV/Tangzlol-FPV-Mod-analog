// Tangzlol-FPV Mod: the English edition of the fork's Thai site.
//
// The sources carry the Thai text. A build with TG_LANG=en reads every source line that has Thai from
// lang/en.json ({ "<path from the repository root>": { "<the Thai line>": "<the same line in English>" } })
// and compiles that instead; code on such a line is the same in both. A Thai line without an entry stops the
// build, so the English edition can never ship a half-translated page. TG_LANG_MISSING=<file> collects the
// missing lines there instead of stopping (to write new entries from).
import { readFileSync, writeFileSync } from "node:fs";
import { isAbsolute, relative } from "node:path";
import type { Plugin } from "vite";

export const THAI = /[\u0E00-\u0E7F]/;
export type Overlay = Record<string, Record<string, string>>;

/** The source in the other language; `missing` receives the Thai lines without an entry. */
export function overlay(code: string, lines: Record<string, string> | undefined, missing: string[]): string {
  return code.split("\n").map((raw) => {
    if (!THAI.test(raw)) return raw;
    const cr = raw.endsWith("\r") ? "\r" : "";
    const line = cr ? raw.slice(0, -1) : raw;
    const en = lines?.[line];
    if (en === undefined) { missing.push(line); return raw; }
    return en + cr;
  }).join("\n");
}

export function langOverlay(repo: string, lang: string | undefined, table: URL): Plugin {
  const on = lang === "en";
  const entries: Overlay = on ? JSON.parse(readFileSync(table, "utf8")) : {};
  const collect = process.env.TG_LANG_MISSING;
  const all: Overlay = {};
  return {
    name: "tangzlol-lang-overlay",
    enforce: "pre",
    load(id) {
      if (!on || id.includes("?") || id.includes("\0") || id.includes("node_modules") || !/\.(svelte|ts|js)$/.test(id)) return null;
      const file = relative(repo, id).replaceAll("\\", "/");
      if (file.startsWith("..") || isAbsolute(file)) return null;
      let code: string;
      try { code = readFileSync(id, "utf8"); } catch { return null; }
      if (!THAI.test(code)) return null;
      const missing: string[] = [];
      const out = overlay(code, entries[file], missing);
      if (missing.length) {
        if (!collect) throw new Error(`lang/en.json has no English for ${missing.length} line(s) of ${file}, first: ${missing[0].trim()}`);
        all[file] = Object.fromEntries(missing.map((line) => [line, ""]));
        writeFileSync(collect, JSON.stringify(all, null, 1));
      }
      return out;
    },
  };
}
