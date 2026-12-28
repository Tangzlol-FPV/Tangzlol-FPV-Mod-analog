// Tangzlol-FPV Mod: the build check (case GG3-20261217-01): goggles that report a known version
// but run another build get a warning on every page.
import assert from "node:assert/strict";
import test from "node:test";
import { buildMismatch, firmware, firmwareFromIncremental, firmwareInfo } from "../../core/src/contract.ts";
import { firmwareWarning } from "../src/lib/firmware.ts";

const v = "01.00.1600";
const known = firmware.platforms.zv902.firmware[v].build;

test("buildMismatch: only a known version whose build differs", () => {
  assert.equal(buildMismatch(v, known), null);
  assert.equal(buildMismatch(v, `${known}|display id`), null);
  assert.equal(buildMismatch(v, "10.00.35.808|x"), "10.00.35.808");
  assert.equal(buildMismatch(v, null), null);
  assert.equal(buildMismatch(v, ""), null);
  assert.equal(buildMismatch(null, "10.00.35.808"), null);
  assert.equal(buildMismatch("01.00.1500", "anything"), null);   // no known build for it
  // ro.build.version.incremental: 38460 on 01.00.1600 (case GG3-20261217-01 read 35808)
  assert.equal(buildMismatch(v, known, "38460"), null);
  assert.equal(buildMismatch(v, known, "35808"), "35808");
  assert.equal(buildMismatch(v, null, "35808\n"), "35808");
  assert.equal(buildMismatch(v, "10.00.35.808", "38460"), "10.00.35.808");
  assert.equal(buildMismatch(v, known, ""), null);
  assert.equal(firmwareFromIncremental("38460", "zv902"), v);
});

test("buildMismatch: each goggles model has its own builds", () => {
  const n3 = firmware.platforms.zv300.firmware["01.00.0900"];
  assert.equal(buildMismatch("01.00.0900", n3.build, n3.incremental, "zv300"), null);
  assert.equal(buildMismatch("01.00.0900", known, null, "zv300"), known);
  assert.equal(buildMismatch("01.00.0900", known, "38460", "zv902"), null);   // the Goggles 3's own 01.00.0900: no known build for it
  assert.equal(buildMismatch(v, known, "38460", "unheard-of"), null);
});

test("firmwareWarning: a build mismatch warns while connected, ahead of the others", () => {
  const fw = firmwareInfo(v);
  assert.equal(firmwareWarning(fw, true, null), null);
  const w = firmwareWarning(fw, true, "10.00.35.808");
  assert.ok(w && w.title.includes(v) && w.body.includes("10.00.35.808") && w.body.includes("DJI Assistant 2"));
  assert.equal(firmwareWarning(fw, false, "10.00.35.808"), null);
});
