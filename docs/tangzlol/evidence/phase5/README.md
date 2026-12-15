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

### เที่ยวบินที่ 2 ของ Owner — 2026-12-15 (นาฬิกาแว่น 18:15-18:17; `radio_20261215_flight2.log`)

**ไม่ได้ไฟล์อัดของเที่ยวบิน** คำขอ 60 วินาทีถูกใช้ไปตอน Owner สลับไป R1 (5658 MHz, ไม่มีสัญญาณ) และจบเมื่อสลับกลับ R8:
ได้ 1.4 s, 2595 frames, 40 MB, 0 left out — เป็นไปตามที่โค้ดออกแบบ แต่ **คำแนะนำของผม ("เปลี่ยนไปช่องอื่นแล้วกลับมา") ผิด**:
การเริ่มภาพครั้งแรกคือช่องอื่น ไฟล์นั้นถูกลบจาก SD แล้ว (ไม่มีข้อมูลการบิน)

จาก radio.log ของเที่ยวบินบน R8 (ราว 105 วินาที, ค่าทุก 10 วินาที): synced 99-100%, noise 0.0-0.1%, signal_db -46 ถึง -75,
gain 11 ถึง 35, gain changes 41-170 ต่อ 10 วินาที, ring lost 0, restarts 0 — ไม่เห็นอาการซ่าในค่าเฉลี่ย 10 วินาที
(อาการสั้น ๆ อาจไม่ปรากฏในค่าเฉลี่ย; ยังไม่ได้ถาม Owner ว่าเห็นซ่าหรือไม่ในเที่ยวนี้) viewer ไม่ถูก service ปิดระหว่างบิน

Owner (REPORTED, 2026-12-15 หลังเที่ยวบินที่ 2): "ภาพซ่าไม่มีเลย หายเลย" — เที่ยวนี้ไม่พบอาการซ่าตอนเข้าใกล้ ตรงกับ radio.log
(noise 0.0-0.1%) **ไม่ใช่ผลของการแก้ของเรา**: fork ยังไม่ได้แก้โค้ดรับสัญญาณเลย (เพิ่มเฉพาะตัวอัด) สาเหตุที่ครั้งก่อนซ่ายัง UNKNOWN
(รุ่นของ upstream ที่ Owner ลองก่อนหน้า, สถานที่, เสา, ช่อง อาจต่างกัน) — อาการยังไม่ถูกทำซ้ำ จึงยังไม่มีข้อมูลให้วิเคราะห์

### หลังแก้ปลายทางการอัด (`260f464` → `958c376`, RAM install, 2026-12-15) — CONFIRMED บนแว่น
`stat -f`: `/mnt/media_rw` = tmpfs, `/mnt/media_rw/sdcard0` = 0x2011bab0 (มีการ์ด), `/data` = 0xef53
คำขอ `3 /mnt/media_rw` → ปฏิเสธ ("is memory, not a card"); `3 /data` → ปฏิเสธ; `3` (ไม่ระบุโฟลเดอร์) → SD card 3.0 s, 5637 frames, 88 MB,
0 left out; ไม่มีบรรทัด hangs/signal 9 ใน service.log; ไฟล์ทดสอบลบจากการ์ดแล้ว NOT RUN: แว่นที่ถอดการ์ดออก, อัดนานกว่า 5 s, อัดสัญญาณจริง

### ไฟล์อัดสัญญาณจริงไฟล์แรก — 2026-12-15 (RAM install ของ `958c376`; `radio_20261215_baseline_clip.log`)
VTX 25 mW (ตาม Owner) ที่ R8 5917 MHz วางนิ่ง, 20 MHz, สี่เสา, CP offload; เริ่มอัดโดยผมสั่งผ่าน adb
radio.log: `60.0 s, 112721 frames, 1761 MB, 0 frames left out`; ระหว่างอัด synced 100%, noise 0.0%, fields/s 59.9-60.0,
signal_db -52 ถึง -54, ring lost 0, pauses 0, restarts 0; viewer ไม่ถูก service ปิด; MemAvailable หลังอัด ~69 MB — CONFIRMED จาก log
(ความลื่นของภาพที่ตาเห็นขณะอัด = ยังไม่ได้ถาม Owner)
บน PC (`C:\Users\thani\tzmod-iq\good_R8_60s.iqp`, นอก repo, 1,846,820,864 bytes, SHA-256 `f4706067252e5b99d779a1481b5297fe1c4c9cbeb57160435b566f015bfd95e4`):
112,721 frames ครบ, IQ8_MRC4 ทั้งหมด, n=8176, เลขลำดับต่อเนื่อง, 921,606,896 samples = 60.000 s, lost 0 — CONFIRMED; สำเนาบนการ์ดลบแล้ว
NOT RUN: เล่นไฟล์ผ่านโค้ดถอดสัญญาณบน PC (ยังไม่มี harness), การวัดความหน่วง

