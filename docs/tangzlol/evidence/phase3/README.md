# Phase 3 — เตรียมลองบนแว่น

Owner อนุมัติ Phase 3 และการดาวน์โหลดเครื่องมือเมื่อ 2026-12-15

เครื่องมือ (ดาวน์โหลดจาก dl.google.com, แตกไว้ที่ `%LOCALAPPDATA%\Android\Sdk`):
- `android-ndk-r27c-windows.zip` 781511249 bytes, sha1 `ac5f7762764b1f15341094e148ad4f847d050c38` → `ndk\27.2.12479018`
- `platform-tools-latest-windows.zip` 8188601 bytes, sha1 `7fea85bc18d0480bc81d3603952d666f49496e5a` → adb 37.0.3

ผล:
- `tg doctor`: node, dependencies, adb, ndk, gh = ok; goggles = ไม่มีอุปกรณ์ ADB (ยังไม่ได้ต่อแว่น)
- `tg dev build` บน `622bb82`: สำเร็จ (93 objects, 13 modules) — `ndk_build_windows.txt`; ชุด zip มี atlas 5 ไฟล์และ
  `OFL-NotoSansThai.txt`; เป็นครั้งแรกที่โค้ดฝั่งแว่นของ Phase 2 (`#include "tgc.h"`, `tgc_cfg_get`) ถูก compile

NOT RUN: ทุกอย่างบนแว่น (ยังไม่ได้ต่อ, ยังไม่ทราบ firmware, ยังไม่ได้ตั้งไดรเวอร์ WinUSB), ชุดทดสอบ Linux

## บนแว่นจริง — 2026-12-15 (ติดตั้งแบบ RAM)

แว่น DJI Goggles 3 ของ Owner, ต่อ USB กับเครื่อง Windows นี้; Owner ตั้ง WinUSB ให้ Interface 4 ด้วย Zadig เอง

- `tg adb` (ไม่ใช้ `--scan`): firmware **01.00.1600 (supported)**, เปิด ADB ด้วย cmd_id 0x64 — CONFIRMED
- ก่อนติดตั้ง `tg status`: "tinkerglass is not installed"
- `tg dev push --confirm=5b9e462f…` (แผนที่ preview ไว้: core + 8 mods ของ tree นี้) บน `8b551d4`
  (source เท่ากับ `622bb82` ที่ Antigravity ผ่าน; ต่างเฉพาะเอกสาร): "running from RAM and healthy",
  7/7 modules — `dev_push_ram.txt`
- หลังติดตั้ง: `status_after_push.txt` — session healthy, boot start **off**, `/vendor` **read-only**,
  "temporary install: a restart brings back what is on /vendor"; `core.display language=Thai`
- console ภาษาไทยบนแว่น (ภาพจากแว่นด้วย `tg ui --snap`): `console_home_goggles.png`,
  `console_analog_goggles.png`, `console_system_goggles.png` — ตัวอักษรไทย/สระ/วรรณยุกต์ขึ้นครบในภาพที่จับ,
  ชื่อ "TinkerGlass / mod Tangzlol_FPV thai" ขึ้นที่ rail — CONFIRMED จากภาพจับหน้าจอ

NOT RUN: Owner ยังไม่ได้ดูด้วยตาในแว่น (ความอ่านง่ายบน OLED), การรับภาพ analog จริง, การติดตั้งถาวร (ยังไม่ได้รับอนุมัติ),
ชุดทดสอบ Linux

### ผลที่ Owner รายงาน — 2026-12-15

Owner ลองในแว่นแล้วตอบว่า "ใช้ได้ทั้งคู่" ต่อคำถาม "ภาษาไทยในแว่นอ่านได้ชัด และ analog รับภาพได้หรือไม่" — REPORTED
(คำบอกของ Owner; ไม่มีภาพ/ล็อกของการรับ analog เก็บไว้ เพราะตอนตรวจแว่นไม่ได้ต่อ USB แล้ว, `radio.log` ไม่ได้เก็บ)

ยังไม่ได้ทำ: ติดตั้งถาวร (ต้องขอ Owner แยก), ตรวจคำแปลทีละคำ, วัดความหน่วง, เก็บ `radio.log` ของอาการซ่าระยะ 5-7 ม.
