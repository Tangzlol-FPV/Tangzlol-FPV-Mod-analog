// Tangzlol-FPV Mod: the English edition's table (lang/en.json) against the Thai sources.
import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { readFileSync } from "node:fs";
import test from "node:test";
import { overlay, THAI, type Overlay } from "../lang-overlay.ts";

const repo = new URL("../../../", import.meta.url);
const table: Overlay = JSON.parse(readFileSync(new URL("../lang/en.json", import.meta.url), "utf8"));
// what a build can load: the site's sources and the mods' panels that are compiled into the site
const sources = execFileSync("git", ["ls-files", "host/web/src", "mods"], { cwd: repo, encoding: "utf8" }).split("\n")
  .filter((f) => /^(host\/web\/src|mods\/[^/]+\/web)\/.*\.(svelte|ts)$/.test(f));
// Thai that is data, not text to translate: the language switch's own label
const KEEP = [/"English" : "ไทย"/];

test("overlay: a Thai line becomes its English line, other lines and line endings stay", () => {
  const missing: string[] = [];
  assert.equal(overlay("a\r\n  ก {x}\r\nb\n  ข", { "  ก {x}": "  A {x}" }, missing), "a\r\n  A {x}\r\nb\n  ข");
  assert.deepEqual(missing, ["  ข"]);
});

test("lang/en.json: an English line for every Thai line of every source it names, and no stale entry", () => {
  for (const [file, lines] of Object.entries(table)) {
    assert.ok(sources.includes(file), `${file} is not a source file`);
    const code = readFileSync(new URL(file, repo), "utf8").split("\n").map((l) => l.replace(/\r$/, ""));
    for (const line of Object.keys(lines)) assert.ok(code.includes(line), `${file}: stale entry: ${line.trim()}`);
  }
  for (const file of sources) {
    const missing: string[] = [];
    overlay(readFileSync(new URL(file, repo), "utf8"), table[file], missing);
    // the mods' own panels (Panel.svelte, with Thai of its own in th.ts) are built into the bundle, not the site: they stay Thai
    if (/^mods\/[^/]+\/web\/(Panel\.svelte|th\.ts)$/.test(file) && !table[file]) continue;
    assert.deepEqual(missing.map((l) => l.trim()), [], `${file}: no English for these lines`);
  }
});

test("lang/en.json: the English line keeps the code of the Thai line", () => {
  // the innermost {…} and ${…} of a line, without the text of the strings in them
  const strip = (s: string) => s.replace(/"(?:[^"\\]|\\.)*"|'(?:[^'\\]|\\.)*'|`[^`]*`/g, '""');
  const exprs = (s: string) => (s.match(/\$?\{[^{}]*\}/g) ?? []).map(strip).sort();
  const tags = (s: string) => s.match(/<\/?[a-zA-Z][\w:.-]*/g) ?? [];
  for (const [file, lines] of Object.entries(table)) for (const [th, en] of Object.entries(lines)) {
    const where = `${file}: ${th.trim()}`;
    assert.equal(en.match(/^\s*/)![0], th.match(/^\s*/)![0], `indentation: ${where}`);
    assert.deepEqual(tags(en), tags(th), `tags: ${where}`);
    assert.deepEqual(exprs(en), exprs(th), `expressions: ${where}`);
    if (!KEEP.some((keep) => keep.test(en))) assert.ok(!THAI.test(en), `Thai left in: ${where}`);
  }
});
