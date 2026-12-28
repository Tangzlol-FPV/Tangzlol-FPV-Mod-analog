// Tangzlol-FPV Mod: the reasons settings.ts gives for refusing a value, in Thai for the panel. settings.ts itself stays English:
// `tg network` prints the same reasons.
// SPDX-License-Identifier: AGPL-3.0-or-later
const TH: [RegExp, (...m: string[]) => string][] = [
  [/^must be hotspot or join\b.*$/, () => "ต้องเป็น Hotspot หรือ Join"],
  [/^must be (\d+) to (\d+) bytes(?: \(this is (\d+)\))?$/, (_, a, b, n) => `ต้องยาว ${a} ถึง ${b} ไบต์${n ? ` (ตอนนี้ ${n})` : ""}`],
  [/^cannot contain quotes, backslashes or control characters$/, () => "ห้ามใช้เครื่องหมายคำพูด backslash แท็บ หรือการขึ้นบรรทัดใหม่"],
  [/^cannot contain quotes, backslashes, control or non-ASCII characters$/, () => "ใช้ได้เฉพาะตัวอักษรอังกฤษ ตัวเลข และสัญลักษณ์ ห้ามใช้เครื่องหมายคำพูด backslash แท็บ หรือการขึ้นบรรทัดใหม่"],
  [/^must be empty \(an open network\) or (\d+) to (\d+) characters \(this is (\d+)\)$/, (_, a, b, n) => `ต้องยาว ${a} ถึง ${b} ตัวอักษร (ตอนนี้ ${n}) หรือเว้นว่างถ้าไม่ใช้รหัสผ่าน`],
  [/^must be (\d+) to (\d+)$/, (_, a, b) => `ต้องเป็น ${a} ถึง ${b}`],
  [/^must be on or off$/, () => "ต้องเป็นเปิดหรือปิด"],
  [/^must be a two-letter country code\b.*$/, () => "ต้องเป็นรหัสประเทศสองตัวพิมพ์ใหญ่ (เช่น TH, US, JP) หรือเว้นว่าง"],
  [/^must be ((?:\w+, )+\w+)$/, (_, list) => `ต้องเป็น ${list} อย่างใดอย่างหนึ่ง`],
  [/^is needed to join a network$/, () => "ต้องใส่ก่อน จึงจะเข้าร่วมเครือข่ายได้"],
];

/** The reason in Thai; one that is not known here as it is. */
export function thai(why: string): string {
  for (const [english, say] of TH) {
    const m = english.exec(why);
    if (m) return say(...m);
  }
  return why;
}
