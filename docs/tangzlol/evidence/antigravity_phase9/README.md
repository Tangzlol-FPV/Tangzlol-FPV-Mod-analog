# Antigravity phase 9: test build 0.3.4-hold (TZ_HOLD_NOISY_LINES=1)

- เหตุ: บิน 0.3.4 จาก RAM วันที่ 18 ธ.ค. Owner รายงานว่าภาพกะพริบ noise มากกว่า 0.3.3; คลิป DJI_0535 เห็นเป็นแถบ noise ขึ้นเฟรมเดียว
- รอบ 1 บน `46beb6ed`: **PASS** — BLOCKER 0, MAJOR 0, MINOR 2, NOTE 3 (`antigravity_p9r1_report.md`, ไฟล์ดิบ ไม่แก้)
- Antigravity เห็นด้วยว่า upstream `8ba6565` น่าจะเป็นสาเหตุหลัก; `7336da6` ตัดออกได้สำหรับไฟลต์นี้; เสาสายคาดหัวเป็นตัวรอง (ทดสอบต่อด้วย flag `TZ_NO_HEADBAND` ถ้ายังกะพริบ)
- MINOR-1 (README พูดถึง Hold lost lines ไม่ตรง): แก้แล้ว
- MINOR-2 (`maturity: stable`): RAM เท่านั้น แก้ตอนออกรุ่น
- NOT RUN: Linux/TS tests, บนแว่นจริง
