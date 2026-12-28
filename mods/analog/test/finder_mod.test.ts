// The mod tangzlol_finder is on its own, with copies of what Analog FPV sends it and takes from it. Here both sides are held together:
// the messages' and the file's layout, their names and the numbers in them (finder.h, waves.h, aim.h, beep.h against its analog.h), what
// counts as a kept direction and as a beep that is played, the version it asks for, and the quick bar's way to it (Linux: the bar's program
// with the toolkit's host build, keys from $TG_UI_KEYS).
// Run: pnpm test (or tsx --test mods/analog/test/finder_mod.test.ts)
import assert from "node:assert/strict";
import { execFileSync, spawnSync } from "node:child_process";
import { mkdirSync, readdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { test } from "node:test";
import { fileURLToPath } from "node:url";
import { satisfies } from "semver";
import { hostC, linuxC } from "../../../host/testing.ts";
import { tmpDir } from "../../../host/leftovers.ts";

const MOD = resolve(dirname(fileURLToPath(import.meta.url)), "..");
const FINDER = join(MOD, "../tangzlol_finder");
const ROOT = join(MOD, "../..");
const TMP = tmpDir("tg-finder-mod-");
hostC.after(() => rmSync(TMP, { recursive: true, force: true }));
const manifest = (dir: string) => JSON.parse(readFileSync(join(dir, "mod.json"), "utf8"));

const ENTRY = readFileSync(join(MOD, "quickbar.c"), "utf8").match(/#define FINDER_ENTRY "([a-z0-9_]+)\.(\d+)"/);

test("the quick bar asks for the finder's own entry, and the finder takes this version", () => {
  const finder = manifest(FINDER);
  assert.equal(ENTRY?.[1], finder.id);
  assert.equal(finder.menu[Number(ENTRY?.[2])]?.run, "finder");
  assert.ok(satisfies(manifest(MOD).version, finder.requires.analog), `${manifest(MOD).version} is not in ${finder.requires.analog}`);
});

const STRUCTS: Record<string, string[]> = {
  finder_sample_t: ["magic", "db", "lines", "four", "ant", "channel"],
  waves_cell_t: ["t_us", "re", "im", "db", "gain", "frames", "spare"],
  waves_msg_t: ["magic", "n", "cell"],
  aim_kept_t: ["magic", "from", "ms", "dir", "err", "db"],
  beep_note: ["hz", "duty", "ms"],
  beep_msg: ["magic", "n", "note"],
};
const NUMBERS = ["FINDER_MAGIC", "FINDER_NO_DB", "FIND_LINES_ON", "WAVES_MAGIC", "WAVES_MOST", "AIM_MAGIC", "AIM_KEEP_MS", "AIM_FLIGHT", "AIM_FINDER", "BEEP_MAGIC", "BEEP_MAX"];
const NAMES = { FINDER_SOCKET: "finder.h", WAVES_SOCKET: "waves.h", AIM_FILE: "aim.h", BEEP_SOCKET: "beep.h" };

hostC.test("the messages and the file are the same on both sides", () => {
  // the names in the run directory, from the text: beep.h has its own only beside the socket calls, which Windows has not
  const name = (file: string, n: string) => readFileSync(file, "utf8").match(new RegExp(`#define ${n}\\s+"([^"]+)"`))?.[1];
  for (const [n, file] of Object.entries(NAMES)) {
    assert.ok(name(join(MOD, file), n), `${n} is in ${file}`);
    assert.equal(name(join(FINDER, "analog.h"), n), name(join(MOD, file), n), n);
  }
  const body = [
    ...Object.entries(STRUCTS).flatMap(([t, fields]) => [`printf("${t} %d\\n", (int)sizeof(${t}));`,
      ...fields.map((m) => `printf("${t}.${m} at %d, %d bytes, %s\\n", (int)offsetof(${t}, ${m}), (int)sizeof(((${t} *)0)->${m}), KIND(${t}, ${m}));`)]),
    ...NUMBERS.map((n) => `printf("${n} %lld\\n", (long long)(${n}));`),
  ];
  const layout = (name: string, includes: string[]) => {
    const c = join(TMP, `${name}.c`), bin = join(TMP, process.platform === "win32" ? `${name}.exe` : name);
    writeFileSync(c, ["#define BEEP_NO_SOCKET", "#include <stddef.h>", "#include <stdio.h>", ...includes.map((h) => `#include ${JSON.stringify(h.replaceAll("\\", "/"))}`),
      // what a field is made of, of arrays their first one
      "#define KIND(T, M) _Generic(((T *)0)->M, int8_t: \"s\", uint8_t: \"u\", int16_t: \"s\", uint16_t: \"u\", int32_t: \"s\", uint32_t: \"u\", int64_t: \"s\", uint64_t: \"u\", float: \"f\", int8_t *: \"s[]\", uint8_t *: \"u[]\", int16_t *: \"s[]\", char *: \"c[]\", default: \"other\")",
      "int main(void) {", ...body, "return 0; }", ""].join("\n"));
    execFileSync("cc", ["-std=gnu11", "-Wall", "-Wno-unused-function", "-o", bin, c, "-lm"], { stdio: "inherit" });
    return execFileSync(bin, { encoding: "utf8" }).replaceAll("\r", "").trim().split("\n");
  };
  const ours = layout("ours", ["finder.h", "waves.h", "aim.h", "beep.h"].map((h) => join(MOD, h)));
  const theirs = layout("theirs", [join(FINDER, "finder.h")]);
  assert.equal(ours.length, body.length);
  assert.deepEqual(theirs, ours);
});

test("which kept directions count, and which beeps are played, is the same text on both sides", () => {
  const text = (file: string, name: string) =>
    readFileSync(file, "utf8").match(new RegExp(`static (?:inline )?(int ${name}\\([^]*?\\n})`))?.[1].replace(/\s+/g, " ");
  for (const [name, ours, theirs] of [["aim_kept_ok", "aim.h", "analog.h"], ["beep_ok", "beep.h", "test/finder_test.c"]]) {
    assert.ok(text(join(MOD, ours), name), `${name} is in ${ours}`);
    assert.equal(text(join(FINDER, theirs), name), text(join(MOD, ours), name), name);
  }
});

linuxC.test("the quick bar's Lost drone: closes the bar, then asks core.menu for the finder; without that mod it does nothing", () => {
  const { src } = manifest(MOD).build.bins.quickbar as { src: string[] };
  const bin = join(TMP, "quickbar");
  execFileSync("cc", [
    "-DTG_HOST", "-O1", "-Wall", "-Wextra", "-Wno-unused-parameter", "-Wno-format-truncation", "-std=gnu11",
    "-I", join(ROOT, "device/sdk"), "-I", join(ROOT, "device/runtime/common"), "-I", join(ROOT, "device/lib/ui"), "-o", bin,
    ...src.map((f) => join(MOD, f)), join(ROOT, "device/lib/ui/ui.c"), join(ROOT, "device/lib/ui/draw.c"),
    join(ROOT, "device/runtime/common/tgc.c"), "-lm", "-lpthread",
  ], { stdio: "inherit" });
  const contract = readFileSync(join(ROOT, "device/sdk/tg_contract.h"), "utf8");
  const path = (name: string) => contract.match(new RegExp(`#define ${name} "([^"]+)"`))![1];
  const RUN = path("TG_PATH_RUN"), CURRENT = path("TG_PATH_CURRENT"), LOG = path("TG_PATH_LOG");
  const run = (keys: string, menu: string | null) => {
    const root = tmpDir("tg-bar-");
    for (const d of [RUN, `${RUN}/menu`, `${RUN}/display`, `${RUN}/analog`, CURRENT, LOG]) mkdirSync(join(root, d), { recursive: true });
    if (menu !== null) writeFileSync(join(root, CURRENT, path("TG_FILE_MENU")), menu);
    const r = spawnSync(bin, { env: { ...process.env, TG_ROOT: root, TG_RUN_ROOT: join(root, RUN), TG_UI_KEYS: keys, TG_UI_FONTS: join(ROOT, "device/lib/ui/font") },
      encoding: "utf8", timeout: 20000 });
    assert.equal(r.status, 0, `it failed:\n${r.stdout ?? ""}${r.stderr ?? ""}`);
    assert.ok(!readdirSync(join(root, RUN, "display")).includes("popup"), "the bar's popup has gone");
    const asked = readdirSync(join(root, RUN, "menu")).map((f) => [f.replace(/\d+-\d+$/, "N"), readFileSync(join(root, RUN, "menu", f), "utf8")]);
    rmSync(root, { recursive: true, force: true });
    return asked;
  };
  const row = (id: string, run: string) => `${id}\t500\tX\t\t\tmods/x/bin/${run}\t\n`;
  const with_ = row("analog.0", "channels") + row("tangzlol_finder.0", "finder") + row("analog.1", "quickbar");
  assert.deepEqual(run("LEFT,LEFT,OK", with_), [["launch-quickbar-N", "tangzlol_finder.0\n"]]);
  assert.deepEqual(run("LEFT,LEFT,OK", row("tangzlol_finder.0", "finder")), [["launch-quickbar-N", "tangzlol_finder.0\n"]], "the first line counts too");
  // not installed; others whose names only look like it; no menu file at all
  assert.deepEqual(run("LEFT,LEFT,OK,BACK", row("analog.0", "channels")), []);
  assert.deepEqual(run("LEFT,LEFT,OK,BACK", row("tangzlol_finder.01", "x") + row("x_tangzlol_finder.0", "x") + row("tangzlol_finder", "x")), []);
  assert.deepEqual(run("LEFT,LEFT,OK,BACK", null), []);
  // and only that tile asks for it
  assert.deepEqual(run("LEFT,LEFT,BACK", with_), []);
});
