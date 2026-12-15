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
