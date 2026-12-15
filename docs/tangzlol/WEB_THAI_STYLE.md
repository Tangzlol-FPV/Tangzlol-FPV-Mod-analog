# Thai wording for the fork's web app (host/web) — rules for whoever translates

Readers: Thai FPV pilots, not programmers. Plain, short, everyday Thai. Second person is "คุณ". No polite particles (ครับ/ค่ะ).

## What to translate
Every text a person can see or hear from a screen reader: element text, `title=`, `aria-label=`, `placeholder=`, `alt=`,
button labels, headings, notes, error and status messages built in `.ts` files that end up on screen (thrown `Error` messages that the
UI shows, strings returned for display, progress labels).

## What must NOT change
- Code logic, identifiers, imports, CSS classes, `data-testid`, route paths, URLs, object keys, enum values, anything compared with `===`,
  anything written to or read from the goggles, storage keys, log lines written with `this.log(...)`/`console.*` (logs stay English).
- Text inside `<code>`, `<pre>`, shell commands, file paths, version strings.
- `{expressions}`, `${placeholders}`, HTML tags and their order of meaning. Thai has no plural: `{n === 1 ? "mod" : "mods"}` becomes just the Thai noun.
- Do not add, remove or reorder features. Do not reformat lines you do not translate. Keep each file's indentation and line endings.
- Never touch: `host/web/src/routes/+layout.svelte`, `routes/+page.svelte`, `lib/site.ts`, `lib/components/Connect.svelte`, `app.css`,
  `app.html` (already done), and anything outside `host/web/`.
- Do not run `git commit`, `git add`, `tg web`, or any build that writes `host/web/build`. Do not touch the goggles or adb.

## Words that stay in English
mod, firmware, USB, USB-C, ADB, WebUSB, SD, Wi-Fi, PC, GitHub, Discord, Chrome, Edge, Windows, Linux, macOS, Android, DJI, DJI Goggles 3,
tinkerglass, TinkerGlass, natartos, Zadig, WinUSB, log (as "log"), OSD, HUD, analog, marketplace → "คลัง mod", product and mod names
(PC Display, Analog FPV, Screen Cast, OSD Fonts, Aircraft List, Background, Network, Sounds), file names, key names.

## Glossary (use exactly these)
| English | Thai |
|---|---|
| goggles | แว่น |
| Connect / Disconnect / Reconnect | เชื่อมต่อ / ตัดการเชื่อมต่อ / เชื่อมต่อใหม่ |
| Install / Uninstall / Remove | ติดตั้ง / ถอนการติดตั้ง / ลบออก |
| Try (temporary run until the goggles restart) | ลอง |
| Temporary install | ติดตั้งชั่วคราว |
| Install to keep it | ติดตั้งถาวร |
| End try | เลิกลอง |
| Start at power-on / boot start | เริ่มเองตอนเปิดแว่น |
| Restart (the mods) / Stop / Start | เริ่มใหม่ / หยุด / เริ่ม |
| restart of the goggles / power off | ปิดแล้วเปิดแว่นใหม่ / ปิดแว่น |
| Mods are running | mod กำลังทำงาน |
| Update available / Review update / Update | มีรุ่นใหม่ / ดูรายละเอียดรุ่นใหม่ / อัปเดต |
| Settings | การตั้งค่า |
| Logs | Log |
| More | เพิ่มเติม |
| Developer mode | โหมดนักพัฒนา |
| Preview (of what an install will do) | ดูก่อนติดตั้ง |
| Confirm / Cancel / Back / Close / Dismiss | ยืนยัน / ยกเลิก / กลับ / ปิด / ปิดข้อความ |
| Save / Auto-saves | บันทึก / บันทึกอัตโนมัติ |
| free (storage) / charging | ว่าง / กำลังชาร์จ |
| Search / Sort by / Filter | ค้นหา / เรียงตาม / กรอง |
| Version / latest | รุ่น / ล่าสุด |
| trusted / untrusted / attestation | เชื่อถือได้ / ยังไม่ได้รับการยืนยัน / การรับรอง (attestation) |
| Alpha / Beta / experimental | Alpha / Beta / ทดลอง |
| by <author> | โดย <author> |
| warranty / at your own risk | ประกัน / รับความเสี่ยงเอง |
| crash / hang | ล่ม / ค้าง |
| Why? | ทำไม? |

For a word not listed, look in `device/lib/ui/lang/th.txt` (the goggles' own Thai) and use the same word; otherwise choose the plainest Thai.
Write Thai without spaces inside a phrase, one space between a Thai word and an English word or number.
