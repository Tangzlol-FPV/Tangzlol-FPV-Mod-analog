# Antigravity review — Phase 5 (ตัวอัด I/Q, `mods/analog/view/iqrec.h`)

Reviewer: Antigravity (Gemini 4 Neon, High) ตามกฎของ Owner; ขับด้วย computer use บนสำเนาที่ทิ้งได้ใน
`C:\Users\thani\tzmod-review\p5r1|p5r2|p5r3\repo` (ตรวจแล้วว่าไม่ถูกแก้ทุกรอบ) ไฟล์ prompt และรายงานดิบอยู่ในโฟลเดอร์ round*

| รอบ | commit | ผล | finding |
|---|---|---|---|
| 1 | `d9e19d8` | **HOLD** | 1 BLOCKER (writer จบทันทีถ้ารันก่อน `on`=1), 2 MAJOR (ปิดไฟล์ก่อนคืนจอ; เขียน stderr จาก loop ภาพ), 6 MINOR, 2 NOTE |
| 2 | `af2370e` | **CONDITIONAL PASS** | 0 BLOCKER/MAJOR; 2 MINOR (memset ถูกรวมเป็น calloc; บรรทัดเริ่มอัดอาจหายจาก radio.log), 1 NOTE |
| 3 | `582c61f` | **PASS** | 0 BLOCKER/MAJOR/MINOR; 1 NOTE (ข้อสังเกตเชิงทฤษฎี 2 ข้อ) |
| 4 | `260f464` | **CONDITIONAL PASS** | ปลายทางการอัด: 1 MAJOR (ไม่มีการ์ด โฟลเดอร์ของการ์ดอาจเป็น tmpfs = อัดลง RAM), 2 MINOR, 1 NOTE |
| 5 | `958c376` | **PASS** | 0 BLOCKER/MAJOR/MINOR; 2 NOTE (การปฏิเสธ tmpfs ใช้กับ `-o` ด้วย; ช่องว่างการทดสอบบนแว่น) |
| 6 | `060b4fd` | **PASS** | ตัวเล่นซ้ำ `test/iqreplay.c`: 0 BLOCKER/MAJOR; 7 MINOR, 4 NOTE; reviewer build และรันเองบนไฟล์ 60 s ได้ hash เท่ากับผู้พัฒนา (`6ababc5f23798054`, แบบ hash เดิม) |

ที่ reviewer ไม่ได้ตรวจ (ทุกรอบ): build ด้วย NDK/clang ของ `view.c`, รันบน Linux, บนแว่นจริง, เล่นไฟล์อัดจริงด้วย `-r`
ผู้พัฒนา: `tg dev build --only=analog` ผ่านบนทั้งสาม commit (NDK r27c, Windows); `iqrec_test` ผ่านบน Windows (w64devkit gcc)
บนแว่นจริง: ดู `../phase5/README.md` (ผู้พัฒนารันเอง reviewer ไม่ได้ตรวจ)

การแก้ MINOR ของรอบ 6 (commit ถัดจาก `060b4fd`: FNV มาตรฐาน, hash ของ chroma/line_noise, exit code, ตรวจ option, แยกเวลา hash) **ยังไม่ได้ส่งตรวจซ้ำ**
