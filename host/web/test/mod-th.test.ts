// Tangzlol-FPV Mod: the site has Thai for what its own mods say in their mod.json (summary, description, the settings'
// names and help). An update of a mod that changes such a text would else show it in English without a word.
import assert from "node:assert/strict";
import { existsSync, readdirSync, readFileSync } from "node:fs";
import test from "node:test";
import { modText } from "#web/mod-th.ts";
import type { Manifest } from "#core/mod/manifest.ts";

const mods = new URL("../../../mods/", import.meta.url);
/** the mods the site installs: not the developers' examples */
const manifests: Manifest[] = readdirSync(mods)
  .filter((id) => !["template", "crashtest"].includes(id) && existsSync(new URL(`${id}/mod.json`, mods)))
  .map((id) => JSON.parse(readFileSync(new URL(`${id}/mod.json`, mods), "utf8")));
/** names, the same in Thai */
const NAME = /^(DJI [\w ]+|Background|5 GHz hotspot)$/;

test("the site's mods have Thai for their summary, description, settings and help", () => {
  assert.ok(manifests.length >= 8, "the mods are there");
  const missing: string[] = [];
  for (const manifest of manifests) {
    const fields = [...Object.values(manifest.config ?? {}), ...Object.values(manifest.data ?? {})] as { label?: string; help?: string }[];
    for (const text of [manifest.summary, manifest.description, ...fields.flatMap((f) => [f.label, f.help])])
      if (text && !NAME.test(text) && !/[\u0E00-\u0E7F]/.test(modText(text))) missing.push(`${manifest.id}: ${text}`);
  }
  assert.deepEqual(missing, []);
});
