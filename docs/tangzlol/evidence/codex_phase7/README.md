# Codex review — Phase 7 (port ของ upstream analog v0.6.0)

Reviewer: Codex (`codex.cmd exec -s read-only`) บนสำเนาที่ทิ้งได้ `C:\Users\thani\tzmod-review\p7r1-codex\repo` (detached `0e3af9de`)
ไฟล์ดิบไม่ได้แก้: prompt, รายงาน (`-o`), log เต็ม

| รอบ | commit | ผล | finding |
|---|---|---|---|
| 1 | `887eb125` (+ แผน `0e3af9de`) | **HOLD** | 3 MAJOR, 6 MINOR, 2 NOTE |

แก้ใน `bfeccf41`:
- MAJOR channels.test.ts: `entry.c`, `test/entry_test.c`, `test/channels.test.ts` เป็นสำเนา upstream รุ่นเก่า (d6fb7fc, a53b9805) ไม่มีการแก้ของ fork → ใช้ของ v0.6.0 ทั้งไฟล์
- MINOR mod.json/README: capability และ README บอกว่า build นี้ไม่ขยับนาฬิกาจอ (`TZ_CLOCK_FOLLOW` = 0); ค่าเริ่มต้น `search_on_open`; ลิงก์ source ของ fork; เครดิต kalabayevaltair และ release v0.6.0
- MINOR ภาษาไทย "Live Spectrum unavailable" สั้นลง
- NOTE แผนเขียน 0.4 ms → 0.6 ms (`PACE_LATER_FIRST`)

ไม่แก้ (มีใน upstream v0.6.0 หรือใน fork เดิม, รอดูผลบิน): ภาพยังเขียนแบบทีละแถวในสัญญาณรบกวน (MAJOR, การออกแบบของ upstream),
race ของ `due`/`h1` ตอนเปลี่ยน format (MAJOR, จากการอ่านโค้ด ยังไม่ยืนยันบนแว่น), slot `LATER_FLIGHT` ใช้ร่วมสอง thread, ตัวนับ restart/latency,
ขนาด bundle เกินคำเตือน 3 MiB (ผู้พัฒนา: 3126 KB หลังแก้)

Codex ไม่ได้รัน test (Windows ไม่ให้สร้างโฟลเดอร์ชั่วคราว) — ทุก test ของ Codex = NOT RUN
