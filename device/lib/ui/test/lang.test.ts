// The Thai of tg_ui's screens (Tangzlol-FPV Mod analog): lang/th.txt as draw.c shows it. draw.c built for the
// host (thai_driver.c); lang_th.h is checked against th.txt entry by entry, so a stale header fails here.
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
const TMP = tmpDir("lang-");
const BIN = join(TMP, process.platform === "win32" ? "lang.exe" : "lang");
before(() => {
  execFileSync("cc", ["-O1", "-Wall", "-Wextra", "-Werror", "-Wno-unused-parameter", "-Wno-format-truncation", "-std=gnu11",
    "-DTG_HOST", "-I", UI, "-I", resolve(HERE, "../../../sdk"), "-I", resolve(HERE, "../../../runtime/common"),
    "-o", BIN, join(HERE, "thai_driver.c"), "-lm"]);
});
after(() => rmSync(TMP, { recursive: true, force: true }));

const ZWSP = "\u200b", DOT = "·";
/** the driver's answers to the commands, with the fonts loaded and `lang` chosen */
const run = (lang: "th" | "en", ...cmds: string[]) => {
  const out = execFileSync(BIN, { input: [`fonts ${FONTS}`, `lang ${lang}`, ...cmds].join("\n") + "\n", maxBuffer: 1 << 26 })
    .toString().split(/\r?\n/); // Windows writes CRLF
  assert.deepEqual(out.slice(0, 2), ["ok", "ok"], "fonts and language");
  return out.slice(2, 2 + cmds.length);
};
const th = (...texts: string[]) => run("th", ...texts.map((t) => `tr ${t}`));

/** th.txt's entries: [English, Thai with its breaks as zero-width spaces] */
const entries = (): [string, string][] =>
  readFileSync(join(UI, "lang/th.txt"), "utf8").replaceAll("\r", "").split("\n").filter((l) => !l.startsWith("#")).join("\n").split("\n\n")
    .map((b) => b.split("\n").filter((l) => l.trim())).filter((p) => p.length)
    .map((p) => { assert.equal(p.length, 2, `an entry is two lines: ${JSON.stringify(p)}`); return [p[0], p[1].replaceAll("|", ZWSP)]; });
const HOLE = /%[ds]/;

test("every whole entry of th.txt is what the toolkit shows (lang_th.h is up to date)", () => {
  const whole = entries().filter(([en]) => !HOLE.test(en));
  assert.ok(whole.length > 150);
  assert.deepEqual(th(...whole.map(([en]) => en)), whole.map(([, t]) => t));
});

test("English stays as written when Thai is not chosen", () => {
  const texts = ["Home", "Up 3d 4h", `Common bands  ${DOT}  12 s`, "OK  open"];
  assert.deepEqual(run("en", ...texts.map((t) => `tr ${t}`)), texts);
});

test("texts with numbers and names in them", () => {
  assert.deepEqual(th("Up 3d 4h", "Up 2h 5m", "Up 7m", "Data 41% used", "12 more mods", "1 more mod", "1-8 of 20", `${DOT.repeat(3)}  4 more`),
    ["เปิดมา 3 วัน 4 ชม.", "เปิดมา 2 ชม. 5 นาที", "เปิดมา 7 นาที", "ใช้พื้นที่ข้อมูล 41%", "อีก 12 ม็อด", "อีก 1 ม็อด", "1-8 จาก 20", `${DOT.repeat(3)}  อีก 4`]);
  // what fills a %s is looked up too: a change line of the apply bar
  assert.deepEqual(th("Channel filter  ON › OFF", "Antennas  All four › Best one", "Bandwidth  20 MHz › 10 MHz"),
    ["ตัวกรองช่องสัญญาณ  เปิด › ปิด", "เสาอากาศ  รวมทั้งสี่ต้น › ต้นที่ดีที่สุด", "แบนด์วิดท์  20 MHz › 10 MHz"]);
  // a number where the entry has text, or text after its end, is no match
  assert.deepEqual(th("Up 3d 4h!", "Up xd 4h", "about s", "more mods"), ["Up 3d 4h!", "Up xd 4h", "about s", "more mods"]);
});

