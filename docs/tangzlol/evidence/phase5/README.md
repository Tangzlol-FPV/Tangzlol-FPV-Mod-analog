# Phase 5 — การรับสัญญาณ analog (เริ่ม 2026-12-15)

Owner สั่งเริ่ม 2026-12-15 ("คง RAM เริ่ม Phase 5"). ลำดับความสำคัญจาก Owner: (1) ความหน่วง (2) ภาพซ่าเมื่อโดรนเข้าใกล้แว่น
(VTX 25 mW, ราว 5-7 ม.). ยังไม่ได้แก้โค้ดรับสัญญาณใด ๆ

## สิ่งที่มีอยู่ใน upstream (อ่านจากโค้ด/เอกสาร ไม่ได้วัดเอง)
- `analog_view -r <recording>` เล่นไฟล์อัดซ้ำได้ (ไฟล์ = frame `IQP1` ต่อกัน: header + payload); **ไม่มีตัวอัด** ใน repo
- `radio.log` เขียนทุก 10 วินาทีลง `/data/tinkerglass/data/analog/` (อยู่ใน /data จึงควรรอด reboot — INFERRED)
- upstream อ้าง camera-to-eye ~27 ms (NTSC) และทดสอบบินที่ -22 ถึง -90 dB

## ชุดทดสอบ C ของโค้ดรับสัญญาณบน Windows (2026-12-15, w64devkit gcc, compile ตรงแบบเดียวกับที่ `.test.ts` เรียก)
ชุด `.test.ts` ของ upstream ข้ามทั้งหมดบน Windows ("needs Linux and a C compiler") — ผลข้างล่างเป็นการ compile/รันตรงของผม
ไม่ใช่ผลจาก harness ของ upstream:

| test | ผล |
|---|---|
| sync_test, video_test, fastgain_test, pace_test, picture_test, antenna_test | built, exit 0, "ok" |
| gain_test, despike_test, offset_test, colour_test | built, exit 0 |
| mrc4_test | **build failed** เมื่อ compile ไฟล์เดียว (ต้อง link `view/mrc4.c`; ยังไม่ได้ลองต่อ) |

NOT RUN: ชุดที่เหลือ, ทุกอย่างบน Linux, การเล่นไฟล์อัดจริง (ยังไม่มีไฟล์อัด)

## แผน
1. อ่าน `radio.log` จากแว่นหลัง Owner บินผ่านระยะที่ซ่า (ไม่ต้องแก้โค้ด)
2. เพิ่มตัวอัด I/Q ใน `mods/analog/view` (ไม่แตะ `hook/`, `load.c`) → Antigravity ตรวจ → อัดคลิปจริง
3. เล่นคลิปบน PC ผ่านโค้ดเดิม = ค่าตั้งต้น; แก้ทีละจุดแล้วเทียบ
4. วัดความหน่วงด้วยกล้อง 240 fps เป็นค่าตั้งต้นก่อนแตะ `pace.h`/ตัวถอดสัญญาณ
5. โค้ดจาก Falcon: รอ Owner กำหนด license ก่อนนำเข้า
