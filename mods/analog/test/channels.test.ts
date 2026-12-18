// The analog channel list on the host: tg_ui reads keys from $TG_UI_KEYS,
// the analog dir lives under a temporary $TG_ROOT, and the assertions read
// back the command file and the remembered channel.
// Run: pnpm test (or tsx --test mods/analog/test/channels.test.ts)
import assert from "node:assert/strict";
import { execFileSync, spawn, spawnSync } from "node:child_process";
import { existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, utimesSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { linuxC } from "../../../host/testing.ts";
import { fileURLToPath } from "node:url";
import { tmpDir } from "../../../host/leftovers.ts";

const { after, before, test } = linuxC;

const DIR = resolve(dirname(fileURLToPath(import.meta.url)));
const MOD = resolve(DIR, "..");
const REPO = resolve(DIR, "../../..");
const CONTRACT = JSON.parse(readFileSync(join(REPO, "contract/device.json"), "utf8"));
const { analog_dir: DATA, log: LOG, run: RUN, config: CONFIG } = CONTRACT.paths;
const FRESH_MIN: number = CONTRACT.limits.analog_search_fresh_min;
const POPUP_DIR = dirname(CONTRACT.files.popup as string);
const TMP = tmpDir("tg-channels-");
const BIN = join(TMP, "channels");
const PUB = join(TMP, "spec_pub");

const SPEC_PUB_SRC = `
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "spectrum.h"
static int64_t mono_ms(void) {
  struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
  return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}
int main(int argc, char **argv) {
  if (argc < 5) return 2;
  const char *scope = argv[1];
  int common = atoi(argv[2]);
  uint64_t sock_req = (uint64_t)strtoull(argv[3], NULL, 16);
  int64_t age_ms = atoll(argv[4]);
  uint64_t body_req = argc > 5 ? (uint64_t)strtoull(argv[5], NULL, 16) : sock_req;
  int sweeps = argc > 6 ? atoi(argv[6]) : 1;
  int worst = argc > 7 ? atoi(argv[7]) : 0;
  analog_spec_tx_t tx;
  if (analog_spec_tx_open(&tx, scope, sock_req) < 0) return 1;
  analog_spec_t s;
  spec_build_table(&s, common);
  s.req_id = body_req;
  s.sweeps = (uint32_t)(sweeps > 0 ? sweeps : 1);
  s.cursor = 0;
  s.ts_ms = mono_ms() + (INT64_C(1) << 32) - age_ms;
  for (int i = 0; i < s.count; i++) {
    int dbm = worst ? -84 : -78;
    if (worst) {
      int clean_f = common ? 5725 : 5600; /* A8 (Boscam A) in Common, O8 (Band O) in All */
      if ((!common && s.band[i] == 8 && s.ch[i] == 7) || (common && s.band[i] == 0 && s.ch[i] == 7)) dbm = -100;
      else if (abs((int)s.freq[i] - clean_f) <= 20) dbm = -99;
      else if (s.freq[i] == 5843) dbm = -100; /* R6 (Raceband): worst -100 dB + Video */
      else if (s.freq[i] == 5840) dbm = -41;  /* F6: second Video hit */
    } else {
      if (s.freq[i] == 5705) dbm = -92;
      else if (abs((int)s.freq[i] - 5705) <= 20) dbm = -91;
      else if (s.freq[i] == 5806) dbm = -30;
      else if (s.freq[i] == 5820) dbm = -93; /* 14 MHz from 5806 VTX: must lose to E1 (5705) */
    }
    spec_update_slot(&s, i, dbm);
    if (worst) {
      if (s.freq[i] == 5843) { s.hit[i] = 1; s.peak[i] = -100; }
      if (s.freq[i] == 5840) s.hit[i] = 1;
    } else if (s.freq[i] == 5806) {
      s.hit[i] = 1;
    }
  }
  int rc = analog_spec_tx_send(&tx, &s) == 1 ? 0 : 1;
  analog_spec_tx_close(&tx);
  return rc;
}
`;

before(() => {
  execFileSync("cc", [
    "-DTG_HOST", "-O1", "-Wall", "-Wextra", "-Wno-unused-parameter", "-Wno-format-truncation", "-std=gnu11",
    "-I", join(REPO, "device/sdk"), "-I", join(REPO, "device/runtime/common"), "-I", join(REPO, "device/lib/ui"),
    "-Wl,--wrap=tgc_mono_ms", join(MOD, "test/late_clock.c"),
    "-Wl,--wrap=tg_ui_pane", "-Wl,--wrap=tg_ui_present", "-Wl,--wrap=tg_ui_rect", "-Wl,--wrap=tg_ui_text",
    join(MOD, "test/draw_log.c"),
    "-o", BIN, join(MOD, "channels.c"), join(REPO, "device/lib/ui/ui.c"),
    join(REPO, "device/lib/ui/draw.c"), join(REPO, "device/runtime/common/tgc.c"), "-lm", "-lpthread",
  ], { stdio: "inherit" });
  const pubC = join(TMP, "spec_pub.c");
  writeFileSync(pubC, SPEC_PUB_SRC);
  execFileSync("cc", [
    "-O1", "-Wall", "-Wextra", "-std=gnu11", "-D_GNU_SOURCE",
    "-I", join(REPO, "device/sdk"), "-I", MOD,
    "-o", PUB, pubC,
  ], { stdio: "inherit" });
});
after(() => rmSync(TMP, { recursive: true, force: true }));

const SCAN = // the daemon's two layouts: est_dbm and hit are the last two columns
  "# band ch freq nf rms est_dbm hit\n" +
  "R 5 5806 0x1e 12.34 -62 1\n" +
  "E 1 5705 0x22 4.00 -87 0\n" +
  "B 3 5771 0x20 9.87 -70 1\n" +
  "R 5 5806 0x1e 11.00 -64 1\n";   // a repeated channel replaces its row

function root(opts: { conf?: string; status?: string; scan?: string | null; scanAgeMin?: number; setting?: string } = {}): string {
  const r = mkdtempSync(join(TMP, "root-"));
  const dir = join(r, DATA);
  mkdirSync(join(r, LOG), { recursive: true });
  mkdirSync(join(r, RUN, POPUP_DIR), { recursive: true });   // the list is a popup (core.display's)
  mkdirSync(dir, { recursive: true });
  if (opts.conf !== null) writeFileSync(join(dir, "analog.conf"), opts.conf ?? "mode=0\nband=R\nchannel=4\nfreq_mhz=5806\nscan_bands=0\ntheme=Ember\n");
  if (opts.status) writeFileSync(join(dir, "analog.status"), opts.status);
  if (opts.scan !== null && opts.scan !== undefined) {
    writeFileSync(join(dir, "scan-results.txt"), opts.scan);
    const then = new Date(Date.now() - (opts.scanAgeMin ?? 0) * 60000);
    utimesSync(join(dir, "scan-results.txt"), then, then);
  }
  if (opts.setting) {
    mkdirSync(join(r, CONFIG), { recursive: true });
    writeFileSync(join(r, CONFIG, "analog.conf"), opts.setting);
  }
  return r;
}

function run(r: string, keys: string, args: string[] = [], text?: string): void {
  const p = spawnSync(BIN, args, {
    env: {
      ...process.env,
      TG_ROOT: r,
      TG_RUN_ROOT: join(r, RUN),
      TG_UI_KEYS: keys,
      TG_UI_FONTS: join(REPO, "device/lib/ui/font"),
      ...(text ? { TG_UI_TEXT: text } : {}),
    },
    encoding: "utf8", timeout: 20000,
  });
  assert.equal(p.status, 0, `channels failed:\n${p.stdout ?? ""}${p.stderr ?? ""}`);
}

const start = (r: string, keys: string): Promise<number | null> => new Promise((done) => {
  spawn(BIN, [], { env: { ...process.env, TG_ROOT: r, TG_UI_KEYS: keys, TG_UI_FONTS: join(REPO, "device/lib/ui/font") }, stdio: "ignore" })
    .on("exit", done);
});

const cmd = (r: string) => (existsSync(join(r, DATA, "analog.cmd"))
  ? readFileSync(join(r, DATA, "analog.cmd"), "utf8") : "");
const conf = (r: string) => readFileSync(join(r, DATA, "analog.conf"), "utf8");

// the daemon's real status file: link, signal_db, frames… — no mode
const STATUS = (link = 0) => `link=${link}\nsignal_db=-90\nframes=42\nuptime_s=7\ndie=Sparrow2-USB3-5G\nair_model=Sparrow2-Internal-SDR\nair_sw=s2-ap-hook-b4\nair_hw=Sparrow2-RXDFE\nscan_mask=0\n`;

test("OK on a channel tunes it, remembers it and closes", () => {
  const r = root({ status: STATUS(), scan: SCAN });
  run(r, "DOWN,OK");   // R5 5806 is the strongest row, right below the search
  assert.equal(cmd(r), "set-mode analog band R ch 5 freq 5806\n");
  const c = conf(r);
  assert.match(c, /^mode=1$/m);
  assert.match(c, /^locked=1$/m);
  assert.match(c, /^band=R$/m);
  assert.match(c, /^channel=4$/m);
  assert.match(c, /^freq_mhz=5806$/m);
  assert.match(c, /^theme=Ember$/m);   // keys we do not know pass through
});

test("armed refuses the lock and the search", () => {
  const r = root({ status: STATUS(1), scan: SCAN });
  writeFileSync(join(r, DATA, "flying"), "");   // an O4 aircraft is, says the UI
  run(r, "OK,DOWN,OK,EXIT");
  assert.equal(cmd(r), "");   // nothing is ever sent while armed
});

test("analog with a picture: a search needs a second OK, and leaving re-sends the mode", () => {
  // the conf's mode is the analog state (the status has no mode); link says a picture is on air
  const r = root({ conf: "mode=1\nlocked=1\nband=R\nchannel=4\nfreq_mhz=5806\nscan_bands=0\n",
    status: STATUS(1), scan: SCAN });
  run(r, "OK,OK,EXIT");   // the page opens on SEARCH AGAIN
  assert.equal(cmd(r), "search all\nset-mode analog band R ch 5 freq 5806\n");
});

test("with a picture, one OK on the search only asks", () => {
  const r = root({ conf: "mode=1\nlocked=1\nband=R\nchannel=4\nfreq_mhz=5806\nscan_bands=0\n", status: STATUS(1), scan: SCAN });
  run(r, "OK,EXIT");
  assert.equal(cmd(r), "");
});

test("the question stays although the list itself paused the picture", async () => {
  const r = root({ conf: "mode=1\nlocked=1\nband=R\nchannel=4\nfreq_mhz=5806\nscan_bands=0\n",
    status: `state=viewing\n${STATUS(1)}`, scan: SCAN });
  const p = start(r, "OK,EXIT");
  // the list has seen the picture once it takes its lock, and then waits for the plane
  for (let i = 0; i < 500 && !existsSync(join(r, DATA, "list.lock")); i++) await new Promise((f) => setTimeout(f, 10));
  writeFileSync(join(r, DATA, "analog.status"), "state=paused\nlink=0\n");
  assert.equal(await p, 0);
  assert.equal(cmd(r), "");
});

test("armed: the first entry does not search by itself", () => {
  const r = root({ conf: "mode=0\nlocked=0\n", status: STATUS(), scan: null });
  writeFileSync(join(r, DATA, "flying"), "");
  run(r, "EXIT");
  assert.equal(cmd(r), "");
});

test("a conf that does not fit is left as it is, and the list says so", () => {
  const big = `mode=0\nband=R\nchannel=4\nfreq_mhz=5806\nlocked=0\nx=${"y".repeat(17000)}\n`;
  const r = root({ conf: big, status: STATUS(), scan: SCAN });
  run(r, "DOWN,OK,EXIT");
  assert.equal(conf(r), big);
});

test("digital, link or not: SEARCH AGAIN fires at the first OK", () => {
  const r = root({ status: STATUS(1), scan: SCAN });   // conf is digital: no picture to drop
  run(r, "OK,EXIT");
  assert.equal(cmd(r), "search all\nset-mode digital\n");
});

test("the first entry searches on its own, and leaving re-sends digital", () => {
  const r = root({ conf: "mode=0\nband=R\nchannel=4\nfreq_mhz=5806\nscan_bands=1\nlocked=0\n",
    status: STATUS(), scan: null });
  run(r, "EXIT");   // nothing remembered, no results: the search starts (common, per scan_bands), the wait is aborted
  assert.equal(cmd(r), "search common\nset-mode digital\n");
});

test("--entry-search waits out a search the entry already requested, without a second one", () => {
  const r = root({ status: STATUS(), scan: null });
  run(r, "EXIT", ["--entry-search"]);   // entry.c wrote "search …"; leaving re-sends digital
  assert.equal(cmd(r), "set-mode digital\n");
});

test("BACK during the entry's search declines the entry, and the mode is re-sent", () => {
  const r = root({ status: STATUS(), scan: null });
  run(r, "BACK", ["--entry-search"]);   // the wait aborts, the app closes without a list
  assert.equal(cmd(r), "set-mode digital\n");
});

// the console's page: what the last screen before a key says, one block per frame (tg_ui_pane's TG_UI_TEXT)
function screens(file: string): string[][] {
  return readFileSync(file, "utf8").split(/^(?=screen\t)/m).map((b) => b.trim().split("\n"));
}

type Row = { label: string; detail: string; tag: string; selected: boolean };
const rows = (screen: string[]): Row[] => screen.filter((l) => l.startsWith("item")).map((l) => l.split("\t"))
  .map((i) => ({ label: i[2], detail: i[4], tag: i[5], selected: i.at(-1) === "*" }));
const labels = (screen: string[]) => rows(screen).map((i) => i.label);

const ON_AIR = "mode=1\nlocked=1\nband=R\nchannel=4\nfreq_mhz=5806\nscan_bands=0\n";
const LAST_B3 = "mode=0\nlocked=1\nband=B\nchannel=2\nfreq_mhz=5771\nscan_bands=0\n";

test("a console page: the search first and focused, the channels with video strongest first, the rest on request", () => {
  const r = root({ conf: ON_AIR, scan: SCAN });
  const text = join(r, "ui.txt");
  run(r, "EXIT", [], text);
  const last = screens(text).at(-1)!;
  assert.equal(last[0], "screen\tAnalog channels\t\t1");
  assert.deepEqual(last.filter((l) => l.startsWith("live")).map((l) => l.split("\t").slice(1, 3)), [["Mode", "Analog"], ["Channel", "R5"]]);
  const items = rows(last);
  assert.deepEqual(items.map((i) => i.label), ["Search again", "CHANNELS", "R5  ·  5806 MHz", "B3  ·  5771 MHz", "All channels"]);
  assert.equal(items[0].selected, true, "the page opens on the search, however many channels there are");
  assert.equal(items[2].tag, "on air");
  assert.equal(items[2].detail, "Video  ·  -64 dBm");   // the repeated row's
  assert.equal(items[4].detail, "1 more  ·  no video");
});

test("OK on All channels adds the channels without video after the others and puts the cursor on the first of them", () => {
  const r = root({ conf: ON_AIR, scan: SCAN });
  const text = join(r, "ui.txt");
  run(r, "DOWN,DOWN,DOWN,DOWN,OK,EXIT", [], text);
  const last = screens(text).at(-1)!;
  const items = rows(last);
  assert.deepEqual(items.map((i) => i.label), ["Search again", "CHANNELS", "R5  ·  5806 MHz", "B3  ·  5771 MHz", "E1  ·  5705 MHz"]);
  assert.equal(items[4].detail, "No video  ·  -87 dBm");
  assert.deepEqual(items.map((i) => i.selected), [false, false, false, false, true]);
  assert.equal(cmd(r), "");
});

test("a remembered channel without video comes first, a hit keeps its place", () => {
  const r = root({ conf: "mode=0\nlocked=1\nband=E\nchannel=0\nfreq_mhz=5705\nscan_bands=0\n", scan: SCAN });
  const text = join(r, "ui.txt");
  run(r, "EXIT", [], text);
  const items = rows(screens(text).at(-1)!);
  assert.deepEqual(items.map((i) => i.label), ["Search again", "CHANNELS", "E1  ·  5705 MHz", "R5  ·  5806 MHz", "B3  ·  5771 MHz"]);
  assert.equal(items[2].tag, "last");
  assert.equal(items[2].detail, "No video  ·  -87 dBm");
  const hit = root({ conf: LAST_B3, scan: SCAN });
  run(hit, "EXIT", [], join(hit, "ui.txt"));
  assert.deepEqual(labels(screens(join(hit, "ui.txt")).at(-1)!).slice(2, 5), ["R5  ·  5806 MHz", "B3  ·  5771 MHz", "All channels"]);
  assert.equal(rows(screens(join(hit, "ui.txt")).at(-1)!)[3].tag, "last");
});

test("a remembered channel that the last search did not list is still there", () => {
  const r = root({ conf: "mode=0\nlocked=1\nband=F\nchannel=1\nfreq_mhz=5760\nscan_bands=0\n", scan: SCAN });
  const text = join(r, "ui.txt");
  run(r, "DOWN,OK,EXIT", [], text);
  const items = rows(screens(text).at(-1)!);
  assert.deepEqual(items.slice(2, 3).map((i) => [i.label, i.detail, i.tag]), [["F2  ·  5760 MHz", "Not in the last search", "last"]]);
  assert.equal(cmd(r), "set-mode analog band F ch 2 freq 5760\n");
  assert.match(conf(r), /^freq_mhz=5760$/m);
});

test("results without any video: a note, the remembered channel, and the rest behind All channels", () => {
  const none = "R 5 5806 0x1e 1.00 -90 0\nE 1 5705 0x22 4.00 -87 0\n";
  const r = root({ conf: "mode=0\nlocked=0\n", scan: none, scanAgeMin: 0 });
  const text = join(r, "ui.txt");
  run(r, "EXIT", [], text);
  assert.equal(cmd(r), "");   // O4 mode: no search by itself
  const items = rows(screens(text).at(-1)!);
  assert.deepEqual(items.map((i) => i.label), ["Search again", "No video found", "All channels"]);
  assert.equal(items[2].detail, "2 more  ·  no video");
});

test("no results at all: the page says so and has only the search", () => {
  const r = root({ conf: "mode=0\nlocked=0\n", scan: null, setting: "search_on_open=0\n" });
  const text = join(r, "ui.txt");
  run(r, "EXIT", [], text);
  assert.deepEqual(labels(screens(text).at(-1)!), ["Search", "No channels yet"]);
});

test("a picture on air: the search row says that it stops the picture", () => {
  const r = root({ conf: ON_AIR, status: STATUS(1), scan: SCAN });
  const text = join(r, "ui.txt");
  run(r, "EXIT", [], text);
  assert.equal(rows(screens(text).at(-1)!)[0].detail, "Stops the picture  ·  about 13 s");
});

const searches = (r: string) => cmd(r).startsWith("search");

test("opening searches by itself when the last search is older than the contract's limit, and not before", () => {
  const stale = root({ conf: ON_AIR, status: STATUS(0), scan: SCAN, scanAgeMin: FRESH_MIN + 1 });
  run(stale, "EXIT");
  assert.equal(cmd(stale), "search all\nset-mode analog band R ch 5 freq 5806\n");
  const fresh = root({ conf: ON_AIR, status: STATUS(0), scan: SCAN, scanAgeMin: FRESH_MIN - 1 });
  run(fresh, "EXIT");
  assert.equal(cmd(fresh), "");
});

test("opening never searches over a picture on air, however old the results", () => {
  const r = root({ conf: ON_AIR, status: STATUS(1), scan: SCAN, scanAgeMin: 600 });
  run(r, "EXIT");
  assert.equal(cmd(r), "");
  const nothing = root({ conf: ON_AIR, status: STATUS(1), scan: null });
  run(nothing, "EXIT");
  assert.equal(cmd(nothing), "");
});

test("analog without a picture is searched on open when the last search found no video", () => {
  const r = root({ conf: ON_AIR, status: STATUS(0), scan: "R 5 5806 0x1e 1.00 -90 0\n", scanAgeMin: 0 });
  run(r, "EXIT");
  assert.equal(cmd(r), "search all\nset-mode analog band R ch 5 freq 5806\n");
});

test("O4 mode: only the very first entry searches by itself, an O4 aircraft may be linked", () => {
  // the O4 link is not visible here (analog.status is the analog radio's), and a search drops it
  const stale = root({ conf: "mode=0\nlocked=0\n", status: STATUS(), scan: SCAN, scanAgeMin: 600 });
  run(stale, "EXIT");
  assert.equal(cmd(stale), "");
  const none = root({ conf: "mode=0\nlocked=0\n", status: STATUS(), scan: "R 5 5806 0x1e 1.00 -90 0\n", scanAgeMin: 0 });
  run(none, "EXIT");
  assert.equal(cmd(none), "");
  const first = root({ conf: "mode=0\nlocked=0\n", status: STATUS(), scan: null });
  run(first, "EXIT");
  assert.equal(cmd(first), "search all\nset-mode digital\n");
});

test("opening never searches while an O4 aircraft is armed", () => {
  const r = root({ conf: ON_AIR, status: STATUS(0), scan: SCAN, scanAgeMin: 600 });
  writeFileSync(join(r, DATA, "flying"), "");
  run(r, "EXIT");
  assert.equal(cmd(r), "");
});

test("search_on_open off: only the very first entry searches by itself", () => {
  const off = "search_on_open=0\n";
  const stale = root({ conf: "mode=0\nlocked=0\n", status: STATUS(), scan: SCAN, scanAgeMin: 600, setting: off });
  run(stale, "EXIT");
  assert.equal(searches(stale), false, "old results do not start one");
  const first = root({ conf: "mode=0\nlocked=0\n", status: STATUS(), scan: null, setting: off });
  run(first, "EXIT");
  assert.equal(searches(first), true, "nothing remembered and no results does");
  const remembered = root({ conf: LAST_B3, status: STATUS(), scan: null, setting: off });
  run(remembered, "EXIT");
  assert.equal(searches(remembered), false);
});

test("after a search the cursor stays on it: another is one OK away", () => {
  const r = root({ conf: "mode=0\nlocked=0\n", status: STATUS(), scan: SCAN });
  const text = join(r, "ui.txt");
  run(r, "OK,EXIT", [], text);   // the radio does not answer: the wait runs out and shows the list again
  assert.equal(cmd(r), "search all\nset-mode digital\n");
  const last = screens(text).at(-1)!;
  assert.equal(rows(last)[0].selected, true);
  assert.equal(rows(last).filter((i) => i.selected).length, 1);
});

test("digital: the remembered channel is the last one, and a refusal shows in the head", () => {
  const r = root({ conf: LAST_B3, scan: SCAN });
  writeFileSync(join(r, DATA, "flying"), "");
  const text = join(r, "ui.txt");
  run(r, "DOWN,DOWN,OK,EXIT", [], text);
  const all = screens(text);
  const before = all.at(-2)!, after = all.at(-1)!;
  assert.ok(before.some((l) => l.startsWith("item") && l.includes("B3  ·  5771 MHz") && l.split("\t")[5] === "last" && l.endsWith("\t*")));
  assert.equal(after[0], "screen\tAnalog channels\tRefused: O4 armed\t1");
  assert.equal(cmd(r), "");
});

function waitExit(p: ReturnType<typeof spawn>, label: string, timeoutMs = 5000): Promise<number | null> {
  if (p.exitCode !== null) return Promise.resolve(p.exitCode);
  return new Promise((resolveExit, rejectExit) => {
    const t = setTimeout(() => {
      p.off("exit", onExit);
      rejectExit(new Error(`channels did not exit within ${timeoutMs} ms (${label})`));
    }, timeoutMs);
    const onExit = (code: number | null) => {
      clearTimeout(t);
      resolveExit(code);
    };
    p.once("exit", onExit);
  });
}

test("Search tab Live Spectrum uses RAM socket IPC, ignores mismatched req_id & old live_error, jumps to neighbor-cleanest (UP), and tunes on OK", async () => {
  // Pre-seed an old live_error=1 from a previous request; an unchanged pre-request status must NOT fail the new live sweep.
  const r = root({ status: "state=searched\nlive_error=1\nlink=0\n", scan: SCAN });
  const dataDir = join(r, DATA);

  const text = join(r, "ui.txt");
  const p = spawn(BIN, [], {
    env: {
      ...process.env,
      TG_ROOT: r,
      TG_RUN_ROOT: join(r, RUN),
      TG_UI_KEYS: "-",
      TG_UI_FONTS: join(REPO, "device/lib/ui/font"),
      TG_UI_TEXT: text,
    },
    stdio: ["pipe", "ignore", "pipe"],
  });
  let err = "";
  p.stderr.on("data", (d) => { err += d.toString(); });
  const send = (k: string) => p.stdin.write(`${k}\n`);

  try {
    for (const k of [...TO_SEARCH_FROM_R5.split(","), "DOWN", "OK"]) send(k);
    // Wait for `search live all <req_id>` command
    let reqId = "";
    for (let i = 0; i < 200; i++) {
      const m = cmd(r).match(/^search live all ([0-9a-f]+)$/m);
      if (m) { reqId = m[1]; break; }
      await new Promise((f) => setTimeout(f, 20));
    }
    assert.ok(reqId, `expected search live all <req_id>, got: ${cmd(r)}`);
    // No spectrum.live file should ever be created on flash/run dir
    assert.equal(existsSync(join(r, RUN, "analog/spectrum.live")), false);
    await new Promise((f) => setTimeout(f, 150));
    const screensBefore = screens(text).length;

    // Datagram with mismatched payload req_id is ignored (no live redraw)
    assert.equal(spawnSync(PUB, [dataDir, "0", reqId, "0", "deadbeef"]).status, 0);
    await new Promise((f) => setTimeout(f, 150));
    assert.equal(screens(text).length, screensBefore, "mismatched req_id payload should be ignored");

    // Matching fresh snapshot (E1 5705 MHz cleanest; 5820 MHz is -93 but 14 MHz from -30 dBm VTX on 5806) -> triggers LIVE redraw
    assert.equal(spawnSync(PUB, [dataDir, "0", reqId, "0"]).status, 0);
    for (let i = 0; i < 100 && screens(text).length <= screensBefore; i++)
      await new Promise((f) => setTimeout(f, 20));
    assert.ok(screens(text).length > screensBefore, "matching req_id snapshot should trigger live redraw");
    assert.doesNotMatch(readFileSync(text, "utf8"), /Live Spectrum unavailable/, "old pre-request live_error must not fail new live sweep");

    const exited = waitExit(p, "OK tune in live spectrum");
    send("UP");
    send("OK");
    const code = await exited;
    assert.equal(code, 0, `channels failed (${code}): ${err}`);
    assert.equal(cmd(r), `search live all ${reqId}\nset-mode analog band E ch 1 freq 5705\n`);
    assert.match(conf(r), /^band=E$/m);
    assert.match(conf(r), /^channel=0$/m);
    assert.match(conf(r), /^freq_mhz=5705$/m);
  } finally {
    if (p.exitCode === null) p.kill();
  }
});

test("Search tab Live Spectrum detects stopped/unavailable/stale scan and exits live mode when conf save fails (tr == 1)", async () => {
  // 1. Service reports live_error=1 -> UI shows error note, BACK returns to Search tab & restores mode, second BACK exits
  const r1 = root({ status: STATUS(), scan: SCAN });
  const text1 = join(r1, "ui1.txt");
  const p1 = spawn(BIN, [], {
    env: { ...process.env, TG_ROOT: r1, TG_RUN_ROOT: join(r1, RUN), TG_UI_KEYS: "-", TG_UI_FONTS: join(REPO, "device/lib/ui/font"), TG_UI_TEXT: text1 },
    stdio: ["pipe", "ignore", "ignore"],
  });
  try {
    for (const k of [...TO_SEARCH_FROM_R5.split(","), "DOWN", "OK"]) p1.stdin.write(`${k}\n`);
    for (let i = 0; i < 100 && !cmd(r1).includes("search live all "); i++) await new Promise((f) => setTimeout(f, 20));
    writeFileSync(join(r1, DATA, "analog.status"), "state=searched\nlive_error=1\nlink=0\n");
    for (let i = 0; i < 100 && !readFileSync(text1, "utf8").includes("Live Spectrum unavailable"); i++)
      await new Promise((f) => setTimeout(f, 25));
    assert.match(readFileSync(text1, "utf8"), /screen\tAnalog channels\tLive Spectrum unavailable\t1/);
    p1.stdin.write("BACK\n");
    for (let i = 0; i < 100 && !cmd(r1).includes("set-mode digital"); i++)
      await new Promise((f) => setTimeout(f, 20));
    assert.equal(p1.exitCode, null, "BACK in live mode should return to Search tab, not close the app");
    assert.match(screens(text1).at(-1)!.join("\n"), /\tLive Spectrum\t/);
    const exited1 = waitExit(p1, "second BACK exits after live_error");
    p1.stdin.write("BACK\n");
    assert.equal(await exited1, 0);
    assert.match(cmd(r1), /^search live all [0-9a-f]+\nset-mode digital\n$/);
  } finally {
    if (p1.exitCode === null) p1.kill();
  }

  // 2. Deterministic LIVE -> STALE transition using controllable test clock (no tight scheduling window)
  const rStale = root({ status: STATUS(), scan: SCAN });
  const dataStale = join(rStale, DATA);
  const clockFile = join(rStale, "clock_offset_ms");
  writeFileSync(clockFile, "0\n");
  const textStale = join(rStale, "ui_stale.txt");
  const pS = spawn(BIN, [], {
    env: {
      ...process.env,
      TG_ROOT: rStale,
      TG_RUN_ROOT: join(rStale, RUN),
      TG_TEST_CLOCK_FILE: clockFile,
      TG_UI_KEYS: "-",
      TG_UI_FONTS: join(REPO, "device/lib/ui/font"),
      TG_UI_TEXT: textStale,
    },
    stdio: ["pipe", "ignore", "ignore"],
  });
  try {
    for (const k of [...TO_SEARCH_FROM_R5.split(","), "DOWN", "OK"]) pS.stdin.write(`${k}\n`);
    let reqId = "";
    for (let i = 0; i < 100; i++) {
      const m = cmd(rStale).match(/^search live all ([0-9a-f]+)$/m);
      if (m) { reqId = m[1]; break; }
      await new Promise((f) => setTimeout(f, 20));
    }
    assert.ok(reqId);
    await new Promise((f) => setTimeout(f, 120));
    const beforeLive = screens(textStale).length;
    // Publish a completely fresh packet (age_ms = 0), wait for LIVE redraw, then advance clock +5000 ms
    assert.equal(spawnSync(PUB, [dataStale, "0", reqId, "0"]).status, 0);
    for (let i = 0; i < 100 && screens(textStale).length <= beforeLive; i++)
      await new Promise((f) => setTimeout(f, 20));
    assert.ok(screens(textStale).length > beforeLive, "fresh snapshot should transition popup to LIVE");
    writeFileSync(clockFile, "5000\n");
    for (let i = 0; i < 100 && !readFileSync(textStale, "utf8").includes("Live sweep stopped"); i++)
      await new Promise((f) => setTimeout(f, 25));
    assert.match(readFileSync(textStale, "utf8"), /screen\tAnalog channels\tLive sweep stopped\t1/);
    const exitedS = waitExit(pS, "EXIT after stale sweep");
    pS.stdin.write("EXIT\n");
    assert.equal(await exitedS, 0);
    assert.match(cmd(rStale), /^search live all [0-9a-f]+\nset-mode digital\n$/);
  } finally {
    if (pS.exitCode === null) pS.kill();
  }

  // 3. Tune accepted (cmd appended) but conf save fails (oversized conf -> tr == 1): leaves live mode, keeps "Tuned, not saved", and EXIT does not re-send restore
  const big = `mode=0\nband=R\nchannel=4\nfreq_mhz=5806\nlocked=0\nx=${"y".repeat(17000)}\n`;
  const r2 = root({ conf: big, status: STATUS(), scan: SCAN });
  const text2 = join(r2, "ui2.txt");
  run(r2, `${TO_SEARCH_FROM_R5},DOWN,OK,OK,EXIT`, [], text2);
  const lastScreen = screens(text2).at(-1)!.join("\n");
  assert.match(lastScreen, /Tuned, not saved/);
  assert.match(lastScreen, /\tLive Spectrum\t/);
  assert.match(cmd(r2), /^search live all [0-9a-f]+\nset-mode analog band R ch 5 freq 5806\n$/);
});

test("Search tab Live Spectrum respects Common scope, on-air confirmation, armed gate, and BACK returns to Search tab restoring mode immediately", () => {
  // Common scope: first BACK stops sweep, immediately restores digital, returns to Search tab; second BACK closes app without duplicate restore
  const r1 = root({ conf: "mode=0\nband=R\nchannel=4\nfreq_mhz=5806\nscan_bands=1\n", status: STATUS(), scan: SCAN });
  const text1 = join(r1, "ui_back.txt");
  run(r1, `${TO_SEARCH_FROM_R5},DOWN,OK,BACK,BACK`, [], text1);
  assert.match(cmd(r1), /^search live common [0-9a-f]+\nset-mode digital\n$/);
  assert.match(screens(text1).at(-1)!.join("\n"), /\tLive Spectrum\t.*\*/);

  // On air: first OK only asks for confirmation; second OK starts live sweep; BACK restores R5 & returns to Search tab; second BACK exits
  const r2 = root({ conf: ON_AIR, status: STATUS(1), scan: SCAN });
  run(r2, `${TO_SEARCH_FROM_R5},DOWN,OK,EXIT`);
  assert.equal(cmd(r2), "");
  run(r2, `${TO_SEARCH_FROM_R5},DOWN,OK,OK,BACK,BACK`);
  assert.match(cmd(r2), /^search live all [0-9a-f]+\nset-mode analog band R ch 5 freq 5806\n$/);

  // Armed O4 refuses live spectrum
  const r3 = root({ status: STATUS(1), scan: SCAN });
  writeFileSync(join(r3, DATA, "flying"), "");
  run(r3, `${TO_SEARCH_FROM_R5},DOWN,OK,EXIT`);
  assert.equal(cmd(r3), "");
});

type DrawRect = { x: number; y: number; w: number; h: number; col: string };
type DrawText = { font: number; x: number; y: number; w: number; text: string };

function parseDrawLog(file: string): { seq: number; rects: DrawRect[]; texts: DrawText[] } {
  let seq = 0;
  const rects: DrawRect[] = [];
  const texts: DrawText[] = [];
  if (!existsSync(file)) return { seq, rects, texts };
  for (const line of readFileSync(file, "utf8").split("\n")) {
    if (!line) continue;
    const f = line.split("\t");
    if (f[0] === "frame") seq = +f[1];
    else if (f[0] === "rect") rects.push({ x: +f[1], y: +f[2], w: +f[3], h: +f[4], col: f[5] });
    else if (f[0] === "text") texts.push({ font: +f[1], x: +f[2], y: +f[3], w: +f[4], text: f.slice(5).join("\t") });
  }
  return { seq, rects, texts };
}

async function waitDrawFrame(file: string, afterSeq: number, mustContain: string): Promise<number> {
  for (let i = 0; i < 150; i++) {
    const d = parseDrawLog(file);
    if (d.seq > afterSeq && d.texts.some((t) => t.text === mustContain)) return d.seq;
    await new Promise((f) => setTimeout(f, 20));
  }
  const d = parseDrawLog(file);
  assert.fail(`timed out waiting for frame > ${afterSeq} containing "${mustContain}" (last seq=${d.seq})`);
}

function assertSpectrumLayout(
  drawLog: string,
  expected: {
    sweep: string;
    cleanCh: string;
    cleanRest: string;
    sub: string;
    selCh: string;
    selBand: string;
    selTag: "Video" | "Cleanest";
    sig: string;
  },
): void {
  const { rects, texts } = parseDrawLog(drawLog);
  const topCards = rects.filter((r) => r.h === 62 && r.w > 300).sort((a, b) => a.x - b.x);
  assert.equal(topCards.length, 2, "expected 2 top header cards");
  const [card1, card2] = topCards;
  const chart = rects.find((r) => r.h === 544);
  assert.ok(chart, "expected chart card");
  const strip = rects.find((r) => r.h === 52);
  assert.ok(strip, "expected selected channel strip");

  // 1. Left status header: title and sweep counter do not overlap and stay inside card1
  const title = texts.find((t) => t.text === "Live Spectrum");
  const sweep = texts.find((t) => t.text === expected.sweep);
  assert.ok(title && sweep, `expected Live Spectrum and ${expected.sweep}`);
  assert.ok(title.x >= card1.x + 20, "title inside card1");
  assert.ok(title.x + title.w + 8 <= sweep.x, `title (${title.x + title.w}) overlaps sweep (${sweep.x})`);
  assert.ok(sweep.x + sweep.w <= card1.x + card1.w - 8, `sweep overflows card1 (${sweep.x + sweep.w} > ${card1.x + card1.w - 8})`);

  // 2. Right cleanest header: "Cleanest" fits inside chip and value fits inside card2 with "MHz"
  const cleanChip = rects.find((r) => r.h === 62 && r.x === card2.x && r.w < 300);
  const cleanLbl = texts.find((t) => t.text === "Cleanest");
  const cleanCh = texts.find((t) => t.x >= card2.x && t.y >= card2.y && t.y < card2.y + card2.h && t.text === expected.cleanCh);
  const cleanRest = texts.find((t) => t.x >= card2.x && t.y >= card2.y && t.y < card2.y + card2.h && t.text === expected.cleanRest);
  assert.ok(cleanChip && cleanLbl, "expected cleanest chip and label");
  assert.ok(cleanLbl.x >= cleanChip.x + 4 && cleanLbl.x + cleanLbl.w <= cleanChip.x + cleanChip.w - 4,
    `"Cleanest" (${cleanLbl.w}px) overflows chip (${cleanChip.w}px)`);
  assert.ok(cleanCh && cleanRest, `expected cleanest ${expected.cleanCh}${expected.cleanRest}`);
  assert.ok(cleanCh.x >= cleanChip.x + cleanChip.w + 6, "cleanest channel runs into chip");
  assert.ok(cleanRest.x >= cleanCh.x + cleanCh.w, "cleanest detail overlaps channel");
  assert.ok(cleanRest.x + cleanRest.w <= card2.x + card2.w - 8,
    `cleanest detail overflows card2 (${cleanRest.x + cleanRest.w} > ${card2.x + card2.w - 8})`);

  // 3. Chart subtitle stays cleanly left of the legend
  const sub = texts.find((t) => t.text === expected.sub);
  const legendDots = rects.filter((r) => r.w === 10 && r.h === 10 && r.y >= chart.y && r.y < chart.y + 40);
  assert.ok(sub, `expected chart subtitle "${expected.sub}"`);
  assert.equal(legendDots.length, 4, "expected 4 legend dots");
  const legendLeft = Math.min(...legendDots.map((d) => d.x));
  assert.ok(sub.x >= chart.x + 12, "subtitle inside chart");
  assert.ok(sub.x + sub.w + 12 <= legendLeft,
    `subtitle "${sub.text}" (${sub.x + sub.w}) runs into legend (${legendLeft})`);

  // 4. Selected channel strip: channel + full band + pill tag never collide with right-aligned Now/Peak dB
  const stripTexts = texts.filter((t) => t.y >= strip.y && t.y < strip.y + strip.h);
  const selCh = stripTexts.find((t) => t.text === expected.selCh);
  const selRest = stripTexts.find((t) => t.text.includes(expected.selBand));
  const tagLbl = stripTexts.find((t) => t.text === expected.selTag);
  const sig = stripTexts.find((t) => t.text === expected.sig);
  const tagChip = rects.find((r) => r.h === 30 && r.y >= strip.y && r.y + r.h <= strip.y + strip.h);
  assert.ok(selCh && selRest && tagLbl && tagChip && sig,
    `expected full selected strip (${expected.selCh}, ${expected.selBand}, ${expected.selTag}, ${expected.sig})`);
  assert.ok(selRest.x >= selCh.x + selCh.w, "channel rest overlaps channel code");
  assert.ok(tagChip.x >= selRest.x + selRest.w + 6, "tag chip overlaps band name");
  assert.ok(tagLbl.x >= tagChip.x + 4 && tagLbl.x + tagLbl.w <= tagChip.x + tagChip.w - 4,
    `tag "${tagLbl.text}" (${tagLbl.w}px) overflows its chip (${tagChip.w}px)`);
  assert.ok(tagChip.x + tagChip.w + 12 <= sig.x,
    `selected strip tag (${tagChip.x + tagChip.w}) overlaps "${sig.text}" (${sig.x})`);
  assert.ok(sig.x + sig.w <= strip.x + strip.w - 8,
    `signal readout overflows strip (${sig.x + sig.w} > ${strip.x + strip.w - 8})`);
}

test("Live Spectrum layout has zero text overlap or right-edge overflow in All and Common worst cases", async () => {
  // Run both All (63 ch, O8 cleanest -100 dB, R6 Raceband + Video -100 dB, sweep 120)
  // and Common (39 ch, A8 Boscam A cleanest -100 dB, R6 Raceband + Video -> UP -> A8 Boscam A + Cleanest, sweep 99)
  const cases = [
    {
      common: 0,
      sweeps: 120,
      sweepText: "#120",
      cleanCh: "O8",
      cleanRest: " · 5600 MHz (-100 dB)",
      sub: "5473–5953 · 63 ch · Video: F6 R6",
      upBand: "Band O",
    },
    {
      common: 1,
      sweeps: 99,
      sweepText: "#99",
      cleanCh: "A8",
      cleanRest: " · 5725 MHz (-100 dB)",
      sub: "5645–5945 · 39 ch · Video: F6 R6",
      upBand: "Boscam A",
    },
  ] as const;

  for (const tc of cases) {
    const r = root({
      conf: `mode=0\nband=R\nchannel=5\nfreq_mhz=5843\nscan_bands=${tc.common}\n`,
      status: STATUS(),
      scan: SCAN,
    });
    const dataDir = join(r, DATA);
    const text = join(r, "ui.txt");
    const drawLog = join(r, "draw.log");
    const p = spawn(BIN, [], {
      env: {
        ...process.env,
        TG_ROOT: r,
        TG_RUN_ROOT: join(r, RUN),
        TG_UI_KEYS: "-",
        TG_UI_FONTS: join(REPO, "device/lib/ui/font"),
        TG_UI_TEXT: text,
        TG_TEST_DRAW_LOG: drawLog,
      },
      stdio: ["pipe", "ignore", "pipe"],
    });
    let err = "";
    p.stderr.on("data", (d) => { err += d.toString(); });
    try {
      // From R6 (col 5): 6x LEFT -> rail, 2x DOWN -> Search, OK -> content, DOWN -> Live Spectrum, OK -> start
      for (const k of ["LEFT", "LEFT", "LEFT", "LEFT", "LEFT", "LEFT", "DOWN", "DOWN", "OK", "DOWN", "OK"])
        p.stdin.write(`${k}\n`);
      let reqId = "";
      for (let i = 0; i < 200; i++) {
        const m = cmd(r).match(/^search live (?:all|common) ([0-9a-f]+)$/m);
        if (m) { reqId = m[1]; break; }
        await new Promise((f) => setTimeout(f, 20));
      }
      assert.ok(reqId, `expected search live request (common=${tc.common})`);
      const startSeq = await waitDrawFrame(drawLog, 0, "Starting…");

      assert.equal(spawnSync(PUB, [dataDir, String(tc.common), reqId, "0", reqId, String(tc.sweeps), "1"]).status, 0);
      const liveSeq = await waitDrawFrame(drawLog, startSeq, tc.sweepText);

      // Verify selected R6 (Raceband) + Video chip + -100 dB
      assertSpectrumLayout(drawLog, {
        sweep: tc.sweepText,
        cleanCh: tc.cleanCh,
        cleanRest: tc.cleanRest,
        sub: tc.sub,
        selCh: "R6",
        selBand: "Raceband",
        selTag: "Video",
        sig: "Now -100 dB · Peak -100 dB",
      });

      // Press UP to jump to cleanest channel (Boscam A in Common, Band O in All) + Cleanest chip + -100 dB
      p.stdin.write("UP\n");
      await waitDrawFrame(drawLog, liveSeq, "Cleanest");

      assertSpectrumLayout(drawLog, {
        sweep: tc.sweepText,
        cleanCh: tc.cleanCh,
        cleanRest: tc.cleanRest,
        sub: tc.sub,
        selCh: tc.cleanCh,
        selBand: tc.upBand,
        selTag: "Cleanest",
        sig: "Now -100 dB · Peak -100 dB",
      });

      const exited = waitExit(p, `layout exit common=${tc.common}`);
      p.stdin.write("EXIT\n");
      assert.equal(await exited, 0, `channels failed (common=${tc.common}): ${err}`);
    } finally {
      if (p.exitCode === null) p.kill();
    }
  }
});