test("the console's Info page: sections, names, values and what stands beside them", () => {
  const texts: [string, string][] = [
    ["SYSTEM", "ระบบ"], ["TEMPERATURE AND FAN", "อุณหภูมิและพัดลม"], ["STORAGE", "พื้นที่เก็บข้อมูล"],
    ["Version", "รุ่น"], ["Uptime", "เปิดมาแล้ว"], ["Battery", "แบตเตอรี่"], ["Fan", "พัดลม"],
    ["Data", "ส่วนข้อมูล (data)"], ["Vendor", "ส่วนระบบ (vendor)"],
    ["Release", "รุ่นปล่อยจริง"], ["Dev build 5ebdba05-424b7952", "build 5ebdba05-424b7952"], ["Build tz-1", "build tz-1"],
    ["1d 2h 3m", "1 วัน 2 ชม. 3 นาที"], ["2h 3m", "2 ชม. 3 นาที"], ["3m", "3 นาที"], ["Under a minute", "ไม่ถึงหนึ่งนาที"],
    ["Since the goggles started", "นับจากเปิดแว่น"], ["Unknown", "ไม่ทราบ"], ["Measuring…", "กำลังวัด…"],
    ["12% busy", "ทำงานอยู่ 12%"], ["Load 1.2, 0.9, 0.8", "โหลดเฉลี่ย 1.2, 0.9, 0.8"],
    ["1.5 GB free", "ว่าง 1.5 GB"], ["812 MB of 2.0 GB used", "ใช้ไป 812 MB จาก 2.0 GB"],
    ["4 sensors, 41–47 °C", "เซนเซอร์ 4 จุด, 41–47 °C"], ["1 sensor, 41–41 °C", "เซนเซอร์ 1 จุด, 41–41 °C"], ["45 °C", "45 °C"],
    ["85% charged", "มีไฟ 85%"], [`85% charged  ${DOT}  charging`, `มีไฟ 85%  ${DOT}  กำลังชาร์จ`],
    ["Radio", "วิทยุ"], ["7500 rpm", "7500 รอบต่อนาที"], ["Set to 60%", "ตั้งไว้ 60%"],
  ];
  assert.deepEqual(th(...texts.map(([en]) => en)), texts.map(([, t]) => t));
});

test("texts joined by dots are translated part by part, the dots and what has no Thai kept", () => {
  assert.deepEqual(th(`Common bands  ${DOT}  12 s`, `Stops the picture  ${DOT}  about 13 s`, `Video  ${DOT}  -61 dBm`, `R5  ${DOT}  5806 MHz`,
    `37 more  ${DOT}  no video`, `SIGNAL ${DOT} NTSC`, `DEVICES & VIEWERS  ${DOT}  2 devices  ${DOT}  1 watching  ${DOT}  +3 more`),
  [`ย่านที่ใช้บ่อย  ${DOT}  12 วินาที`, `ภาพจะหยุด  ${DOT}  ประมาณ 13 วินาที`, `มีภาพ  ${DOT}  -61 dBm`, `R5  ${DOT}  5806 MHz`,
    `อีก 37  ${DOT}  ไม่มีภาพ`, `สัญญาณ ${DOT} NTSC`, `อุปกรณ์และผู้ชม  ${DOT}  2 อุปกรณ์  ${DOT}  กำลังดู 1  ${DOT}  +อีก 3`]);
});

test("what has no entry, and odd input, comes back unchanged", () => {
  const odd = ["tinkerglass", "R5", "%d more", "%s", "%", `${DOT}`, ` ${DOT} `, `a ${DOT} `, "x".repeat(600), `${"Home ".repeat(80)} ${DOT} Home`,
    `Home ${DOT} ${"y".repeat(300)}`, "ภาษาไทย", "éè"];
  assert.deepEqual(th(...odd), odd);
});

test("key hints keep the key's name", () => {
  for (const [en, t] of entries().filter(([en]) => /^((OK|BACK|UP|DOWN|LEFT|RIGHT) ?)+  /.test(en))) {
    const keys = (s: string) => s.match(/^((?:OK|BACK|UP|DOWN|LEFT|RIGHT) ?)+  /)?.[0];
    assert.equal(keys(t), keys(en), en);
  }
});

test("every font has every character of the Thai texts", () => {
  const all = entries().map(([, t]) => t.replaceAll(/%[ds]/g, ""));
  for (let font = 0; font < 5; font++)
    assert.deepEqual(run("th", ...all.map((t) => `missing ${font} ${t}`)).filter((n) => n !== "0"), [], `font ${font}`);
});

