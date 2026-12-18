# Antigravity review — Phase 7 (port ของ upstream analog v0.6.0)

Reviewer: Antigravity ขับด้วย computer use บนสำเนาที่ทิ้งได้ `C:\Users\thani\tzmod-review\p7r1-ag\repo` (detached `bfeccf41`)
โมเดล: เริ่มด้วย Claude Opus 5.5 ใน Antigravity ซึ่งโควตาหมดหลัง 1 นาที; Owner เปลี่ยนเป็น Gemini 4 Neon (Medium) แล้วทำต่อ
ไฟล์ดิบไม่ได้แก้: prompt และรายงาน

| รอบ | commit | ผล | finding |
|---|---|---|---|
| 1 | `bfeccf41` | **CONDITIONAL PASS** | 1 MAJOR, 3 MINOR, 2 NOTE |

แก้ใน commit ถัดจาก `bfeccf41`:
- MAJOR ป้าย "live" ของ Matrix ตรงกับ "live" ของหน้าตั้งค่า (ไทย "มีผลทันที" ความหมายผิดและล้นกรอบ 62 px) → `channels.c` ใช้ "Live" (ไทย "สด")
- MINOR README "Using it" ข้อ 1 ยังบอกว่าครั้งแรกค้นหาทุกช่อง (ข้อความนี้มาจาก upstream เอง) → แก้ให้ตรงกับ 0.6.0
- MINOR "highlights cleanest" ยังไม่มีภาษาไทย → เพิ่ม "เน้นช่อง|ที่สะอาดสุด"
- NOTE เพิ่ม assert `pace_again(..., lock=1, first=1)` ใน `pace_test.c`

ไม่แก้: MINOR race ใน `pace_now` และ slot `LATER_FLIGHT` (มีใน upstream v0.6.0); NOTE `maturity: "stable"` จะตัดสินในขั้น D

Reviewer รัน C test เองบน Windows (w64devkit gcc): 18 ผ่าน, mutation `pace_trim_px`=0 ได้ 16 FAIL ตามคาด; NOT RUN: test POSIX 10 ตัว, `settings_test`, TypeScript, build, Linux, แว่น
ยังไม่ได้ส่งตรวจซ้ำหลังการแก้รอบนี้