## ตัวเล่นซ้ำบน PC `mods/analog/test/iqreplay.c` — ค่าตั้งต้นจาก `good_R8_60s.iqp` (2026-12-15)
ไม่ใช่ `analog_view`: ขั้น frame → field ของ view.c ถูกเขียนใหม่แบบ thread เดียว บน `iqlp.c`, `offset.c`, `antenna.h`, `video.h`,
`fm_cvbs_demod.c` ของ viewer เอง build: w64devkit gcc `-O3 -DCVBS_OUT_YUV -std=gnu11 -Wall -Wextra` ไม่มี warning (Windows; Linux NOT RUN)

| ค่าตั้ง | fields | clear | noise | on_time | picture hash | งาน CPU (เครื่อง Owner, 1 thread) |
|---|---|---|---|---|---|---|
| ค่าเริ่มต้น (channel_filter 1, click 2, steady 1, flywheel 1) | 3596 | 3596 (100%) | 0.036% | 98.62% | `6ababc5f23798054` | phase 15.8-15.9, offset 1.0, decode 42.6-42.8 ns/sample; 54.8-55.0 s ต่อสัญญาณ 60 s |
| channel_filter 0 | 3596 | 3596 (100%) | 0.046% | 98.60% | `b29d1d2370ae5ede` | phase 4.4, offset 1.0, decode 43.7 ns/sample; 45.3 s |

- รันค่าเริ่มต้น 2 ครั้ง: hash และตัวเลขภาพเท่ากันทุกตัว (deterministic) — CONFIRMED
- ตรงกับแว่นขณะอัด (radio.log: 59.9-60.0 fields/s, synced 100%, noise 0.0%): 3596 fields / 60 s = 59.93 — สอดคล้อง
- field ที่ 200 เขียนเป็นภาพ (`-d 200`) แล้วเปิดดู: เป็นภาพกล้องจริงพร้อม OSD อ่านได้ (NTSC 640x240) — CONFIRMED ด้วยตา; ไฟล์ภาพเก็บนอก repo
  (เป็นภาพในห้องของ Owner)
- เวลาเป็นของ PC เครื่องนี้ ไม่ใช่ของแว่น และไม่ใช่ความหน่วง; ใช้เทียบสัดส่วนเท่านั้น: ตัวถอด (decode) ~72%, ตัวกรองช่อง+phase ~27%, offset ~2%
- NOT RUN: เทียบ hash กับ `analog_view -r` ของ upstream (build บน Windows ไม่ได้), รูปแบบ IQ8X4/PH8X2, ไฟล์สัญญาณอ่อน

### ค่าตั้งต้นชุดที่ใช้ต่อจากนี้ (หลังแก้ MINOR ของ Antigravity รอบ 6; hash เปลี่ยนเพราะเปลี่ยนวิธี hash ไม่ใช่เพราะภาพเปลี่ยน)
รอบ 6 (PASS บน `060b4fd`): reviewer build และรันเองได้ตัวเลขและ hash เดิมตรงกับตารางข้างบนทั้งสองแถว
หลังแก้ (FNV-1a มาตรฐาน; luma, chroma, line_noise แยกกัน; เวลา hash ไม่นับเป็นงานของ decode) — ผู้พัฒนารัน, **ยังไม่ได้ตรวจซ้ำ**:

| ค่าตั้ง | fields / clear | noise | on_time | luma | chroma | line_noise | สีล็อก | ns/sample (phase / offset / decode) |
|---|---|---|---|---|---|---|---|---|
| ค่าเริ่มต้น (รัน 2 ครั้ง เท่ากัน) | 3596 / 3596 | 0.036% | 98.62% | `506b6e98badb56ae` | `c801790b023bcb75` | `1baf0a47e315f67f` | 3596 | 15.4-15.8 / 1.0 / 40.8-41.6 |
| channel_filter 0 | 3596 / 3596 | 0.046% | 98.60% | `fca098be5d14c7e8` | `80baef5bb48d0c6a` | `335bc51583242007` | 3595 | 4.3 / 1.0 / 41.8 |

ตัวเลขภาพ (fields, clear, noise, on_time) เท่ากับก่อนแก้ทุกตัว option ผิด (`-c 99`, `-n abc`, `-quiet`, `-d` ไม่มี `-o`) → exit 2; ไฟล์ถูกตัดกลาง frame → exit 1
ข้อจำกัดที่ reviewer ชี้และยังอยู่: ทำตาม `analog_view -r` ไม่ใช่ viewer สด (offset วัดตั้งแต่ field แรก, ไม่เรียนใหม่ตอน gain เปลี่ยน) จึงใจดีกว่าแว่น
กับสัญญาณอ่อน; มองไม่เห็นจังหวะเวลาภายใน field (ความหน่วง); PC เป็น scalar x86 ส่วนแว่นเป็น NEON — ผลบนแว่นอาจต่างระดับ bit; มีคลิปเดียว (NTSC, สัญญาณดี, นิ่ง)
