// Tangzlol-FPV Mod: which of the bundle's Thai panels the English edition leaves out for the plain form.
import assert from "node:assert/strict";
import { readdirSync, readFileSync, existsSync } from "node:fs";
import test from "node:test";
import { THAI } from "../lang-overlay.ts";
import { plainForm } from "#web/panel-lang.ts";

const mods = new URL("../../../mods/", import.meta.url);

test("the English edition shows a plain form for a Thai panel whose mod has settings for one; the Thai edition never", () => {
  const plain = readdirSync(mods).filter((id) => existsSync(new URL(`${id}/mod.json`, mods)) && plainForm(id, "en"));
  assert.deepEqual(plain, ["network", "screencast", "themes"]);
  for (const id of plain) {
    assert.equal(plainForm(id, "th"), false);
    const manifest = JSON.parse(readFileSync(new URL(`${id}/mod.json`, mods), "utf8"));
    assert.ok(Object.keys(manifest.config ?? {}).length, `${id} has settings to show`);
    assert.match(readFileSync(new URL(`${id}/web/Panel.svelte`, mods), "utf8"), THAI, `${id}'s panel is Thai`);
  }
});
