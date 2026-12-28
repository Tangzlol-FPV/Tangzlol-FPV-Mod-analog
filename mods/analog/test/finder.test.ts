// Tangzlol-FPV Mod's own parts. The signal alarm, the finder and their beeps: when they sound (view/alarm.h, finder.h), what
// the UI's player accepts (beep.h), and the way there over the sockets (Linux). The picture's brightness, contrast and
// colour (tone.h, view/picture.c) and the adjuster's keys (adjust_draw.h).
// Run: pnpm test (or tsx --test mods/analog/test/finder.test.ts)
import assert from "node:assert/strict";
import { execFileSync, spawnSync } from "node:child_process";
import { readFileSync, rmSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { hostC, linuxC } from "../../../host/testing.ts";
import { tmpDir } from "../../../host/leftovers.ts";

const DIR = resolve(dirname(fileURLToPath(import.meta.url)));
const MOD = join(DIR, "..");
const TMP = tmpDir("tg-finder-");
hostC.after(() => rmSync(TMP, { recursive: true, force: true }));

function build(name: string, extra: string[] = []): string {
  const bin = join(TMP, process.platform === "win32" ? `${name}.exe` : name);
  execFileSync("cc", ["-O1", "-Wall", "-Wextra", "-Werror", "-std=gnu11", ...extra, "-o", bin, join(DIR, `${name}.c`), "-lm"], { stdio: "inherit" });
  return bin;
}
function ok(bin: string): void {
  const r = spawnSync(bin, { encoding: "utf8", timeout: 60000 });
  assert.equal(r.status, 0, `the C test failed:\n${r.stdout ?? ""}${r.stderr ?? ""}`);
}

hostC.test("when the alarm and the finder sound", () => ok(build("finder_test")));

linuxC.test("beeps over the socket: the newest one plays, others and broken ones do not", () =>
  ok(build("beeper_test", ["-I", join(DIR, "../../../device/sdk"), "-ldl", "-lpthread"])));

hostC.test("the picture's brightness, contrast and colour", () => ok(build("tone_test", ["-O2", "-Wno-unused-function", "-I", join(DIR, "../../../device/lib/ui"), "-I", join(DIR, "../../../device/sdk")])));

linuxC.test("the quick bar and its pages: what is drawn again after a key is what drawing all of it gives", () => {
  const ui = join(DIR, "../../../device/lib/ui");
  const bin = build("pages_test", ["-O2", "-Wno-unused-parameter", "-Wno-format-truncation", "-DTG_HOST", "-D_GNU_SOURCE", "-I", ui,
    "-I", join(DIR, "../../../device/sdk"), "-I", join(DIR, "../../../device/runtime/common")]);
  const r = spawnSync(bin, [join(ui, "font")], { encoding: "utf8", timeout: 120000 });
  assert.equal(r.status, 0, `the C test failed:\n${r.stdout ?? ""}${r.stderr ?? ""}`);
});

hostC.test("the setting's options are the viewer's", () => {
  const f = JSON.parse(readFileSync(join(MOD, "mod.json"), "utf8")).config.signal_alarm;
  assert.deepEqual(f.options, ["Off", "Soft", "Loud"]);
  assert.equal(f.default, "Soft");
  assert.match(readFileSync(join(MOD, "view/settings.c"), "utf8"), /ALARM\[\] = \{ "Off", "Soft", "Loud", NULL \}/);
});
