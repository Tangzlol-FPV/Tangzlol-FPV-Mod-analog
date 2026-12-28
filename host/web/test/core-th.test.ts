// Tangzlol-FPV Mod: the web's Thai for texts of host/core says something wherever the core does.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import test from "node:test";
import { bootStartPause } from "#core/bootstart.ts";
import { storagePurpose } from "#core/sysinfo.ts";
import { trustReason, type ModTrust } from "#core/mod/trust.ts";
import type { TgdStatus } from "#core/tgd.ts";
import { bootStartPauseTh, storagePurposeTh, trustReasonTh } from "../src/lib/core-th.ts";

const THAI = /[\u0E00-\u0E7F]/;

test("storagePurposeTh knows every partition the core has a text for", () => {
  const core = readFileSync(new URL("../../core/src/sysinfo.ts", import.meta.url), "utf8");
  const mounts = [...core.matchAll(/case "(\/[^"]*)":/g)].map((m) => m[1]).filter((m) => storagePurpose(m));
  assert.ok(mounts.length >= 9, `found ${mounts.length} partitions in the core`);
  for (const mount of mounts) assert.match(storagePurposeTh(mount), THAI, mount);
  assert.equal(storagePurposeTh("/somewhere"), storagePurpose("/somewhere"));
});

test("trustReasonTh tells trusted from untrusted like the core, with the number of attestations", () => {
  const none: ModTrust = { org: false, maintainer: false, provenance: false };
  for (const trust of [none, { ...none, org: true }, { ...none, maintainer: true }, { ...none, provenance: true }, { org: true, maintainer: true, provenance: true }]) {
    const trusted = trustReason(trust).startsWith("Trusted");
    assert.equal(trustReasonTh(trust).startsWith("มีการรับรอง"), trusted, JSON.stringify(trust));
    assert.equal(trustReasonTh(trust).startsWith("ยังไม่มีการรับรอง"), !trusted, JSON.stringify(trust));
  }
  assert.match(trustReasonTh(none, 3), /3 รายการ/);
});

test("bootStartPauseTh gives a reason exactly when the core does", () => {
  const base = { armed: true, attempts: 0, attempts_max: 3, build: { installed: "a", current: "a" }, boot_trigger: true, session: { running: false, info: null } } as unknown as TgdStatus;
  const cases = [null, base, { ...base, armed: false }, { ...base, attempts: 3 }, { ...base, attempts: 4 },
    { ...base, build: { installed: "a", current: "b" } }, { ...base, boot_trigger: false }] as (TgdStatus | null)[];
  for (const s of cases) assert.equal(bootStartPauseTh(s) !== null, bootStartPause(s) !== null, JSON.stringify(s));
  assert.ok(cases.some((s) => bootStartPause(s) !== null) && cases.some((s) => s !== null && bootStartPause(s) === null));
});
