// Thai in tg_ui (Tangzlol-FPV Mod analog): the atlases' Thai glyphs and positional forms, the forms draw.c
// chooses, and where it breaks and cuts Thai text. draw.c built for the host (thai_driver.c).
import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { readFileSync, rmSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { hostC } from "../../../../host/testing.ts";
import { tmpDir } from "../../../../host/leftovers.ts";

const { after, before, test } = hostC;

const HERE = dirname(fileURLToPath(import.meta.url));
const UI = resolve(HERE, "..");
const FONTS = join(UI, "font");
const TMP = tmpDir("thai-");
const BIN = join(TMP, process.platform === "win32" ? "thai.exe" : "thai");
before(() => {
  execFileSync("cc", ["-O1", "-Wall", "-Wextra", "-Werror", "-Wno-unused-parameter", "-Wno-format-truncation", "-std=gnu11",
    "-DTG_HOST", "-I", UI, "-I", resolve(HERE, "../../../sdk"), "-I", resolve(HERE, "../../../runtime/common"),
    "-o", BIN, join(HERE, "thai_driver.c"), "-lm"]);
});
after(() => rmSync(TMP, { recursive: true, force: true }));

/** the driver's answers to the commands, after loading the fonts */
const run = (...cmds: string[]) => {
  const out = execFileSync(BIN, { input: [`fonts ${FONTS}`, ...cmds].join("\n") + "\n" }).toString().split(/\r?\n/); // Windows writes CRLF
  assert.equal(out[0], "ok", "fonts load");
  return out.slice(1, 1 + cmds.length);
};
const one = (cmd: string) => run(cmd)[0];
const lines = (s: string) => s.split("|");
const hex = (s: string) => [...s].map((c) => c.codePointAt(0)!.toString(16)).join(" ");

const ZWSP = "\u200b";
// keep in step with draw.c (THAI_PUA_*) and font/gen_font.py (THAI_PUA)
const HIGH = 0xf500, LEFT = 0xf580, HIGHLEFT = 0xf600, DROP = 0xf680, NOTAIL = 0xf700;
const pua = (base: number, c: string) => (base + c.codePointAt(0)! - 0x0e00).toString(16);

function atlas(name: string) {
  const b = readFileSync(join(FONTS, `${name}.tgf`));
  assert.equal(b.subarray(0, 4).toString("latin1"), "TGF1");
  const count = b.readUInt16LE(10);
  const cps = new Set<number>();
  for (let i = 0; i < count; i++) cps.add(b.readUInt32LE(16 + i * 20));
  return cps;
}

test("every atlas has Thai and the positional forms", () => {
  const thai = [...Array(0x0e3b - 0x0e01).keys()].map((i) => 0x0e01 + i)
    .concat([...Array(0x0e5c - 0x0e3f).keys()].map((i) => 0x0e3f + i));
  const forms = [
    ...[0x48, 0x49, 0x4a, 0x4b, 0x4c].flatMap((t) => [HIGH + t, HIGHLEFT + t, LEFT + t]),
    ...[0x31, 0x34, 0x35, 0x36, 0x37, 0x47, 0x4d].map((v) => LEFT + v),
    ...[0x38, 0x39, 0x3a].map((v) => DROP + v),
    NOTAIL + 0x0d, NOTAIL + 0x10,
  ];
  for (const name of ["body", "strong", "small", "title", "mono"]) {
    const cps = atlas(name);
    for (const c of [...thai, ...forms, 0x3f, 0x41, 0x2026]) assert.ok(cps.has(c), `${name}: U+${c.toString(16)}`);
  }
});

test("tone marks go up over an upper vowel and over SARA AM", () => {
  assert.equal(one("shape ก่"), hex("ก่"));                          // on the consonant: the font's place
  assert.equal(one("shape กี่"), `e01 e35 ${pua(HIGH, "่")}`);
  assert.equal(one("shape กั้น"), `e01 e31 ${pua(HIGH, "้")} e19`);
  assert.equal(one("shape น้ำ"), `e19 ${pua(HIGH, "้")} e33`);
  assert.equal(one("shape กุ้ง"), hex("กุ้ง"));                       // a lower vowel does not raise it
});

test("upper marks move left of the ascender of ป ฝ ฟ ฬ", () => {
  assert.equal(one("shape ป่า"), `e1b ${pua(LEFT, "่")} e32`);
  assert.equal(one("shape ปี่"), `e1b ${pua(LEFT, "ี")} ${pua(HIGHLEFT, "่")}`);
  assert.equal(one("shape ฝั่ง"), `e1d ${pua(LEFT, "ั")} ${pua(HIGHLEFT, "่")} e07`);
  assert.equal(one("shape ฟ้า"), `e1f ${pua(LEFT, "้")} e32`);
  assert.equal(one("shape ปู่"), `e1b e39 ${pua(LEFT, "่")}`);
});

test("lower vowels: under the descender of ฎ ฏ, and ญ ฐ without their tail", () => {
  assert.equal(one("shape ฎุ"), `e0e ${pua(DROP, "ุ")}`);
  assert.equal(one("shape ฏู"), `e0f ${pua(DROP, "ู")}`);
  assert.equal(one("shape ญุ"), `${pua(NOTAIL, "ญ")} e38`);
  assert.equal(one("shape ฐุ"), `${pua(NOTAIL, "ฐ")} e38`);
  assert.equal(one("shape ญา"), hex("ญา"));                           // the tail stays without a lower vowel
});

test("marks and zero-width spaces take no width; Latin is unchanged", () => {
  const [k, kii, kZ, kk, abc, abcZ] = run("width 0 ก", "width 0 กี่", `width 0 ก${ZWSP}ข`, "width 0 กข", "width 0 Abc",
    `width 0 Ab${ZWSP}c`).map(Number);
  assert.equal(kii, k);
  assert.equal(kZ, kk);
  assert.equal(abcZ, abc);
  assert.ok(k > 0 && abc > 0);
  assert.deepEqual(run(`shape ก${ZWSP}ข`), ["e01 e02"]);
});

test("Thai breaks at zero-width spaces and spaces, never inside a cluster", () => {
  // a zero-width space is where a line may break (it stays, invisible, at the end of the line)
  assert.deepEqual(lines(one(`wrap 0 200 กดค้นหา${ZWSP}เพื่อเปลี่ยนช่อง`)), [`กดค้นหา${ZWSP}`, "เพื่อเปลี่ยนช่อง"]);
  // too narrow for a word: cut, but not before a mark or a following vowel, nor after a leading vowel
  for (const cmd of ["wrap 0 40 เพื่อเปลี่ยนช่อง", "wrap3 0 40 เพื่อเปลี่ยนช่องที่นี่", "wrap 2 25 น้ำกำลังไหลไปทางใต้"]) {
    const ls = lines(one(cmd));
    assert.ok(ls.length > 1, cmd);
    const text = cmd.split(" ").slice(3).join(" ").replaceAll(" ", ""), got = ls.join("").replaceAll(ZWSP, "");
    if (cmd.startsWith("wrap3")) assert.ok(text.startsWith(got) && ls.length === 3, cmd);   // a dialog shows three lines
    else assert.equal(got, text, cmd);
    for (const l of ls) {
      const first = l.codePointAt(0)!;
      assert.ok(!/^[ะ-ฺๅ-๎]/u.test(l), `${cmd}: "${l}" starts with a mark or following vowel (U+${first.toString(16)})`);
      assert.ok(!/[เ-ไ]$/u.test(l), `${cmd}: "${l}" ends with a leading vowel`);
    }
  }
  // the dialog's three lines
  assert.deepEqual(lines(one(`wrap3 0 260 การค้นหาจะหยุดภาพ${ZWSP}ประมาณ 13 วินาที`)),
    [`การค้นหาจะหยุดภาพ${ZWSP}`, "ประมาณ 13 วินาที"]);
  // Latin wraps at spaces as before
  assert.deepEqual(lines(one("wrap 0 300 hello world this is a long line of text")), ["hello world this is a", "long line of text"]);
});

test("cuts land on a cluster's start", () => {
  // กี่ is 9 bytes: no cut inside it
  assert.deepEqual(run("cut 5 กี่", "cut 8 กี่", "cut 9 กี่ก", "cut 3 เก", "cut 3 กา", "cut 2 ab", "cut 9 ab"), ["0", "0", "9", "0", "0", "2", "2"]);
});

test("a cluster longer than a line buffer is cut between code points, and nothing is lost", () => {
  const long = "a" + "\u0e48".repeat(200);   // 601 bytes, one cluster: longer than a dialog line (384) and a detail line (255)
  const dialog = lines(one(`wrap3 0 500 ${long}`)), detail = lines(one(`wrap 0 500 ${long}`));
  for (const l of [...dialog, ...detail]) {
    assert.ok(!l.includes("\ufffd"), "a UTF-8 sequence was split");
    assert.ok(Buffer.byteLength(l) < 384);
  }
  for (const l of detail) assert.ok(Buffer.byteLength(l) <= 255);
  assert.equal(detail.join(""), long);
  assert.ok(long.startsWith(dialog.join("")) && dialog.length >= 2);
});

test("an ellipsis cut fits its box", () => {
  for (const [font, w] of [[0, 120], [1, 200], [2, 90], [3, 260]])
    assert.ok(+one(`fit ${font} ${w} ตัวกรองช่องสัญญาณที่ยาวมากเกินกล่อง`) <= w);
});

test("a dialog line longer than its buffer breaks at a word, and not before one that ends at the buffer's end", () => {
  // 383 bytes fit the buffer: 10 letters, a space, 372 letters; then a space and more
  const text = `${"a".repeat(10)} ${"b".repeat(372)} ccc`;
  assert.deepEqual(lines(one(`wrap3 0 100000 ${text}`)), [`${"a".repeat(10)} ${"b".repeat(372)}`, "ccc"]);
  // the word runs past the buffer: the line ends before it
  const past = `${"a".repeat(10)} ${"b".repeat(380)} ccc`;
  assert.deepEqual(lines(one(`wrap3 0 100000 ${past}`)), ["a".repeat(10), "b".repeat(380), "ccc"]);
});
