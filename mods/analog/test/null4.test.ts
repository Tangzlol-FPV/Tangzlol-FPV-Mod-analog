// SPDX-License-Identifier: AGPL-3.0-or-later
// Tangzlol-FPV Mod: another transmitter on the channel (view/null4.c), on made-up signals, and that the replay tool, which
// plays the four antennas' own samples through the same code, still builds. Its numbers on real goggles: README.
// Run: pnpm test (or tsx --test mods/analog/test/null4.test.ts)
import assert from "node:assert/strict";
import { execFile, execFileSync, spawnSync } from "node:child_process";
import { readFileSync, rmSync } from "node:fs";
import { availableParallelism } from "node:os";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { promisify } from "node:util";
import { hostC } from "../../../host/testing.ts";
import { tmpDir } from "../../../host/leftovers.ts";

const { after, test } = hostC;
const DIR = resolve(dirname(fileURLToPath(import.meta.url)));
const VIEW = join(DIR, "..", "view");
const TMP = tmpDir("tg-null4-");
after(() => rmSync(TMP, { recursive: true, force: true }));
const exe = (name: string) => join(TMP, process.platform === "win32" ? `${name}.exe` : name);

// The parts do not depend on each other, and one after the other they take a minute or two
test("another transmitter on the channel: ours stays, and what is taken for ours by mistake is taken back", async () => {
  execFileSync("cc", ["-O2", "-Wall", "-Wextra", "-Werror", "-std=gnu11", "-o", exe("null4_test"),
    join(DIR, "null4_test.c"), join(VIEW, "null4.c"), join(VIEW, "mrc4.c"), "-lm"], { stdio: "inherit" });
  const parts = [...readFileSync(join(DIR, "null4_test.c"), "utf8").matchAll(/^ {4}PART\((\d+)\)/gm)].map((m) => m[1]);
  assert.ok(parts.length >= 27, `${parts.length} parts`);
  const failed: string[] = [];
  const next = async (): Promise<void> => {
    for (let part = parts.shift(); part; part = parts.shift()) {
      const out = await promisify(execFile)(exe("null4_test"), [part], { timeout: 300000 }).then((r) => r.stdout, (e) => `${e.stdout ?? ""}${e.stderr ?? ""}${e.message}`);
      if (!/^null4: ok$/m.test(out)) failed.push(`part ${part}:\n${out}`);
    }
  };
  await Promise.all(Array.from({ length: Math.min(8, availableParallelism()) }, next));
  assert.equal(failed.length, 0, failed.join("\n"));
});

test("the replay tool builds, and says so when there is nothing to play", () => {
  execFileSync("cc", ["-O1", "-Wall", "-Wextra", "-std=gnu11", "-o", exe("iqreplay"), join(DIR, "iqreplay.c"),
    ...["iqlp.c", "offset.c", "mrc4.c", "null4.c"].map((f) => join(VIEW, f)), "-lm"], { stdio: "inherit" });
  const r = spawnSync(exe("iqreplay"), [], { encoding: "utf8", timeout: 60000 });
  assert.equal(r.status, 2);
  assert.match(r.stderr, /usage: iqreplay/);
});

test("the setting is off by default, in the menu and in the viewer", () => {
  const f = JSON.parse(readFileSync(join(DIR, "..", "mod.json"), "utf8")).config.block_others;
  assert.equal(f.type, "bool");
  assert.equal(f.default, false);
  assert.match(readFileSync(join(VIEW, "settings.c"), "utf8"), /s->block_others = 0;/);
});
