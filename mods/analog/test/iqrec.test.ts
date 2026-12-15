// The I/Q recorder (view/iqrec.h): frames come back byte for byte, a full ring is accounted for in `lost`.
// SPDX-License-Identifier: AGPL-3.0-or-later
import assert from "node:assert/strict";
import { execFileSync, spawnSync } from "node:child_process";
import { mkdtempSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { linuxC } from "../../../host/testing.ts";

const DIR = dirname(fileURLToPath(import.meta.url));
const BIN = mkdtempSync(join(tmpdir(), "tg-analog-iqrec-"));
const { after, before, test } = linuxC;

before(() => {
  execFileSync("cc", ["-O2", "-Wall", "-Wextra", "-Werror", "-std=gnu11", "-pthread", "-o", join(BIN, "iqrec_test"), join(DIR, "iqrec_test.c")], { stdio: "inherit" });
});
after(() => rmSync(BIN, { recursive: true, force: true }));

test("recorded frames come back byte for byte, and frames left out are in the next one's lost", () => {
  const r = spawnSync(join(BIN, "iqrec_test"), [BIN], { encoding: "utf8", timeout: 120000 });
  assert.equal(r.status, 0, `the C test failed:\n${r.stdout ?? ""}${r.stderr ?? ""}`);
});
