# Antigravity phase 14: หน้าติดตั้งทดสอบแยกสำหรับผู้ร่วมพัฒนา (analog 0.3.6-1.native)

- รอบ 1 บน `5bdf8460`: **PASS** — BLOCKER 0, MAJOR 0, MINOR 8, NOTE 4; ตอบว่าไม่มีอะไรห้าม deploy `built-test-page/`
- ผู้ตรวจเรียกผ่าน `agentapi new-conversation` (conversation `ce8a4092-717d-42d2-b084-1c0724ac6fc9`) ต้องตั้ง
  `ANTIGRAVITY_LS_ADDRESS=127.0.0.1:<httpPort>` และ `ANTIGRAVITY_CSRF_TOKEN` จาก `%USERPROFILE%\.gemini\antigravity\daemon\hub_<port>.json` ตัวล่าสุด
- ยังไม่แก้ (ไม่กระทบหน้าที่ deploy): MINOR 1 (ตัวแปร VITE_TZ_TEST* ค้างใน shell อาจหลุดเข้า build เว็บหลัก), MINOR 3 (X-Robots-Tag),
  MINOR 4 (ข้อความ "กลับไปรุ่นปกติ" อาจขึ้นเป็น downgrade), MINOR 5 (หน้าเกี่ยวกับยังบอกว่าส่งตัวนับผู้ทดสอบ ทั้งที่หน้าทดสอบไม่ส่ง),
  MINOR 6–8 (ตรวจชื่อรุ่น/ชื่อ Worker, การเช็ก push, label ใน comment), MINOR 2 (ของเดิม), NOTE 1–4
- ผลดิบ: prompt และ report ในโฟลเดอร์นี้ (ไม่แก้)
- NOT RUN: ชุดทดสอบ Linux, site.test.ts ฝั่งผู้ตรวจ, บนแว่นจริง, การบิน