test("a long Thai text in a dialog breaks at its marked places only", () => {
  for (const [, t] of entries().filter(([, t]) => t.includes(ZWSP))) {
    const got = run("en", `wrap3 0 640 ${t}`)[0].split("|");
    assert.ok(got.length <= 3, t);
    let at = 0;
    for (const [i, line] of got.entries()) {
      assert.equal(t.indexOf(line, at), at, `"${line}" is not the text from ${at}: a break was dropped or moved`);
      at += line.length;
      if (i + 1 < got.length) assert.ok(/[ \u200b]$/.test(line) || /^[ \u200b]/.test(t.slice(at)), `"${line}" ends inside a word`);
      while (t[at] === " ") at++;   // the spaces a line break takes
    }
  }
});

test("a screen's own words are translated; a user's, a log's and the values the drawing reads are not", () => {
  const [mixed] = run("th", "state mixed");
  assert.deepEqual(mixed.split("|"), [
    "หน้าหลัก", "นำไปใช้ไม่สำเร็จ", "เปิดมา 5 นาที", "BACK  หมวด",
    "tab หน้าหลัก=-", "tab บันทึก=3",
    "live อนาล็อก=กำลังเริ่ม", "live โหมด=O4",             // the two lines the rail draws, not the third
    "สถานะ;-;-;-",
    `อนาล็อก;ใน Select Aircraft ${ZWSP}ให้${ZWSP}เลือก ANALOG;ปิด;-`,
    "Network name;-;Home;-",                               // a network called Home stays Home
    "Password;-;ยังไม่ได้ตั้ง;มีผลทันที",
    "192.168.1.7;-;คอมพิวเตอร์หรือโทรศัพท์;กำลังดู",
    "ตัวกรองช่องสัญญาณ;-;1;แก้แล้ว",                          // the switch's value is read by the drawing
    "เสาอากาศ;-;รวมทั้งสี่ต้น;-",
    `analog  ${DOT}  No video;-;12 s;-`,                   // an alert and a log line: as written
    "Failed;-;Range;-",
    "ใช้การเปลี่ยนแปลง;-;2;-",
  ]);
  // with Thai not chosen the screen is the caller's own, three live lines and all
  const [plain] = run("en", "state mixed");
  assert.ok(plain.startsWith("Home|Not applied|Up 5m|BACK  categories|tab Home=-|tab Logs=3|live Analog=Starting|live Mode=O4|live Channel=Off|STATUS;"));
});

test("dialogs, lists, messages and the log's detail", () => {
  assert.deepEqual(run("th", "state dialog", "state dropdown", "state detail", "state message"), [
    `รีบูตแว่นหรือไม่?|ม็อด${ZWSP}จะ${ZWSP}เริ่ม${ZWSP}ทำงาน${ZWSP}อีกครั้ง${ZWSP}หลัง${ZWSP}รีบูต|รีบูตเลย|ยกเลิก`,
    "ระดับ|ทุกระดับ|คำเตือน + ข้อผิดพลาด|ข้อผิดพลาด",
    "ข้อผิดพลาด|Range",                                      // the title, not the log line under it
    "กำลังนำไปใช้…|-|depth 0",
  ]);
  assert.deepEqual(run("en", "state dialog", "state detail"), ["Reboot the goggles?|The mods start again after the reboot.|Reboot now|-", "Error|Range"]);
});

test("the end of a part and an entry that changes nothing", () => {
  assert.deepEqual(th(`Home  ${DOT}  Mods   `, "Foo  bar › baz", `Foo  bar › baz  ${DOT}  12 s`),
    [`หน้าหลัก  ${DOT}  ม็อด   `, "Foo  bar › baz", `Foo  bar › baz  ${DOT}  12 วินาที`]);
});

test("the language is TG_UI_LANG's; without it a host build stays English", () => {
  const first = (lang?: string) => {
    const env = { ...process.env };
    delete env.TG_UI_LANG;
    if (lang !== undefined) env.TG_UI_LANG = lang;
    return execFileSync(BIN, { input: `fonts ${FONTS}\ntr Home\n`, env }).toString().split(/\r?\n/)[1];
  };
  assert.deepEqual([first("th"), first("en"), first(""), first()], ["หน้าหลัก", "Home", "Home", "Home"]);
});
