# CLAUDE.md — Tangzlol-FPV Mod analog (TANGZLOL R&D LABS)

Claude Code = Lead Developer · Owner: Tangzlol_FPV (เขียนไทย — ตอบเป็นภาษาไทย ศัพท์เทคนิคเป็นอังกฤษได้)
ที่มา: fork ของ [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) @ `ccec4240` (AGPL-3.0-or-later) ตาม Owner directive 2026-12-15 (`K:\Dropbox\tangzlol_FPV\Falcon Project\docs\OWNER_DIRECTIVE_THAI_GOGGLES.md`)
กฎของ upstream สำหรับ agent อยู่ใน `AGENTS.md` และ**ยังต้องทำตามทุกข้อ** (ห้ามเขียน `/system`, ห้ามรัน self-test ของ DJI, ห้ามนำไฟล์จาก firmware dump เข้า repo)

## เป้าหมาย
1. ภาษาไทยบนแว่น (หน้าจอที่ tinkerglass วาดเอง: console, Mods, รายการช่อง/quick bar ของ analog) — เมนูของ DJI อยู่นอกขอบเขต
2. หลังจากนั้น: web ติดตั้งภาษาไทยบน `tangzlol-fpv.com` (ต้องคงลิงก์ซอร์สตาม AGPL §13 และ attribution "toolya — https://toolya.dev" + NOTICE ในส่วน about/footer ตาม NOTICE section 7(b))

## Phase (แต่ละ phase ต้องได้รับอนุมัติ)
| Phase | สถานะ |
|---|---|
| 1 ไทยบน PC (ฟอนต์ + shaping + wrap ใน `device/lib/ui`) | ทำแล้ว; Antigravity รอบ 2 **PASS** บน `d4b3048` (รอบ 1 CONDITIONAL PASS บน `079ddcf`); Linux/แว่น = NOT RUN |
| 2 ระบบแปล + คำแปล core + analog | ทำแล้ว: `draw.c` แปลตอนวาดจาก `device/lib/ui/lang/th.txt` (แก้คำแปลที่ไฟล์นี้แล้วรัน `gen_lang.py`); โปรแกรมยังเขียนอังกฤษ ไม่แก้ `settings.c`/`channels.c`/`quickbar.c`; ภาษาเลือกที่ `core.display` → Language; แถบซ้ายแสดง "TinkerGlass / mod Tangzlol_FPV thai" (ถ้อยคำ Owner); Antigravity: R1 CONDITIONAL PASS (`e40b530`) → R2 CONDITIONAL PASS (`9d104e4`) → R3 **PASS** บน **`622bb82`**; Windows: UI 22/22, ชุดเต็ม fail 72 ข้อเดิมของ upstream; Linux/แว่น = NOT RUN |
| 3 ลองบนแว่น (RAM-only `tg dev push` ก่อน) — ต้องมี NDK/adb/Zadig + firmware 01.00.1600 | Owner อนุมัติ 2026-12-15; adb + NDK r27c ติดตั้งแล้ว, `tg dev build` ผ่านบน `622bb82` (`docs/tangzlol/evidence/phase3/`); บนแว่น 2026-12-15: firmware 01.00.1600 ยืนยัน, `tg dev push` ลง RAM healthy, console ไทยขึ้น (ภาพจับหน้าจอใน evidence); Owner รายงาน "ใช้ได้ทั้งคู่" (ไทยอ่านชัด + analog รับภาพ) = REPORTED; ติดตั้งถาวรยังไม่ได้ทำ; ติดตั้งถาวรลง `/vendor` ต้องขอแยก |
| 4 web ติดตั้งไทยบน `tangzlol-fpv.com` | ยังไม่เริ่ม; ต้องได้ข้อมูล hosting/DNS/สิทธิ์ |
| 5 ปรับการรับสัญญาณ analog โดยนำงาน DSP ของ Project Falcon มาร่วม (Owner สั่ง 2026-12-15: ทำต่อเมื่อจบ Phase 3) | เริ่ม 2026-12-15 (Owner: "คง RAM เริ่ม Phase 5"); ตัวอัด I/Q `mods/analog/view/iqrec.h` + แก้ `analog_view -r`: Antigravity R1 HOLD (`d9e19d8`) → R2 CONDITIONAL PASS (`af2370e`) → R3 PASS (`582c61f`) → R4 CONDITIONAL PASS (`260f464`) → R5 **PASS** บน **`958c376`** → R6 **PASS** บน `060b4fd` (ตัวเล่นซ้ำ PC `mods/analog/test/iqreplay.c`; การแก้ MINOR หลังจากนั้นยังไม่ตรวจซ้ำ) (`docs/tangzlol/evidence/antigravity_phase5/`); ไฟล์อัดสัญญาณจริง `C:\Users\thani\tzmod-iq\good_R8_60s.iqp` (นอก repo) + ค่าตั้งต้นใน `docs/tangzlol/evidence/phase5/README.md`; บนแว่น (RAM): อัดลง SD card `/mnt/media_rw/sdcard0` ได้ครบ (3-5 s, ไม่มีสัญญาณ), **ห้ามอัดลง `/data`** (service ปิด viewer; โค้ดปฏิเสธแล้ว); Owner 2026-12-15: เที่ยวบินบน fork ไม่พบอาการซ่าระยะใกล้ (ไม่ใช่ผลการแก้ของเรา สาเหตุเดิม UNKNOWN); แผน: `docs/tangzlol/evidence/phase5/README.md`; **Owner 2026-12-15: เน้นความหน่วง (latency) เป็นอันดับแรก** — upstream วัดไว้ camera→ตา ~27 ms (NTSC, ถ่าย 240 fps; ช้ากว่า Skyzone 04X Pro ~6 ms; `mods/analog/README.md`), เราเองยังไม่ได้วัด; ต้องวัดเป็นค่าตั้งต้นก่อนแก้ และห้ามแลกความหน่วงกับ filter ที่หนักขึ้น; **ปัญหาที่ Owner พบเองกับโค้ด upstream (2026-12-15): บินเข้าใกล้แว่นแล้วภาพซ่า** — สมมติฐาน (ยังไม่ยืนยัน): สัญญาณแรงเกินที่ภาครับ, external amplifier เปิดค้างตลอด (`mods/analog/README.md` หัวข้อ Gain), ต้องดู `radio.log` ตอนเกิดอาการก่อนแก้; ความหน่วง Owner ยืนยันว่าตรงกับที่ upstream แจ้ง; เริ่มที่ `mods/analog/view` (demod/MRC/gain/picture) ไม่แตะ `hook/` และ `load.c` โดยไม่ขอ; ต้องให้ Owner กำหนด license ของโค้ด Falcon ที่จะนำเข้า (ที่นี่ต้องเป็น AGPL-3.0-or-later); repo Falcon และ baseline ของมันไม่ถูกแก้ |

