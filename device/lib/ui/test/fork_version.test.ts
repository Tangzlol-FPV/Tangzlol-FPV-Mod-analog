// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (c) 2026 Tangzlol_FPV (Tangzlol-FPV Mod analog, a fork of tinkerglass)
// The release the goggles' rail shows (draw.c, TZ_FORK_VERSION) is the analog mod's version.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { test } from "node:test";

test("draw.c shows the analog mod's version in the rail", () => {
  const draw = readFileSync(new URL("../draw.c", import.meta.url), "utf8");
  const mod = JSON.parse(readFileSync(new URL("../../../../mods/analog/mod.json", import.meta.url), "utf8"));
  const m = /^#define TZ_FORK_VERSION "([^"]+)"/m.exec(draw);
  assert.ok(m, "draw.c defines TZ_FORK_VERSION");
  assert.equal(m[1], mod.version);
  assert.match(draw, /"mod Tangzlol_FPV " TZ_FORK_VERSION/);
});
