# Antigravity phase 13: analog 0.3.6-1.native (antenna presets, test build for co-developers)

- รอบ 1 บน `8edbd14f`: **CONDITIONAL PASS** — BLOCKER 0, MAJOR 0, MINOR 4, NOTE 10
- รอบ 2 บน `2165b502`: **CONDITIONAL PASS** — MINOR 1 (การครอบ `#ifndef HOOK_RAW_TEST` ที่ทำตาม NOTE 6 ของรอบ 1 ทำให้ build ทดสอบนั้นเสีย; NOTE 6 ของรอบ 1 ผิด), NOTE 1
- รอบ 3 บน `7c5e901f`: **PASS** — ไม่มี finding ใหม่; โค้ด hook เท่ากับ `8edbd14f` ต่างแค่คอมเมนต์
- ไม่แก้โค้ดสำหรับรอบ 1 MINOR 1 (ระดับสัญญาณ/gain ยังคิดจากทั้งสี่ตัวรับ): เขียนไว้ใน README และคู่มือติดตั้ง ให้เทียบโหมดจากภาพ
- รอบ 1 MINOR 4 และ NOTE 1 (ติ๊ก analog ซ้ำกับไฟล์ ZIP, เว็บใส่ 0.3.5 กลับถ้าไม่แนบ ZIP): อยู่ในคู่มือติดตั้ง
- ค้างไว้: MINOR 3 (ป้าย "มากับเว็บนี้" ของ ZIP บนเว็บ, fork เดิม), NOTE 4, 5, 7, 9, 10
- ผลดิบ: prompt และ report ทั้งสามรอบในโฟลเดอร์นี้ (ไม่แก้)
- NOT RUN: ชุดทดสอบ Linux, บนแว่นจริง, การบิน
