// The logic of both pages, the level page on a clock of its own (finder_test.c), the direction page's marks on the toolkit's drawing
// code (aim_draw_test.c), and the program itself with the toolkit's host build: keys from $TG_UI_KEYS, Analog FPV's sockets in a
// directory of the test's.
// Run in a tinkerglass checkout that has this repository at mods/tangzlol_finder:
//   npx tsx --test "mods/tangzlol_finder/test/*.test.ts"
import assert from "node:assert/strict";
import { execFileSync, spawnSync } from "node:child_process";
import { existsSync, mkdirSync, readdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";
import { hostC, linuxC } from "../../../host/testing.ts";
import { tmpDir } from "../../../host/leftovers.ts";

const DIR = resolve(dirname(fileURLToPath(import.meta.url)));
const MOD = resolve(DIR, "..");
const REPO = resolve(DIR, "../../..");
const INCLUDES = ["device/sdk", "device/runtime/common", "device/lib/ui"].flatMap((d) => ["-I", join(REPO, d)]);
const { log: LOG, run: RUN } = JSON.parse(readFileSync(join(REPO, "contract/device.json"), "utf8")).paths;
const TMP = tmpDir("tg-lost-");
hostC.after(() => rmSync(TMP, { recursive: true, force: true }));

function build(name: string, extra: string[] = []): string {
  const bin = join(TMP, process.platform === "win32" ? `${name}.exe` : name);
  execFileSync("cc", ["-O2", "-Wall", "-Wextra", "-Werror", "-std=gnu11", ...INCLUDES, ...extra, "-o", bin, join(DIR, `${name}.c`), "-lm"], { stdio: "inherit" });
  return bin;
}
function ok(bin: string, args: string[] = [], env: Record<string, string> = {}): void {
  const r = spawnSync(bin, args, { env: { ...process.env, ...env }, encoding: "utf8", timeout: 120000 });
  assert.equal(r.status, 0, `the C test failed:\n${r.stdout ?? ""}${r.stderr ?? ""}`);
}

hostC.test("what the level page hears, and how fast it beeps", () => ok(build("finder_test")));
hostC.test("a direction from a turn, the last one from before, and where the frame stands", () => ok(build("aim_test")));
hostC.test("a direction from the phase between the two outer antennas, in a field with reflections", () => ok(build("aim_wave_test")));
hostC.test("the cards and the marks: all that was drawn is wiped, and every line fits", () => {
  const bin = build("aim_draw_test", ["-Wno-unused-function", "-Wno-unused-parameter", "-Wno-format-truncation", "-DTG_HOST", "-D_GNU_SOURCE"]);
  for (const TG_UI_LANG of ["en", "th"]) ok(bin, [join(REPO, "device/lib/ui/font")], { TG_UI_LANG });
});
// aim_draw_test.c holds the English lines to it; tinkerglass itself has no Thai
const THAI = join(REPO, "device/lib/ui/lang/th.txt");
test("in Thai too, a line that sends the pilot walking says to lift the goggles", { skip: !existsSync(THAI) && "a tree without Thai" }, () => {
  const lines = readFileSync(THAI, "utf8").split(/\r?\n/);
  const shown = ["aim_draw.h", "finder_draw.h"].flatMap((f) => readFileSync(join(MOD, f), "utf8").match(/"[^"\n]*lift the goggles[^"\n]*"/gi) ?? []);
  assert.ok(shown.length >= 3, `the lines are found: ${shown.length}`);
  for (const text of shown.map((s) => s.slice(1, -1))) assert.match(lines[lines.indexOf(text) + 1] ?? "", /ยกแว่นขึ้น/, text);
});
linuxC.test("where the head points, now and a moment ago, and the last direction's file", () => ok(build("heading_test", ["-D_GNU_SOURCE", "-lpthread"])));

// ---- the program itself, with the toolkit's host build ----
let made = "";
function program(): string {
  if (made) return made;
  const { src } = JSON.parse(readFileSync(join(MOD, "mod.json"), "utf8")).build.bins.finder as { src: string[] };
  const bin = join(TMP, "finder");
  execFileSync("cc", [
    "-DTG_HOST", "-O1", "-Wall", "-Wextra", "-Wno-unused-parameter", "-Wno-format-truncation", "-std=gnu11", ...INCLUDES, "-o", bin,
    ...src.map((f) => join(MOD, f)), join(REPO, "device/lib/ui/ui.c"), join(REPO, "device/lib/ui/draw.c"),
    join(REPO, "device/runtime/common/tgc.c"), "-lm", "-lpthread",
  ], { stdio: "inherit" });
  return (made = bin);
}
/** aim.dir as Analog FPV leaves it when the picture goes (analog.h, aim_kept_t): the pilot looked 40 degrees to the left, a minute ago */
function fromFlight(): Buffer {
  const b = Buffer.alloc(32);
  b.writeUInt32LE(0x314d4941, 0);
  b.writeInt32LE(1, 4);
  b.writeBigInt64LE(process.hrtime.bigint() / 1000000n - 60000n, 8);         // CLOCK_MONOTONIC, as the program's
  b.writeFloatLE(-40, 16);
  b.writeFloatLE(30, 20);
  b.writeFloatLE(-60, 24);
  return b;
}
/** Runs it in a directory of its own: what was printed, what it logged, aim.log, and what is left in Analog FPV's run directory */
function run(bin: string, args: string[], keys: string, before?: Buffer): { out: string; log: string; aim: string; left: string[]; kept?: Buffer } {
  const root = tmpDir("tg-lost-run-"), data = join(root, "own"), analog = join(root, RUN, "analog");
  for (const d of [join(root, LOG), analog, join(root, RUN, "display"), data]) mkdirSync(d, { recursive: true });
  if (before) writeFileSync(join(analog, "aim.dir"), before);
  const r = spawnSync(bin, args, {
    env: { ...process.env, TG_ROOT: root, TG_RUN_ROOT: join(root, RUN), TG_DATA_DIR: data, TG_UI_KEYS: keys, TG_UI_FONTS: join(REPO, "device/lib/ui/font") },
    encoding: "utf8", timeout: 30000,
  });
  assert.equal(r.status, 0, `it failed:\n${r.stdout ?? ""}${r.stderr ?? ""}`);
  assert.ok(!existsSync(join(root, RUN, "display/popup")), "the popup's file has gone");
  const read = (f: string) => existsSync(f) ? readFileSync(f) : undefined;
  const o = {
    out: r.stdout, log: readdirSync(join(root, LOG)).map((f) => readFileSync(join(root, LOG, f), "utf8")).join(""),
    aim: read(join(data, "aim.log"))?.toString() ?? "", left: readdirSync(analog), kept: read(join(analog, "aim.dir")),
  };
  rmSync(root, { recursive: true, force: true });
  return o;
}

linuxC.test("the program: both pages open, take the keys and close, and leave nothing behind but their log", () => {
  const level = run(program(), [], "OK,TIMEOUT,OK,LEFT,BACK");
  assert.match(level.log, / I finder\[\d+\] open\n[^]* I finder\[\d+\] closed, nothing heard\n/);
  assert.doesNotMatch(level.log, /direction/);
  assert.equal(level.aim, "");
  assert.deepEqual(level.left, []);                 // no socket
  const both = run(program(), [], "OK,UP,OK,TIMEOUT,LEFT,BACK");
  assert.match(both.log, / I finder\[\d+\] closed, nothing heard\n[^]* I finder\[\d+\] direction: open\n[^]* I finder\[\d+\] direction: closed, no direction, 0 of 24 sectors\n/);
  assert.match(both.aim, /^# open, unix time \d+, at \d+\n[^]*# reset\n[^]*# closed\n$/);
  assert.deepEqual(both.left, []);                  // nor a direction that nobody found
});

linuxC.test("the program beside Analog FPV and core.hub, both made up: the level, the beeps, and the direction out of the phases", () => {
  const r = run(build("analog_fake", ["-D_GNU_SOURCE"]), [program()], "-");
  const [, exit, levels, phases, beeps] = /^exit (-?\d+), levels (\d+), phases (\d+), beeps (\d+)$/m.exec(r.out)!.map(Number);
  assert.equal(exit, 0);
  assert.ok(levels > 30 && phases > 30 && beeps > 5, r.out);
  assert.match(r.log, / closed, the strongest was -60 dB\n[^]* direction: open\n[^]* direction: the antennas' phases come after \d+ ms\n[^]* direction: closed, a direction, \d+ of 24 sectors\n/);
  assert.match(r.aim, /^C \d+ -?\d+\.\d /m);          // a cell, with where the head was
  assert.match(r.aim, /^R \d+ 1 -?[\d.]+ -?[\d.]+ fine 2 .* close 0$/m);     // and a direction that is clear, not only about
  // kept for the next time: from this mod, about where the drone is
  assert.deepEqual(r.left, ["aim.dir"]);
  assert.equal(r.kept!.readInt32LE(4), 2);
  assert.ok(Math.abs(r.kept!.readFloatLE(16) - 20) < 6, `${r.kept!.readFloatLE(16)} instead of 20`);
});

linuxC.test("a direction that a strong reflection leaves unclear, then the pilot beside the drone: what aim.log says of it", () => {
  const r = run(build("analog_fake", ["-D_GNU_SOURCE"]), [program(), "echoes"], "-");
  assert.match(r.out, /^exit 0, /m);
  assert.match(r.aim, /^R \d+ 1 -?[\d.]+ -?[\d.]+ fine 1 -?[\d.]+ 12\.0 .* close 0$/m);
  assert.doesNotMatch(r.aim, / fine 2 /);
  assert.match(r.aim, /^R .* close 1$/m);
  assert.doesNotMatch(r.aim, / close 1\n[^]* close 0$/m);         // the last ones
});

// Headings have no fixed zero: Analog FPV keeps it while it runs. Without it, what an earlier one left says nothing.
linuxC.test("the direction from before the picture went: shown while Analog FPV runs, and not without it", () => {
  const before = fromFlight();
  const there = run(build("analog_fake", ["-D_GNU_SOURCE"]), [program(), "silent"], "-", before);
  assert.match(there.out, /^exit 0, /m);
  assert.match(there.log, / closed, nothing heard\n[^]* direction: open\n[^]* direction: closed, the last direction, 0 of 24 sectors\n/);
  assert.deepEqual([there.left, there.kept], [["aim.dir"], before], "and is left as it was");
  const alone = run(program(), [], "UP,TIMEOUT,TIMEOUT,BACK", before);
  assert.match(alone.log, / direction: open\n[^]* direction: closed, no direction, 0 of 24 sectors\n/);
});
linuxC.test("a direction found just now is not kept when Analog FPV has gone before the page closes", () => {
  const r = run(build("analog_fake", ["-D_GNU_SOURCE"]), [program(), "leaves"], "-");
  assert.match(r.out, /^exit 0, /m);
  assert.match(r.log, / direction: the antennas' phases come after \d+ ms\n[^]* direction: closed, the last direction, \d+ of 24 sectors\n/);
  assert.deepEqual(r.left, []);
});
