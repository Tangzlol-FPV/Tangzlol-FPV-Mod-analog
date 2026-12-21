import assert from "node:assert/strict";
import { test } from "node:test";
import { setDateArg, syncClock } from "../src/clock.ts";
import type { Device, ShellResult } from "../src/device.ts";

/** keep: what the goggles' analog program answers ("skipped": no analog mod or nothing to do) */
function fake(theirs: string, code = 0, keep = "skipped\n") {
  const cmds: string[] = [];
  const dev: Device = {
    label: "fake",
    async sh(cmd: string): Promise<ShellResult> {
      cmds.push(cmd);
      if (cmd === "date +%s") return { out: theirs, code };
      if (cmd.includes("set-date")) return { out: keep, code: keep.startsWith("usage") ? 2 : /ok=0|^set-date:/.test(keep) ? 1 : 0 };
      return { out: "", code: 0 };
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
  assert.equal(cmds.length, 3);
  assert.match(cmds[1], /^TZ=UTC0 date 121608552026\.23 /);
  assert.match(cmds[1], /echo 1797411323 > \/data\/tinkerglass\/state\/clock/);
});

test("a clock within the slack is left alone", async () => {
  const { dev, cmds } = fake(String(NOW / 1000 - 12));
  assert.deepEqual(await syncClock(dev, () => NOW), { behind: 12, set: false });
  assert.equal(cmds.length, 2);
  assert.match(cmds[1], /\[ -e \/data\/tinkerglass\/data\/analog\/date\.pending \]/);   /* only a date the mod lost */
});

test("nothing is set from an unreadable clock or a host clock that is not sane", async () => {
  assert.equal(await syncClock(fake("garbage").dev, () => NOW), null);
  assert.equal(await syncClock(fake("123", 1).dev, () => NOW), null);
  const { dev, cmds } = fake(String(NOW / 1000));
  assert.equal(await syncClock(dev, () => Date.UTC(2001, 0, 1)), null);
  assert.equal(cmds.length, 1);
});

test("a set clock goes into DJI's lasting clock too, with this computer's zone", async () => {
  const { dev, cmds } = fake(String(NOW / 1000 - 3600), 0, "ok=1\nepoch=1797411323\noffset_minutes=420\nerror=\n");
  const r = await syncClock(dev, () => NOW, 420);
  assert.deepEqual(r, { behind: 3600, set: true, kept: true });
  assert.match(cmds[2], /^if \[ -x \/vendor\/tinkerglass\/current\/mods\/analog\/bin\/analog_view \] && true; then /);
  assert.match(cmds[2], /set-date --epoch=1797411323000 --offset=420; else echo skipped; fi$/);
  assert.doesNotMatch(cmds[2], /exit/);            /* the device's rc wrapper runs after it */
});

test("a lasting clock that cannot be set is told apart", async () => {
  const { dev } = fake(String(NOW / 1000 - 3600), 0, "ok=0\nerror=the date service did not answer\n");
  assert.deepEqual(await syncClock(dev, () => NOW, 420), {
    behind: 3600,
    set: true,
    kept: false,
    keepError: "the date service did not answer",
  });
});

test("an analog 0.3.7 that fails before its answer counts as not set", async () => {
  const { dev } = fake(String(NOW / 1000 - 3600), 0, "set-date: not set: stopped while waiting for another set\n");
  assert.deepEqual(await syncClock(dev, () => NOW, 420), {
    behind: 3600,
    set: true,
    kept: false,
    keepError: "set-date: not set: stopped while waiting for another set",
  });
});

test("a clock in step whose lasting clock the analog mod lost is set there", async () => {
  const { dev, cmds } = fake(String(NOW / 1000 - 2), 0, "ok=1\n");
  assert.deepEqual(await syncClock(dev, () => NOW, -300), { behind: 2, set: false, kept: true });
  assert.match(cmds[1], /--offset=-300; else/);
});

test("an analog mod without set-date (before 0.3.7) counts as not tried", async () => {
  const { dev } = fake(String(NOW / 1000 - 3600), 0, "usage: analog_view -f MHz ...\n");
  assert.deepEqual(await syncClock(dev, () => NOW, 420), { behind: 3600, set: true });
});