## Git
- branch งาน: `tangzlol/main`; `main` = upstream; remote `upstream` = GitHub ของ tinkerglass (**push ปิดไว้: `DISABLED`**) — ห้าม push ไป upstream
- ตามรุ่นต้นทาง: `git fetch upstream` แล้ว **merge** (ไม่ rebase); atlas `.tgf` ขัดกัน → เอาของ upstream แล้วรัน `gen_font.py` ใหม่ (Latin คงเดิม เติมไทย)
- ห้ามแก้ history, ห้ามลบ/ย้าย tag; ยังไม่มี remote ของเรา — push/สร้าง remote/deploy ต้องได้รับอนุญาต
- ท้าย commit ใส่ `Co-Authored-By: ...` ตามระบบ; identity ระดับ repo (Tangzlol_FPV)

## เครื่องมือ (อนุมัติ 2026-12-15)
- gcc: `C:\Users\thani\tools\w64devkit\bin` (w64devkit 2.12.1, มี `cc`) · Pillow: venv `C:\Users\thani\.venvs\tzmod` · pnpm 12.23.0: `C:\Users\thani\AppData\Roaming\npm` · Node 24.20
```bash
export PATH=/c/Users/thani/tools/w64devkit/bin:/c/Users/thani/AppData/Roaming/npm:$PATH
pnpm install --frozen-lockfile
node_modules/.bin/tsx --test --test-force-exit --import=./host/leftovers.ts device/lib/ui/test/thai.test.ts device/lib/ui/test/lang.test.ts   # needs cc on PATH
pnpm test        # ทั้งชุด: บน Windows มี failure เดิมของ upstream 72 tests (ต้องใช้ Linux) — เทียบกับ upstream เสมอ
pnpm typecheck
/c/Users/thani/.venvs/tzmod/Scripts/python.exe device/lib/ui/font/gen_font.py   # สร้าง atlas (Latin คงเดิม)
/c/Users/thani/.venvs/tzmod/Scripts/python.exe device/lib/ui/lang/gen_lang.py   # th.txt → lang_th.h (--check ตรวจว่าตรงกัน)
```

## หลักฐานและการ review
- ทุกผลต้องมีหลักฐาน; ไม่ได้รัน = NOT RUN; Linux/แว่น = NOT RUN จนกว่าจะรันจริง
- **ผู้ตรวจ = Antigravity** (Owner เปลี่ยนกฎ 2026-12-15 แทน Codex ซึ่งโควตาหมด): ตรวจ commit ที่จะปล่อยบนสำเนาที่ทิ้งได้ (`C:\Users\thani\tzmod-review\roundN\repo`) โดยเริ่มผ่าน `%USERPROFILE%\.gemini\antigravity\bin\agentapi.bat new-conversation` (ต้องเปิดแอป Antigravity อยู่) หรือให้ Owner วาง prompt ในแอป; ให้เขียนรายงานลงไฟล์ในโฟลเดอร์ review เท่านั้น ห้ามแก้ repo; แก้จนอยู่ใน**ระดับที่ยอมรับได้** = ไม่มี BLOCKER/MAJOR ค้าง และอธิบายความเสี่ยงที่เหลือ; เก็บผลดิบใน `docs/tangzlol/evidence/`
- ห้ามรีวิวเองแล้วเรียกว่าเป็นผลของ Antigravity ห้ามแต่งผล; ถ้า Antigravity ใช้ไม่ได้ให้รายงานสาเหตุจริง
- ห้ามสื่อว่า DJI หรือทีม tinkerglass รับรองงานนี้; คงเครดิต tinkerglass/toolya/natartos/ผู้พัฒนา analog และ NOTICE เดิม
