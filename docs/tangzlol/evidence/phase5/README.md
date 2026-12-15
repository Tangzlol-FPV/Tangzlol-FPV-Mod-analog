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

## บนแว่นจริง — 2026-12-15 (ตัวอัด I/Q, RAM install ของ `12dc245`; source เท่ากับ `582c61f` ที่ Antigravity PASS)

อ่านจากแว่น (CONFIRMED): `/data` 488 MB (ว่าง 454 MB), SD card `/mnt/media_rw/sdcard0` 116 GB (ว่าง 44 GB, เขียนได้),
RAM 460 MB (MemAvailable ราว 75-84 MB ก่อนอัด) นาฬิกาของแว่นหลัง reboot แสดง 2026-12-11 (ไม่ตรงวันจริง)

`radio_20261215_owner_flight.log` = `radio.log` ของการลองของ Owner วันนี้ (19:18-20:03): มีภาพสัญญาณดีราว 80 วินาที
(signal_db -22 ถึง -35, noise 0.0%, synced 100%, gain -7 ถึง -1) ที่เหลือไม่มีสัญญาณ (VTX ปิด) — **ไม่มีช่วงที่สัญญาณแรงแต่ภาพซ่า
ในไฟล์นี้** จึงยังไม่ได้ข้อมูลของอาการที่ระยะ 5-7 ม. (และค่าเฉลี่ยทุก 10 วินาทีหยาบเกินไปสำหรับอาการชั่วครู่)

ลองอัด 2 ครั้ง ไม่มี VTX (อัดได้แต่ noise), 20 MHz, สี่เสา, CP offload:

| ปลายทาง | ผลใน radio.log | หลังอัด |
|---|---|---|
| `/data/tinkerglass/data/analog` | 5.0 s, 9394 frames, 146 MB, 0 frames left out | **service: "the picture hangs" → kill -9 → โหลดวิทยุใหม่ ภาพเริ่มใหม่ ~9 วินาทีหลังอัดจบ** |
| `/mnt/media_rw/sdcard0` | 5.0 s, 9394 frames, 146 MB, 0 frames left out | viewer ทำงานต่อปกติ (มีบรรทัด t=10, t=20 ตามมา) |

สาเหตุของกรณี `/data` (INFERRED ยังไม่พิสูจน์): ไฟล์สถานะที่ viewer ต้องเขียนทุก ≤3 วินาที อยู่บน flash เดียวกัน การเขียน 146 MB
ทำให้การเขียนไฟล์สถานะช้าเกิน 6 วินาที (`STALE_MS` ใน `view/service.c`) service จึงถือว่าค้าง → **ห้ามอัดลง `/data`; ใช้ SD card**
(โค้ดปัจจุบันยังใช้ `/data` เป็นค่าเริ่มต้นเมื่อไม่ระบุโฟลเดอร์ — ต้องแก้และส่งตรวจ)

ไฟล์จาก SD ดึงมาที่ PC ด้วย `adb pull` (23 MB/s) และแยกวิเคราะห์ด้วยสคริปต์: 9394 frames ครบทั้งไฟล์, รูปแบบ IQ8_MRC4 ทั้งหมด,
n = 8176 ทุก frame, เลขลำดับต่อเนื่อง, 76,805,344 samples = 5.000 s, lost 0 — CONFIRMED
ไฟล์จาก `/data` ดึงได้เพียง 18 MB (adb exec-out ค้าง) แล้ว **ถูกลบจากแว่นโดยคำสั่งต่อเนื่องของผมเองก่อนดึงครบ** (ความผิดพลาดของผม:
ใช้ `;` แทน `&&`; เป็นคลิป noise ทดสอบ ไม่มีข้อมูลการบิน) ไฟล์ทั้งสองถูกลบจากแว่นแล้ว ไฟล์ .iqp เก็บนอก repo ที่ `C:\Users\thani\tzmod-iq`

NOT RUN: ความลื่นของภาพขณะอัด (ไม่มีคนดูและไม่มีสัญญาณ), อัดขณะมีสัญญาณจริง, อัดนานกว่า 5 วินาที, เล่นไฟล์ผ่าน `analog_view -r`
(ตัว viewer ทั้งตัวยัง build บน PC ไม่ได้), `dev_push_ram_iqrec.txt` = ผลการลง RAM
