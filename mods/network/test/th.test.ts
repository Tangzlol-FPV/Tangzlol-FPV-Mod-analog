// Tangzlol-FPV Mod: the panel is in Thai, so are the reasons it gives when a setting is refused. settings.ts keeps them in English,
// as `tg network` prints them too; a reason that is new or changed there would else stand in English in the panel.
import assert from "node:assert/strict";
import test from "node:test";
import { DEFAULTS, invalid, problems, type Field } from "../web/settings.ts";
import { thai } from "../web/th.ts";

const refused: [Field, string][] = [
  ["mode", "ap"], ["mode", "off"], ["ssid", "a".repeat(33)], ["ssid", 'say "hi"'], ["ap_ssid", ""], ["ap_ssid", "back\\slash"],
  ["psk", "short"], ["psk", "a".repeat(64)], ["ap_psk", "pässwört"], ["channel", "14"], ["channel", "0"], ["channel_5g", "52"],
  ["hotspot_5g", "maybe"], ["band", "5.8"], ["country", "de"],
];
const inThai = (text: string) => /[\u0E00-\u0E7F]/.test(text) && !/\b(must|cannot|needed|bytes|characters|empty|this is)\b/.test(text);

test("every reason for a refused setting has its Thai", () => {
  for (const [field, value] of refused) {
    const why = invalid(field, value);
    assert.ok(why, `${field} ${JSON.stringify(value)} is refused`);
    assert.ok(inThai(thai(why)), `${field}: ${why} → ${thai(why)}`);
  }
  assert.ok(inThai(thai(problems({ ...DEFAULTS, mode: "join", ssid: "" }).ssid!)));
});

test("the Thai keeps the numbers and the choices", () => {
  assert.match(thai(invalid("ssid", "a".repeat(33))!), /1 ถึง 32 .*33/);
  assert.match(thai(invalid("psk", "short")!), /8 ถึง 63 .*5/);
  assert.match(thai(invalid("channel", "14")!), /1 ถึง 13/);
  assert.match(thai(invalid("channel_5g", "52")!), /36, 40, 44, 48/);
});

test("a reason nobody has translated is shown as it is", () => assert.equal(thai("something new"), "something new"));
