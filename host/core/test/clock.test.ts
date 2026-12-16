import assert from "node:assert/strict";
import { test } from "node:test";
import { setDateArg, syncClock } from "../src/clock.ts";
import type { Device, ShellResult } from "../src/device.ts";

function fake(theirs: string, code = 0) {
  const cmds: string[] = [];
  const dev: Device = {
    label: "fake",
    async sh(cmd: string): Promise<ShellResult> {
      cmds.push(cmd);
      return cmd === "date +%s" ? { out: theirs, code } : { out: "", code: 0 };
    },
    async push() {},
    async pull() { return new Uint8Array(); },
  };
  return { dev, cmds };
}

const NOW = Date.UTC(2026, 11, 16, 8, 55, 23);

test("toybox SETDATE in UTC", () => {
  assert.equal(setDateArg(NOW), "121608552026.23");
  assert.equal(setDateArg(Date.UTC(2027, 0, 2, 3, 4, 5)), "010203042027.05");
});

test("a clock days behind is set, with TZ=UTC0, and saved for tgd", async () => {
  const { dev, cmds } = fake(String(NOW / 1000 - 5 * 86400));
  const r = await syncClock(dev, () => NOW);
  assert.deepEqual(r, { behind: 5 * 86400, set: true });
  assert.equal(cmds.length, 2);
  assert.match(cmds[1], /^TZ=UTC0 date 121608552026\.23 /);
  assert.match(cmds[1], /echo 1797411323 > \/data\/tinkerglass\/state\/clock/);
});

test("a clock within the slack is left alone", async () => {
  const { dev, cmds } = fake(String(NOW / 1000 - 12));
  assert.deepEqual(await syncClock(dev, () => NOW), { behind: 12, set: false });
  assert.equal(cmds.length, 1);
});

test("nothing is set from an unreadable clock or a host clock that is not sane", async () => {
  assert.equal(await syncClock(fake("garbage").dev, () => NOW), null);
  assert.equal(await syncClock(fake("123", 1).dev, () => NOW), null);
  const { dev, cmds } = fake(String(NOW / 1000));
  assert.equal(await syncClock(dev, () => Date.UTC(2001, 0, 1)), null);
  assert.equal(cmds.length, 1);
});
