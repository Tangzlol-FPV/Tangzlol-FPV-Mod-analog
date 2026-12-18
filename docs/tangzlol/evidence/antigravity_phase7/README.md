# Antigravity review — Phase 7 (port ของ upstream analog v0.6.0)

Reviewer: Antigravity ขับด้วย computer use บนสำเนาที่ทิ้งได้ `C:\Users\thani\tzmod-review\p7r1-ag\repo` (detached `bfeccf41`)
โมเดล: เริ่มด้วย Claude Opus 5.5 ใน Antigravity ซึ่งโควตาหมดหลัง 1 นาที; Owner เปลี่ยนเป็น Gemini 4 Neon (Medium) แล้วทำต่อ
ไฟล์ดิบไม่ได้แก้: prompt และรายงาน

| รอบ | commit | ผล | finding |
|---|---|---|---|
| 1 | `bfeccf41` | **CONDITIONAL PASS** | 1 MAJOR, 3 MINOR, 2 NOTE |
| 2 | `513e6763` | **CONDITIONAL PASS** | ผู้ตรวจคนเดียว (Owner ยกเลิก Codex รอบ 2); 1 MAJOR (deferred), 3 MINOR, 2 NOTE |
| 3 | `34873d49` | **PASS** | 0 BLOCKER/MAJOR; MINOR/NOTE ที่ค้างจากรอบก่อนเท่านั้น (deferred) |

แก้ใน commit ถัดจาก `bfeccf41`:
- MAJOR ป้าย "live" ของ Matrix ตรงกับ "live" ของหน้าตั้งค่า (ไทย "มีผลทันที" ความหมายผิดและล้นกรอบ 62 px) → `channels.c` ใช้ "Live" (ไทย "สด")
- MINOR README "Using it" ข้อ 1 ยังบอกว่าครั้งแรกค้นหาทุกช่อง (ข้อความนี้มาจาก upstream เอง) → แก้ให้ตรงกับ 0.6.0
- MINOR "highlights cleanest" ยังไม่มีภาษาไทย → เพิ่ม "เน้นช่อง|ที่สะอาดสุด"
- NOTE เพิ่ม assert `pace_again(..., lock=1, first=1)` ใน `pace_test.c`

ไม่แก้: MINOR race ใน `pace_now` และ slot `LATER_FLIGHT` (มีใน upstream v0.6.0); NOTE `maturity: "stable"` จะตัดสินในขั้น D

Reviewer รัน C test เองบน Windows (w64devkit gcc): 18 ผ่าน, mutation `pace_trim_px`=0 ได้ 16 FAIL ตามคาด; NOT RUN: test POSIX 10 ตัว, `settings_test`, TypeScript, build, Linux, แว่น
## รอบ 2

Codex รอบ 2 ติด usage limit ก่อนเขียนรายงาน แล้ว Owner สั่งให้ Antigravity ตรวจที่เดียว จึงไม่มีรายงาน Codex รอบ 2
Antigravity รอบ 2: โควตา Gemini หมดหลัง 53 s แล้วกด Retry หลังรีเซ็ต (โมเดล Gemini 4 Neon Medium)

แก้ใน commit ถัดจาก `513e6763`:
- MAJOR (Codex MAJOR-3, มีใน upstream v0.6.0): `pace_now` ไม่ตั้งจอเมื่อ timing เป็น 0 และไม่บันทึกการตั้งจอเป็น `set` ถ้ากล้องเปลี่ยนระบบ
  (PAL/NTSC) หรือสัญญาณหายครบ 3 s ระหว่างตั้ง (`G.gen`) — ตามวิธีที่ reviewer เสนอ
- MINOR (Codex MINOR-1 ที่แก้ผิดตัวในรอบแรก): ไทยของ "Sweep error" เป็น "ผิดพลาด" ให้ไม่ทับ "BACK เพื่อหยุด"

ไม่แก้: race ของ slot `LATER_FLIGHT`, ตัวนับ restart/latency (upstream); `maturity: "stable"` (ขั้น D); ขนาด bundle
## รอบ 3

ตรวจการแก้ `pace_now` และคำไทย "ผิดพลาด": ปิดทั้งสองช่อง (A: timing 0 ไปถึง `screen_stop`; B: `pace_set` เก็บ timing เก่า/0),
ไม่เปลี่ยนพฤติกรรมตอนบินปกติ (`lock` 0 และ 1), ไม่มีปัญหาใหม่ Reviewer รัน C test 18 ตัวผ่าน
ค้าง (deferred): ภาษาอังกฤษ "Sweep error" ทับ "BACK to stop" (upstream), slot `LATER_FLIGHT`, ตัวนับ restart/latency, `maturity`, ขนาด bundle
