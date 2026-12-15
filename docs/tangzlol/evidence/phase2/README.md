# Phase 2 — ระบบแปล + คำแปลไทยของ console และ Analog FPV: หลักฐาน (ผู้พัฒนา, เครื่อง Owner)

- สภาพแวดล้อม: Windows 10, Node 24.20.0, gcc 16.2.0 (w64devkit), Pillow 13.0.0 — **Linux และบนแว่น = NOT RUN**
- วิธีทำ: โปรแกรมยังเขียนอังกฤษเหมือน upstream (`settings.c`, `channels.c`, `quickbar.c` ไม่ถูกแก้); `draw.c` แปลตอนวาดจาก `device/lib/ui/lang/th.txt` (199 รายการ) → `lang_th.h`; ค่าที่บันทึก (เช่นตัวเลือก enum) ยังเป็นค่าเดิม
- ภาษา: `core.display` → Language (Thai/English, ค่าเริ่มต้น Thai); host build ใช้อังกฤษ เว้นแต่ `TG_UI_LANG=th`

| ไฟล์ | คืออะไร | ผล |
|---|---|---|
| `ui_tests_windows.txt` | `lang.test.ts` + `thai.test.ts` (มี `cc` บน PATH) | 21 passed, 0 failed, 0 skipped |
| `full_suite_windows.txt` | `pnpm test` ทั้ง repo | 895 tests: 457 pass, 72 fail, 366 skipped |
| `failing_tangzlol.txt` | ชื่อ test ที่ fail | ชุดเดียวกับ upstream `ccec424` ทุกชื่อ (`../phase1/failing_upstream.txt`) |
| `th_mod_page.png`, `en_mod_page.png` | หน้า Analog FPV ของ console จากข้อความอังกฤษชุดเดียวกัน: ไทย / อังกฤษ | |
| `th_channels.png` | รายการช่องอนาล็อก (ข้อความตามที่ `channels.c` สร้าง) | |
| `th_dialog.png` | dialog "Stop tinkerglass?" ตัดบรรทัดตามจุดที่กำหนดใน `th.txt` | |

`pnpm typecheck` = ผ่าน · `gen_lang.py --check` = ตรงกัน

ข้อจำกัด:
- ภาพมาจาก `thai_driver.c` (วาดด้วย `tg_ui_pane`/`tg_ui_dialog` จริง แต่ป้อนข้อความเลียนแบบที่โปรแกรมสร้าง) เพราะ `settings.c`/`ui.c` build ได้เฉพาะ Linux — console จริงทั้งตัว = NOT RUN
- ไม่แปลโดยตั้งใจ: บรรทัด log/alert และรายละเอียดของ log, ค่าที่ผู้ใช้ตั้งเอง (เช่นชื่อเครือข่าย)
- ยังเป็นอังกฤษ: ข้อความของ mod อื่น (network, screencast, sounds ฯลฯ), ข้อความ log, `help` (แสดงเฉพาะ web), โลโก้ "tinkerglass", ชิป LIVE/ERR/WRN/INF/OK, เมนูและ HUD ที่วาดโดย UI ของ DJI/core.display
- คำแปลยังไม่ได้ให้ Owner ตรวจถ้อยคำ

ผลข้างบนเป็นของ commit หลังแก้ตาม Antigravity Phase 2 รอบ 1 (ดู `../antigravity_phase2/README.md`)
