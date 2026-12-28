// Tangzlol-FPV Mod's own parts. The signal alarm: when it sounds (view/alarm.h), what the UI's player accepts (beep.h), and the
// way there over the socket (Linux). The picture's brightness, contrast and colour (tone.h, view/picture.c) and the adjuster's
// keys (adjust_draw.h). What the finder is told: the phases between the antennas, the last direction (finder_mod.test.ts has the rest).
// Run: pnpm test (or tsx --test mods/analog/test/tangzlol.test.ts)
import assert from "node:assert/strict";
import { execFileSync, spawnSync } from "node:child_process";
import { readFileSync, rmSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { hostC, linuxC } from "../../../host/testing.ts";
import { tmpDir } from "../../../host/leftovers.ts";

const DIR = resolve(dirname(fileURLToPath(import.meta.url)));
const MOD = join(DIR, "..");
const TMP = tmpDir("tg-tangzlol-");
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

hostC.test("when the alarm sounds", () => ok(build("alarm_test")));

linuxC.test("beeps over the socket: the newest one plays, others and broken ones do not", () =>
  ok(build("beeper_test", ["-I", join(DIR, "../../../device/sdk"), "-ldl", "-lpthread"])));

hostC.test("the picture's brightness, contrast and colour", () => ok(build("tone_test", ["-O2", "-Wno-unused-function", "-I", join(DIR, "../../../device/lib/ui"), "-I", join(DIR, "../../../device/sdk")])));

linuxC.test("the quick bar and its page: what is drawn again after a key is what drawing all of it gives", () => {
  const ui = join(DIR, "../../../device/lib/ui");
  const bin = build("pages_test", ["-O2", "-Wno-unused-parameter", "-Wno-format-truncation", "-DTG_HOST", "-D_GNU_SOURCE", "-I", ui,
    "-I", join(DIR, "../../../device/sdk"), "-I", join(DIR, "../../../device/runtime/common")]);
  const r = spawnSync(bin, [join(ui, "font")], { encoding: "utf8", timeout: 120000 });
  assert.equal(r.status, 0, `the C test failed:\n${r.stdout ?? ""}${r.stderr ?? ""}`);
});

hostC.test("where the pilot looked before the picture went", () => ok(build("aim_test", ["-O2"])));

hostC.test("the phases between the antennas out of the combining's sums, the goggles' and the radio's", () =>
  ok(build("waves_test", ["-O2", "-Wno-misleading-indentation", join(MOD, "view/mrc4.c")])));

linuxC.test("the head's direction from the hub, now and a moment ago, and the last direction's file", () =>
  ok(build("heading_test", ["-D_GNU_SOURCE", "-I", join(DIR, "../../../device/sdk"), "-lpthread"])));

hostC.test("the setting's options are the viewer's", () => {
  const f = JSON.parse(readFileSync(join(MOD, "mod.json"), "utf8")).config.signal_alarm;
  assert.deepEqual(f.options, ["Off", "Soft", "Loud"]);
  assert.equal(f.default, "Soft");
  assert.match(readFileSync(join(MOD, "view/settings.c"), "utf8"), /ALARM\[\] = \{ "Off", "Soft", "Loud", NULL \}/);
});
