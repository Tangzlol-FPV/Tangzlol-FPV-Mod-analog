# Phase 1 — ภาษาไทยบน PC: หลักฐาน (ผู้พัฒนา, เครื่อง Owner)

- source: commit `079ddcf` บน `tangzlol/main` (แตกจาก tinkerglass `ccec4240`)
- สภาพแวดล้อม: Windows 10 Pro 10.0.19045, Node 24.20.0, pnpm 12.23.0, gcc 16.2.0 (w64devkit 2.12.1), Pillow 13.0.0 (ไม่มี raqm), Python 3.14.2
- **ยังไม่ได้รันบนแว่น และยังไม่ได้รันบน Linux (NOT RUN)**

| ไฟล์ | คืออะไร | ผล |
|---|---|---|
| `thai_tests_windows.txt` | `tsx --test device/lib/ui/test/thai.test.ts` (`draw.c` จริง compile สำหรับ host ผ่าน `thai_driver.c`) | 8 passed, 0 failed |
| `full_suite_windows_tangzlol.txt` | `pnpm test` บนงานของเรา | 882 tests: 444 pass, 72 fail, 366 skipped |
| `full_suite_windows_upstream_ccec424.txt` | `pnpm test` บน upstream `ccec4240` ที่ยังไม่แก้ (git worktree) บนเครื่องเดียวกัน | 874 tests: 436 pass, 72 fail, 366 skipped |
| `failing_upstream.txt`, `failing_tangzlol.txt` | ชื่อ test ที่ fail ของแต่ละฝั่ง | **ชุดเดียวกันทุกชื่อ** (fail เดิมของ upstream บน Windows: header POSIX เช่น `O_CLOEXEC`, `st_mtim`; ต้องใช้ Linux) — งานนี้ไม่เพิ่ม failure ใหม่; tests เพิ่ม 8 = ของเราทั้งหมด ผ่านครบ |
| `thai_text.png` | ข้อความไทยทั้ง 5 ฟอนต์ (body, strong, small, title, mono) | วรรณยุกต์ซ้อนสระ, ป/ฝ/ฟ เลื่อนซ้าย, ฎุ, ญู, น้ำ |
| `thai_pane.png` | หน้าจอ console สองแถบด้วย `tg_ui_pane` จริง โดยใส่ป้ายภาษาไทย | ข้อความที่ยังเป็นอังกฤษ ("Change", "OFF", "2 more", โลโก้) = ข้อความในโค้ดที่จะแปลใน Phase 2 |
| `thai_dialog.png` | `tg_ui_dialog` จริง ข้อความไทยตัดบรรทัดที่ zero-width space | |

`pnpm typecheck` = ผ่าน (รวม `thai.test.ts`)
