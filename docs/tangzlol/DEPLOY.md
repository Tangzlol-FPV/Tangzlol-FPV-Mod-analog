# ขึ้นเว็บ TinkerGlass Mod Tangzlol_FPV (ขึ้นแล้ว 2026-12-15 — ทุก push และทุก deploy ต้องได้รับอนุญาตจาก Owner)

ปลายทาง: `https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/`

## สิ่งที่ตรวจแล้ว (2026-12-15, อ่านอย่างเดียว)
- `tangzlol-fpv.com` ใช้ nameserver ของ Cloudflare; เว็บหลักส่ง `Permissions-Policy: ... usb=()` และตัด `/` ท้าย path (308)
- โดเมนอยู่ในบัญชี Cloudflare อีกบัญชีของ Owner (ดูผ่าน Chrome ของ Owner, อ่านอย่างเดียว): เว็บหลักคือ Worker `tangzlol-fpv`
  ผูก custom domain `tangzlol-fpv.com` และ `www.tangzlol-fpv.com`; มี Worker อื่นอีก 2 ตัว (`tangzlol-fpv-sim`, `molyn-go`)
  — header `usb=()` จึงน่าจะมาจาก Worker ของเว็บหลักเอง (INFERRED; ยังไม่ได้ดู Transform Rules ของโดเมน)
- บัญชี Cloudflare ที่ connector ของ Claude เข้าถึงได้เป็นอีกบัญชี (มีแค่ `pea-banbueng-dashboard`) ใช้ deploy งานนี้ไม่ได้
- remote `origin` = repo สาธารณะของเรา (`upstream` push = DISABLED); `wrangler` อยู่ที่ `C:\Users\thani\tools\wrangler` (นอก repo)

## ลำดับ
1. **เปิด source (AGPL-3.0-or-later ข้อ 13)**: สร้าง repo สาธารณะ แล้ว push เฉพาะ branch `tangzlol/main`
   - อย่า push tag `v*` และ branch `main`: workflow ของต้นฉบับ (`release.yml`, `site.yml`, `ci.yml`) จะทำงานเอง — ปิด Actions ใน repo ใหม่ไว้ก่อน
   - commit ของเราใช้ `Tangzlol_FPV <tangzlol-fpv@users.noreply.local>`; เอกสารใน `docs/tangzlol/` และ `CLAUDE.md` มี path ของเครื่อง (`C:\Users\...`) — ไม่มี secret
2. **Build ทั้งสองภาษาจาก commit ที่ push แล้ว** (working tree สะอาด, Git Bash, ที่ root ของ repo):
   `VITE_TZ_REPO=<URL ของ repo> sh host/web/build-tangzlol.sh`
   (ใส่ `VITE_TZ_FEEDBACK=<URL>` ถ้ามีช่องทางรับปัญหา) — สคริปต์ build ฉบับไทยที่ `/TinkerGlassModTangzlolFPV`
   และฉบับอังกฤษที่ `/TinkerGlassModTangzlolFPV/en` (ข้อความอังกฤษมาจาก `host/web/lang/en.json`) ด้วย bundle ของ mod ชุดเดียวกัน
   แล้วจัดโฟลเดอร์ `host/web/deploy/` ใหม่ทั้งหมด (`_headers`, `_redirects` อยู่ที่ root ของ `deploy/`) — สคริปต์ไม่ deploy
3. **Deploy** ในโฟลเดอร์ `host/web` ด้วยบัญชี Cloudflare ที่มีโดเมน: `wrangler deploy --config wrangler.tangzlol.jsonc`
   - route 2 รายการ (`/TinkerGlassModTangzlolFPV` และ `/TinkerGlassModTangzlolFPV/*`) ทำให้ Worker นี้ตอบแทนเว็บหลักเฉพาะ path นี้
   - แก้ข้อความไทยในซอร์สแล้วต้องแก้บรรทัดเดียวกันใน `lang/en.json` ด้วย ไม่เช่นนั้น build ฉบับอังกฤษและ test `lang-overlay` จะไม่ผ่าน
4. **ตรวจหลัง deploy**
   - `curl -sI https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/app/` ต้องได้ 200 และ `Permissions-Policy: usb=(self)` **ค่าเดียว**
     ถ้ายังเห็น `usb=()` แปลว่ามี rule ระดับโดเมนเขียนทับ → ต้องยกเว้น path นี้ใน rule นั้น (Owner)
   - `/TinkerGlassModTangzlolFPV` (ไม่มี `/` ท้าย) ต้องไปถึงหน้าแรกได้ และ `/mod/local/analog` ต้องเปิดได้
   - เชื่อมต่อแว่นจากโดเมนจริง (Chrome จะถามสิทธิ์ USB ใหม่ เพราะเป็น origin ใหม่) แล้วดูว่าไม่มีคำขอออกนอก origin
   - หน้า "เกี่ยวกับ" ต้องลิงก์ไป source ที่ commit เดียวกับที่ deploy
   - ฉบับอังกฤษ: `/TinkerGlassModTangzlolFPV/en/`, `/en/app/`, `/en/mod/local/analog` = 200; ปุ่ม English/ไทย ในเมนูบนสลับไปหน้าเดียวกันของอีกฉบับ

## ข้อจำกัดที่รู้และต้องบอกผู้ทดสอบ
- Windows: หลังติดตั้ง ถ้าขั้นถัดไปขึ้นว่า ADB ไม่ตอบ หรือหน้าเว็บบอกว่า mod หยุดทั้งที่ยังทำงาน → ถอดสายแล้วเสียบใหม่ (Antigravity Phase 4 รอบ 3, MAJOR-1)
- ยังไม่ได้ทดสอบบนแว่น: ติดตั้งครั้งแรกบนแว่นเปล่า, เพิ่ม/ลบ mod, เริ่มเองตอนเปิดแว่น, ถอนการติดตั้ง, หน้ารายละเอียด mod

## บันทึกการ deploy
- 2026-12-15: Owner สั่ง deploy. Worker `tinkerglass-mod-tangzlol-fpv`, route `tangzlol-fpv.com/TinkerGlassModTangzlolFPV*`,
  เว็บ build จาก `88add06` (source สาธารณะ: https://github.com/hyiplistchecker-gif/Tangzlol-FPV-Mod-analog, branch `tangzlol/main`)
  - ครั้งแรกใช้ `assets.base_path`: Worker ตอบแต่ทุกไฟล์ได้ 404 → เปลี่ยนเป็นจัดโฟลเดอร์ `deploy/` ตาม path (ดูหัวไฟล์ `wrangler.tangzlol.jsonc`) แล้ว deploy ซ้ำ
  - ตรวจด้วย curl: `/`, `/app/`, `/about/`, `/mods/`, `/mod/local/analog`, bundle, manifest, service worker = 200; header `Permissions-Policy: usb=(self)` ค่าเดียว;
    bundle บนเว็บ sha256 ตรงกับที่ build; เว็บหลัก `/th` = 200 เหมือนเดิม
  - ขั้นตอนใน "ลำดับ" ข้อ 3 จึงต้องจัดโฟลเดอร์ `deploy/` ก่อนรัน `wrangler deploy`
- 2026-12-16: Owner สั่ง push และ deploy รุ่น `119f150` (แก้ตาม Antigravity Phase 4 รอบ 4). route เป็น 2 รายการ (path ตรง และ `/*`)
  - ตรวจด้วย curl: หน้าเดิมทั้งหมด = 200; header ความปลอดภัยครบ 5 ตัว (`usb=(self)`); bundle sha256 ตรงกับที่ build;
    `/TinkerGlassModTangzlolFPV_nonexistent` กลับไปที่เว็บหลักแล้ว; เว็บหลัก `/th` = 200
  - Chrome จริง: รุ่น `0.5.0-dev-119f150`, WebUSB อนุญาต, ไม่มี error ใน console
  - **ยังค้าง (รอบ 4 MAJOR-2)**: Cloudflare ยังใส่สคริปต์ `static.cloudflareinsights.com` ตอนเปิดหน้าใน browser (ไม่เห็นด้วย curl)
    ขัดกับข้อความ "ไม่มีการติดตามผู้ใช้" — รอ Owner เลือก: ปิด Web Analytics สำหรับ path นี้ หรือแก้ข้อความ
  - ยังไม่ได้ทดสอบติดตั้งจากเว็บจริงบนแว่น; `119f150` ยังไม่ได้ส่ง Antigravity ตรวจซ้ำ
- 2026-12-16: Owner เลือกแก้ข้อความ (รอบ 4 MAJOR-2) → push และ deploy รุ่น `661c923`: ท้ายหน้าบอกว่าโดเมนใช้ Cloudflare Web Analytics
  - ตรวจด้วย curl: `/`, `/app/`, `/about/`, `/mod/local/analog`, bundle = 200; รุ่น `0.5.0-dev-661c923`; bundle sha256 ตรงกับที่ build;
    `usb=(self)`; เว็บหลัก `/th` = 200. ยังไม่ได้เปิดดูรุ่นนี้ใน browser จริง และยังไม่ได้ทดสอบติดตั้งจากเว็บจริงบนแว่น
- 2026-12-16: Owner สั่ง push และ deploy เว็บสองภาษา (ไทย + อังกฤษที่ `/en/`), build จาก `162d824` ด้วย `host/web/build-tangzlol.sh`
  (Antigravity Phase 4 รอบ 5 CONDITIONAL PASS บน `20bc383` → รอบ 6 PASS บน `a58af71`; `162d824` เพิ่มเฉพาะเอกสารหลักฐาน)
  - ตรวจด้วย curl: `/`, `/app/`, `/about/`, `/mods/`, `/mod/local/analog` และชุดเดียวกันใต้ `/en/`, service worker ทั้งสอง, bundle = 200;
    `/en/app/` มี `Permissions-Policy: usb=(self)`; รุ่น `0.5.0-dev-162d824`; bundle ของสองฉบับ sha256 เท่ากันและตรงกับที่ build; เว็บหลัก `/th` = 200
    (หน้าแรกฉบับไทยยังตอบรุ่นเก่าอยู่ราวครึ่งนาทีหลัง deploy แล้วจึงเป็นรุ่นใหม่)
  - Chrome จริง: จาก `/app/` กดปุ่ม English ไป `/en/app/` ได้, `lang="en"`, service worker ของ `/en/` คุมหน้า, WebUSB อนุญาต,
    ไม่มีแถบแจ้งอัปเดตผิด, ไม่มี error ใน console
  - ยังไม่ได้ทดสอบ: ฉบับอังกฤษกับแว่นจริง, การกดสลับภาษาขณะต่อแว่น/กำลังติดตั้ง, การติดตั้งจากเว็บจริงบนแว่น
- 2026-12-16: **REPORTED (Owner)**: ติดตั้งถาวรจากเว็บจริง (รุ่น `162d824`) บนแว่นของ Owner แล้วใช้ได้ — Owner ไม่ได้ระบุว่าใช้ฉบับไทยหรืออังกฤษ;
  ผู้พัฒนาไม่ได้เห็นเอง และยังไม่ได้ทดสอบ: ติดตั้งบนแว่นเปล่า, เพิ่ม/ลบ mod, เริ่มเองตอนเปิดแว่น, ถอนการติดตั้ง
- 2026-12-16: Owner สั่ง "Deploy ขึ้นเวป อัพเดตเวอชั่นบนเวปด้วยว่าเราทำอะไร..." → `7be4229` (ส่วน "อัปเดตล่าสุด" บนหน้าแรกทั้งสองภาษา,
  Analog FPV 0.3.3 = โค้ดลดความหน่วงจาก Phase 5: Antigravity R10 PASS บน `1960803` + MINOR 1 บรรทัดใน `8c02f36`; บินทดสอบใน RAM 1 เที่ยว)
  push `7f99ff0..7be4229` แล้ว build ด้วย `host/web/build-tangzlol.sh`, wrangler version id `a62b496f-…`
  - ตรวจด้วย curl: `/`, `/app/`, `/mods/`, `/en/`, `/en/app/`, service worker ทั้งสอง, bundle = 200; ส่วนอัปเดตขึ้นทั้งไทยและอังกฤษ;
    bundle บนเว็บ sha256 `a728159e…` ตรงกับที่ build; analog ใน bundle = 0.3.3; รุ่นเว็บ `0.5.0-dev-7be4229`; เว็บหลัก `/th` = 200
  - ยังไม่ได้ทดสอบ: ติดตั้งถาวร 0.3.3 จากเว็บจริงบนแว่น (Owner จะลองเอง), ส่วนอัปเดตใน Chrome จริง (ดูด้วย curl เท่านั้น)
  - ติดตั้งถาวร 0.3.3 จากเว็บจริง: ครั้งแรกเว็บขึ้น "ADB ของแว่นถูกโปรแกรมอื่นใช้อยู่" เพราะ adb server ที่ผู้พัฒนาเปิดไว้ (ลง RAM / อ่าน radio.log)
    ยังค้างอยู่บน PC → `adb kill-server` แล้ว Owner ติดตั้งได้: "ได้ละ" (REPORTED, 2026-12-16)
- 2026-12-16: Owner "แก้มา จะทำข่าวแล้ว" → `64e2e5d`: ผลในส่วนอัปเดตใช้ตัวเลขทั้งระบบของ tinkerglass (~27 ms) เป็นบริบท
  + "ลดส่วนในแว่นราว 0.5 ms หรือราว 2%" แทน 4.25 → 3.79 ms; wrangler version id `4a65425b-…`;
  curl: `/`, `/app/`, `/en/`, `/en/app/`, bundle = 200, ข้อความใหม่ขึ้นทั้งสองภาษา, ไม่มี "4.25" บนหน้าแรก
- 2026-12-16: Owner "มันควรจะอยู่ที่ .../en/about/ ในทุกๆเวอชั่นด้วย" → `4f29ca6`: หน้า about ทั้งไทยและอังกฤษมีส่วน "ประวัติเวอร์ชัน"
  (Analog FPV 0.3.3 — 16 ธันวาคม 2026) และรายการ "รุ่นนี้ต่างจาก tinkerglass" ชี้ไปที่ส่วนนั้น; ส่วนอัปเดตบนหน้าแรกยังอยู่;
  wrangler version id `6459d701-…`; curl: `/`, `/about/`, `/en/`, `/en/about/`, `/app/`, `/en/app/` = 200, ส่วนใหม่ขึ้นทั้งสองภาษา,
  ไทยบนหน้าอังกฤษเหลือเฉพาะปุ่มสลับภาษา "ไทย"
- 2026-12-16: Owner "ทำไว้ให้ที ... โชว์หน้าแรก ... มีคนเข้าร่วมทดสอบกี่คนแล้ว" → `9b12375` + D1 id fix: ตัวนับผู้ร่วมทดสอบ
  - Cloudflare: D1 `tangzlol-fpv-testers` (APAC) สร้างด้วย wrangler ในบัญชีของ Worker, ตาราง `testers` (schema ใน `worker/testers.ts`);
    rate limit binding `TESTERS_LIMIT` 5/60s; Worker มี `main` แล้ว (assets มาก่อน, เฉพาะ `/api/testers` ถึงโค้ด); version id `821ab849-…`
  - หมายเหตุ: D1 ชื่อเดียวกันที่สร้างผ่าน Cloudflare MCP ครั้งแรก (`0e18bed6-…`) อยู่**คนละบัญชี**กับ Worker → deploy ครั้งแรกล้ม
    (เว็บเดิมยังทำงาน); DB นั้นว่าง (0 แถว) — Owner "ลบได้" → ลบแล้ว 2026-12-16
  - curl: ทุกหน้าไทย/อังกฤษ + bundle + `/mod/local/analog` = 200, path ที่ไม่มี = 404; GET API = 200 `{"testers":0,...}` cache 60 s;
    POST ไม่มี origin = 403, body เสีย = 400, PUT = 405; Permissions-Policy ยังอยู่; เว็บหลัก `/th` = 200
  - Chrome จริง: `/en/` แสดง "Testers so far: 0 · installed 0 · tried 0", service worker ของสองฉบับ active
    (browser pane ในแอป Claude ลงทะเบียน service worker ไม่ได้ — ข้อจำกัดของ pane, ไม่ใช่เว็บ)
  - ยังไม่ได้ทดสอบ: POST จริงจากการลอง/ติดตั้งบนแว่น (ไม่ได้ส่งการนับปลอมเพื่อไม่ให้ตัวเลขเพี้ยน), rate limit บนเว็บจริง
- 2026-12-16: Owner "หาที่ใส่ logo ไว้ข้างๆกันกับของ tinkerglass" → `ef04d2c`: logo Tangzlol_FPV (ไฟล์จาก Owner, พื้นขาว → โปร่งใส,
  ครอป, 48/96 px) ข้างสัญลักษณ์ tinkerglass บนหัวเว็บทุกหน้า ทั้งสองภาษา; ธีมมืดมีพื้นสว่างรองไว้; version id `d52c143d-…`
  - ตัวอย่างบนเครื่อง: ธีมสว่าง desktop และธีมมืด mobile 375 px ไม่ล้น; เว็บจริง: `/`, `/app/`, `/en/app/`, `/about/`, bundle = 200,
    logo บน `/app/` โหลดได้ (naturalWidth 63), API ตัวนับยังตอบ
- 2026-12-16: Owner "ทำไงให้วันที่ในแว่นตรง" → "Both web and mod" → "Push and deploy" → `86301d5f`: เวลาของแว่น
  (แว่นไม่มี RTC: tgd จำเวลาใน `state/clock` ทุกนาทีและไม่ให้เวลาย้อนตอนเริ่ม session; เว็บตั้งเวลาตามคอมตอนต่อ ADB/ติดตั้ง
  และปุ่มในแท็บ "เพิ่มเติม"); bundle sha256 `8a84e957…`; version id `1671db82-…`
  - curl: `/`, `/en/`, `/about/`, `/en/about/`, `/app/`, bundle, `/api/testers` = 200; bundle บนเว็บตรงกับที่ build;
    ส่วนใหม่ขึ้นบนหน้าแรก (ไทย) และ about (อังกฤษ)
  - ทดสอบบนแว่น (RAM, ก่อน deploy): ตั้งเวลาย้อน 421770 s → ถูกเลื่อนกลับมาที่เวลาที่จำไว้; syncClock ตั้งจากช้า 101 s เหลือ 1 s
  - ยังไม่ได้ทดสอบ: ปิดแล้วเปิดแว่นจริงหลังติดตั้งถาวร, ปุ่มตั้งเวลาบนเว็บจริงกับแว่น (WebUSB)
- 2026-12-17: Owner "ต้องขึ้นคำเตือนหน้าติดตั้งด้วย" → "Push and deploy" → `171803a9`: คำเตือนเมื่อแว่นแจ้ง firmware 01.00.1600
  แต่ `ro.dji.build.version` ไม่ใช่ build ใน `contract/firmware.json` (เคส GG3-20261217-01: แว่นที่อาจสลับกลับไป firmware อีก slot)
  + รายการในประวัติเวอร์ชันและอัปเดตล่าสุด สองภาษา; push `86301d5f..171803a9`; version id `140d6658-…`
  - curl: `/`, `/app/`, `/about/`, `/en/`, `/en/app/`, `/en/about/`, `/api/testers` = 200; `usb=(self)` ยังอยู่; รายการใหม่ขึ้นทั้งสองภาษา;
    ไฟล์ JS ที่มีคำเตือนบนเว็บ sha256 ตรงกับที่ build; เว็บหลัก `/th` = 200
  - ยังไม่ได้ทดสอบ: คำเตือนกับแว่นจริงที่ build ไม่ตรง (ไม่มีแว่นแบบนั้นในมือ); แว่นปกติต้องไม่ขึ้นคำเตือน — ยังไม่ได้ต่อแว่นดู
- 2026-12-18: Owner "ทำตัวปล่อยจริงเป็นรุ่น 0.3.5 ส่ง Antigravity ตรวจ ... แล้ว push และ deploy" → Analog FPV **0.3.5**
  (ฐาน upstream analog v0.6.0 + `TZ_HOLD_NOISY_LINES=1`, `TZ_CLOCK_FOLLOW=1`, `TZ_NO_HEADBAND=1`); Antigravity Phase 12 รอบ 1 PASS บน `9fd66a39`
  + MINOR 2 ข้อใน `39434196`. push `171803a9..39434196` แล้ว build ด้วย `host/web/build-tangzlol.sh`
  - ตรวจด้วย curl: `/`, `/app/`, `/about/`, `/mods/`, `/mod/local/analog`, `/en/`, `/en/app/`, `/en/about/`, bundle = 200; `usb=(self)`;
    bundle บนเว็บ sha256 `5d0dbeba…` ตรงกับที่ build (ไทยและอังกฤษเท่ากัน); analog ใน bundle = 0.3.5; รุ่นเว็บ `0.5.0-dev-39434196`;
    การ์ดและประวัติ 0.3.5 ขึ้นทั้งสองภาษา; เว็บหลัก `/th` = 200
  - ยังไม่ได้ทดสอบ: ติดตั้งถาวร/อัปเกรด 0.3.3 → 0.3.5 จากเว็บจริงบนแว่น, บินตัวที่ปิดเสาสายคาดหัว, กล้อง PAL, หน้าเว็บใน Chrome จริง
- 2026-12-20: Owner "Mod เป็นต้นเหตุแน่นอน เริ่มแก้ไขได้เลย" (วันที่บนแว่น/คลิปไม่อัปเดตหลังใช้ mod) → analog **0.3.7** บน branch
  `tz/gfsk-clock` (ฐาน live 0.3.5 `f11e624c`): ใส่วันที่กลับลงโมดูล 2.4 GHz ของ DJI หลังออกจาก analog (`view/dclock.c`, port จาก
  tinkerglass-mod-clock) + เว็บตั้งเวลาที่แว่นจำไว้ตอนปิดเครื่อง. Antigravity Phase 15: r1 CONDITIONAL PASS (3 MAJOR) → r2 CONDITIONAL PASS
  (1 MAJOR) → r3 CONDITIONAL PASS **0 MAJOR** บน `847b90f6` (MINOR 6 ข้อค้าง, `evidence/antigravity_phase15/`)
  - deploy **หน้าทดสอบเท่านั้น** `/TinkerGlassModTangzlolFPV/test/0.3.7/` (Worker `tinkerglass-mod-tangzlol-fpv-test-0-3-7`, version id
    `7e9d580e-…`); เว็บหลักไม่ได้ deploy ใหม่
  - curl: `/test/0.3.7/` = 200 (มี 0.3.7), `/test/0.3.6-1/` = 200, เว็บหลัก = 200
  - ยังไม่ได้ทดสอบ: test ภาษา C (ต้อง Linux), ทุกอย่างบนแว่นจริง (สาเหตุยังเป็น INFERRED); ห้ามขึ้นเว็บหลักจนกว่าจะทดสอบบนแว่นผ่าน
- 2026-12-21: Owner "เตรียมขึ้นเว็บจริง" → "รัน test Linux ก่อน" → "deploy เว็บจริง" → Analog FPV **0.3.8** ขึ้นเว็บหลัก
  (ฐาน upstream analog v0.7.0 + วันที่ของแว่นจาก 0.3.7 + แถบ mod แสดง "mod Tangzlol_FPV 0.3.8"; flag 3 ตัวเดิม).
  Antigravity Phase 16 รอบ 1–6 (รอบ 6 CONDITIONAL PASS บน `22fd9f48`: 0 BLOCKER, 0 MAJOR, 4 MINOR, "no code defect blocks deploying");
  Linux CI บน fork (run 50813488333 บน `5175254e`): 1100 test, 1089 ผ่าน, 11 ข้าม, 0 ตก; บินบนแว่น 1 เที่ยว (DJI_0549, 212 s, NTSC).
  merge `tz/port-0.7.0` (`014b5c5e`) เข้า `tangzlol/main` เป็น `a80e02cc`, push `f11e624c..a80e02cc`, build ด้วย `host/web/build-tangzlol.sh`;
  version id `37d59e14-…`
  - ตรวจด้วย curl: `/`, `/app/`, `/about/`, `/mods/`, `/mod/local/analog` และชุดเดียวกันใต้ `/en/`, bundle ทั้งสอง, `/api/testers`,
    หน้าทดสอบ `/test/0.3.8/` = 200; `usb=(self)`; bundle บนเว็บ sha256 `b1c47783…` ตรงกับที่ build (ไทยและอังกฤษเท่ากัน);
    analog ใน bundle = 0.3.8; รุ่นเว็บ `0.5.0-dev-a80e02cc`; ข้อความผลบินขึ้นทั้งสองภาษา; ไม่มี `noindex`; เว็บหลัก `/th` = 200
  - `014b5c5e` (แก้เฉพาะ comment ใน test + หลักฐานรอบ 6) และ merge commit `a80e02cc` (เพิ่มเฉพาะ `NEWS_BRIEF_analog_0.3.5.md` ที่ค้างใน
    `tangzlol/main`) ไม่ได้ส่ง Antigravity ตรวจซ้ำ
  - ยังไม่ได้ทดสอบ: ติดตั้ง/อัปเกรดเป็น 0.3.8 จากเว็บหลักบนแว่น (แว่นของ Owner ลงจากหน้าทดสอบ build `ef5d927a`), หน้าเว็บใน Chrome จริง,
    การตั้งวันที่หลังกด reset โมดูล 2.4 GHz บนแว่น, กล้อง PAL, test เทียบ NEON/ARM ใต้ qemu
- 2026-12-22: Owner "เริ่มจากเสียงเตือน+หาโดรนตกเลย" → analog **0.3.9-b1** บน branch `tz/beep-finder` (ฐาน live 0.3.8 `924b47df`): เสียงเตือนสัญญาณ
  (`signal_alarm`: Off/Soft/Loud) และโหมดหาโดรนตกใน quick bar. Antigravity Phase 17: r1 CONDITIONAL PASS (1 MAJOR) → r2 **PASS** บน `23478f0a`;
  `a35d60b0` แก้ข้อความ 2 จุดตาม MINOR ของ r2 + หลักฐาน (ไม่ได้ส่งตรวจซ้ำ)
  - deploy **หน้าทดสอบเท่านั้น** `/TinkerGlassModTangzlolFPV/test/0.3.9-b1/` (Worker `tinkerglass-mod-tangzlol-fpv-test-0-3-9-b1`, version id
    `c835b535-…`, build จาก `a35d60b0`); เว็บหลักไม่ได้ deploy ใหม่
  - curl: ไทยและอังกฤษ (`/`, `/app/`, `/about/`), `/mods/`, bundle ทั้งสอง = 200 (ครั้งแรกหลัง deploy บางหน้า 404 ราว 1 นาที); bundle sha256 `48d488f4…` ตรงกับที่ build;
    มี `noindex`; เว็บหลัก = 200 และไม่มีข้อความ 0.3.9-b1
  - Linux CI บน fork (run 51060532902 บน `7547a265`, Owner อนุมัติเปิด Actions ชั่วคราว): native 1104 test, 1093 ผ่าน, 11 ข้าม, 0 ตก; container ตก 1
    (`lang-overlay.test.ts` ไม่มี git ใน image เหมือนเดิม); `beeper_test.c` และ `hud_test.c` ผ่านทั้งสองที่ (`evidence/antigravity_phase17/linux_ci_2026-12-22.md`)
  - ยังไม่ได้ทดสอบ: ทุกอย่างบนแว่นจริง (เสียง, ปุ่ม, หน้าหาโดรน, จังหวะเตือน)
- 2026-12-22: Owner "มาทำข้อ 3 ก่อน" → analog **0.3.9-b2** บน branch `tz/picture-controls` (ต่อจาก `tz/beep-finder`): ปรับความสว่าง คอนทราสต์ ความสดสี แยก 4 กล้อง
  (quick bar → ภาพ). Antigravity Phase 18: r1 CONDITIONAL PASS (0 MAJOR, 9 MINOR) → r2 CONDITIONAL PASS (0 MAJOR, 3 MINOR) → r3 CONDITIONAL PASS
  บน `207280c5` (0 MINOR; เงื่อนไข: ก่อนเกินหน้าทดสอบต้องรัน `hud_test.c` บน Linux + ลองบนแว่น); `fa3cefb3` เติมข้อความบนเว็บตามที่ r3 ขอ (ไม่ได้ส่งตรวจซ้ำ)
  - deploy **หน้าทดสอบเท่านั้น** `/TinkerGlassModTangzlolFPV/test/0.3.9-b2/` (Worker `tinkerglass-mod-tangzlol-fpv-test-0-3-9-b2`, version id
    `3ab3978b-…`, build จาก `fa3cefb3`); เว็บหลักไม่ได้ deploy ใหม่; หน้า 0.3.9-b1 ยังอยู่
  - curl: ไทย/อังกฤษ (`/`, `/app/`, `/about/`), `/mods/`, bundle ทั้งสอง = 200; bundle sha256 `dc408e38…` ตรงกับที่ build; มี `noindex`; เว็บหลัก = 200 ไม่มี 0.3.9
  - Owner ลอง 0.3.9-b1 (เสียงเตือน + หาโดรน) บนโต๊ะแล้ว "โอเคเลย" (REPORTED, ยังไม่ได้บิน)
  - Linux CI บน fork (run 51090643189 บน `b50eed17`, Owner อนุมัติเปิด Actions ชั่วคราว): native 1106 test, 1095 ผ่าน, 11 ข้าม, 0 ตก; container ตก 1
    (`lang-overlay.test.ts` ไม่มี git ใน image เหมือนเดิม); `hud_test.c` ผ่านทั้งสองที่ (`evidence/antigravity_phase18/linux_ci_2026-12-22.md`).
    ข้อความ "test Linux ยังไม่ได้รัน" ถูกเอาออกจากซอร์สแล้ว แต่หน้าทดสอบที่ deploy อยู่ยังมีจนกว่าจะ deploy รอบหน้า
  - ยังไม่ได้ทดสอบ: ส่วนปรับภาพบนแว่นจริง และเวลาที่ใช้
- 2026-12-22: Owner ลอง 0.3.9-b2 บนโต๊ะแล้วบอก "เมนูมันหน่วงๆ" → อ่าน log แว่น (อ่านอย่างเดียว): ปิดการ์ดใช้ 0.27–0.37 s, จากแถบไปหน้าถัดไป 0.47–0.54 s → analog
  **0.3.9-b3** บน `tz/picture-controls`: หน้าหาโดรนกับปรับภาพเป็นหน้าในแถบเดียวกัน, การ์ดหายก่อนเก็บงาน (`device/lib/ui/ui.c`), วาดเฉพาะช่องที่เปลี่ยน, บันทึกค่าใน thread แยก.
  Antigravity Phase 19: r1 CONDITIONAL PASS (0 MAJOR, 5 MINOR) → r2 CONDITIONAL PASS บน `3efb47f1` (0 MAJOR, 1 MINOR ค้าง: การขอจับปุ่มซ้ำไม่มี log ถ้าถูกจองนาน)
  - deploy **หน้าทดสอบเท่านั้น** `/TinkerGlassModTangzlolFPV/test/0.3.9-b3/` (Worker `tinkerglass-mod-tangzlol-fpv-test-0-3-9-b3`, version id
    `31bb98d8-…`, build จาก `3efb47f1`); เว็บหลักไม่ได้ deploy ใหม่; curl: ทุกหน้า = 200, bundle sha256 `e4779443…` ตรงกับที่ build, มี `noindex`
  - Linux CI บน fork (run 51105015104 บน `c39ff121`, Owner อนุมัติเปิด Actions ชั่วคราว): native 1106 test, 1095 ผ่าน, 11 ข้าม, 0 ตก; container ตก 1
    (`lang-overlay.test.ts` ไม่มี git ใน image เหมือนเดิม); `pages_test.c` ผ่านทั้งสองที่ (`evidence/antigravity_phase19/linux_ci_2026-12-22.md`)
  - Owner: ค่าปรับภาพยังอยู่หลังปิดเปิดแว่น (REPORTED)
  - ยังไม่ได้ทดสอบ: ความเร็ว quick bar บนแว่นจริง, การจับปุ่มเมื่อเปิดหน้าต่อกัน (ค้นหาจากแถบ), การบิน
  - **แก้ข้อมูล (2026-12-22):** Owner แจ้งภายหลังว่าที่หน่วงคือ**หน้าตั้งค่าใหญ่ของ tinkerglass** ไม่ใช่ quick bar และหายไปหลังปิดเปิดแว่น สาเหตุ UNKNOWN.
    0.3.9-b3 จึงไม่ใช่การแก้อาการนั้น เวลาปิดการ์ดและสลับหน้าของ quick bar ที่วัดจาก log ยังเป็นจริง; ข้อความของ 0.3.9-b2 บนเว็บแก้ในซอร์สแล้ว ยังไม่ได้ deploy
- 2026-12-22: Owner (บน 0.3.9-b3 หลังปิดเปิดแว่นขณะใช้ analog) "กดเมนูอื่นไม่ขึ้นเลย ยกเว้น ปุ่มที่ดันขึ้นอย่างเดียว" → อ่านสถานะแว่นตอนเป็น (อ่านอย่างเดียว): โฟกัสของ UI DJI ไม่เคยไปที่
  หน้า OSD ในการเปิดเครื่องครั้งนั้น; UI พร้อมที่ 6.1 s แต่ mod เริ่ม analog ที่ 5 s เสมอ; ใน 42 ครั้งที่มี log analog แซง 3 ครั้ง (ทั้งหมดเป็นการเปิดเครื่องจริง ซึ่งมี 13 ครั้ง).
  สาเหตุ LIKELY ยังไม่พิสูจน์ ไม่ใช่ผลของ b3 และ**รุ่น live 0.3.8 กับ upstream มีจังหวะเดียวกัน** → analog **0.3.9-b4** รอให้ UI พร้อมก่อน (สูงสุด 30 s).
  Antigravity Phase 20: r1 CONDITIONAL PASS (0 MAJOR, 4 MINOR) → r2 CONDITIONAL PASS บน `0ff1b40b` (0 MAJOR, 2 MINOR ค้าง: log ตอนออกจากการรอก่อนเวลา, `g_coming` 5 s หลังเลือกโดรน O4)
  - deploy **หน้าทดสอบเท่านั้น** `/TinkerGlassModTangzlolFPV/test/0.3.9-b4/` (Worker `tinkerglass-mod-tangzlol-fpv-test-0-3-9-b4`, version id
    `766dc21c-…`, build จาก `0ff1b40b`); เว็บหลักไม่ได้ deploy ใหม่; curl: ทุกหน้า = 200, bundle sha256 `4b536832…` ตรงกับที่ build, มี `noindex`
  - ยังไม่ได้ทดสอบ: b4 บนแว่น (ปิดเปิดหลายครั้งขณะใช้ analog), test Linux ของ b4 (`entry_test.c`) = NOT RUN, การบิน
- 2026-12-23: Owner "ลงแล้ว ใช้ได้แล้ว" กับ 0.3.9-b4 (REPORTED; จำนวนครั้งที่ปิดเปิดแว่นไม่ทราบ, ไม่ได้อ่าน log) → analog **0.3.9-b5** = ตัวเต็งขึ้นเว็บจริง: ปิด 2 MINOR ของ Phase 20 r2,
  รวมข้อความ b1–b4 บนเว็บเป็นรายการเดียว, แก้ `mod.json` ให้บอกความสามารถครบ
  - Antigravity Phase 21 (ตรวจส่วนต่างทั้งหมดจาก live `924b47df`): r1 CONDITIONAL PASS บน `4355df0f` (0 MAJOR, 5 MINOR) → r2 **PASS** บน `c6a4d876` (0 MINOR, 2 NOTE)
  - deploy **หน้าทดสอบเท่านั้น** `/TinkerGlassModTangzlolFPV/test/0.3.9-b5/` (Worker `tinkerglass-mod-tangzlol-fpv-test-0-3-9-b5`, version id
    `fc33bd7d-…`, build จาก `c6a4d876`); เว็บหลักไม่ได้ deploy ใหม่; curl: ทุกหน้า = 200, bundle sha256 `3fd7d7a7…` ตรงกับที่ build, มี `noindex`
  - ต้นฉบับ analog: #36 และ #37 merge เข้า `main` แล้ว (2026-12-21) แต่ยังไม่อยู่ใน release (ล่าสุด v0.8.1 = รองรับ Goggles N3, ไม่เปลี่ยน Goggles 3)
  - ยังไม่ได้ทดสอบ (ตอน deploy): test Linux ของ b4/b5, b5 บนแว่น, การบิน
  - test Linux (Owner "เปิดแล้วรัน test", Actions เปิดชั่วคราวแล้วปิดคืน): run 51120521732 บน `3bbc6083` ชุดหลัก 1106 ข้อ ผ่าน 1095 ข้าม 11 ตก 0; container ตก 1 ข้อเดิม (ไม่มี git)
    → เหลือ b5 บนแว่น + การบิน + คำสั่งขึ้นเว็บจริงจาก Owner
- 2026-12-23: Owner "ต่อไปเรามาทำอะไรที่ข้ามขีดจำกัดกันดีกว่า" + "ทดสอบด้วยตัวเอง จนถึงขั้นที่ยอมรับได้ ... ค่อยส่งให้ antigravity" → analog **0.4.0-b1** บน `tz/null-interference`
  (ต่อจาก 0.3.9-b5): ตัวเลือก "ตัดสัญญาณเครื่องอื่น" (`block_others`, ปิดเป็นค่าเริ่มต้น) หักล้าง VTX ของคนอื่นบนช่องเดียวกันด้วยเสาทั้งสี่ (`view/null4.c`)
  - **ผลทั้งหมดมาจากการจำลอง** ด้วยสัญญาณที่อัดจากแว่นเมื่อ 2026-12-15 (`evidence/null4/`): อีกลำแรงเท่ากัน เคลื่อนที่ 10 m/s = field ที่เป็นภาพเรา 2.2 % → 100 %; มีลำที่สามด้วย 7.9 → 71.8 %
  - Antigravity Phase 22: r1 HOLD (`b2152be2`) → r2 CONDITIONAL PASS (`6b542543`, 1 MAJOR) → r3 CONDITIONAL PASS (`17443357`, 1 MAJOR) → r4 CONDITIONAL PASS (`322937d9`,
    2 MAJOR, 2 MINOR, 1 NOTE): ใช้ขึ้นหน้าทดสอบได้ ยังไม่ให้บินหรือขึ้นเว็บจริง. MAJOR ที่ค้าง: บินลำเดียว + เปิดโดรนใหม่ + สัญญาณรบกวนยาวเกิน 8 ms ซ้ำๆ = ภาพตัวเองหายได้นาน (จำลอง);
    ปิดแล้วเปิดตัวเลือกแก้ได้ บอกไว้บนเว็บและ README แล้ว
  - deploy **หน้าทดสอบเท่านั้น** `/TinkerGlassModTangzlolFPV/test/0.4.0-b1/` (Worker `tinkerglass-mod-tangzlol-fpv-test-0-4-0-b1`, version id
    `0d7c10bf-…`, build จาก `53677779` = โค้ดของ `322937d9` + ตัวเลขและข้อความ, ส่วนหลังไม่ได้ส่งตรวจซ้ำ); เว็บหลักไม่ได้ deploy ใหม่; curl: ทุกหน้า = 200, bundle sha256 `93c4d25c…`
    ตรงกับที่ build, มี `noindex`; เว็บหลัก = 200 ไม่มี 0.4.0
  - ยังไม่ได้ทดสอบ: ทุกอย่างบนแว่นจริง (โหลดของ CPU, สี่เสาจริง, VTX สองตัว), test Linux ของ branch นี้ = NOT RUN, PAL, การบิน
- 2026-12-23: แก้ 2 MAJOR ที่ r4 เจอ → analog **0.4.0-b2** บน `tz/null-interference`: นับเฉพาะสัญญาณที่มีเส้นภาพของกล้องเป็นโดรน (`tips()`/`here()` ใน `view/null4.c`) สัญญาณรบกวนจึงแย่งชื่อลำของเราไม่ได้
  - Antigravity Phase 22 r5: **PASS** บน `7b462c28` (0 MAJOR, 4 MINOR, 1 NOTE): ใช้ขึ้นหน้าทดสอบได้ ก่อนบินต้องแก้ R5-1 ถึง R5-4 และลองบนแว่นก่อน
  - ผลจำลอง (seed 50001+, ไม่เคยใช้พัฒนา): อีกลำแรงเท่ากัน 10 m/s = 3.2 % → 100 %; มีลำที่สาม 8.7 → 70.3 %; เปลี่ยนแบต 12 วินาทีตอนอีกลำยังส่ง 0.5 → 100 %.
    ที่ยังพลาด: เปิดโดรนใหม่ขณะเคลื่อนที่ 10 m/s ตอนอีกลำยังส่ง (1–2 จาก 16 รอบ), บินลำเดียวแล้วเปิดโดรนใหม่ตอนสัญญาณรบกวนแรงกว่า 10 เท่า (1 จาก 16 รอบ เหลือภาพ 40 %),
    ทางตรงถูกบังจนเหลือแต่สัญญาณสะท้อน (ภาพหายได้ถึง 1 วินาที)
  - deploy **หน้าทดสอบเท่านั้น** `/TinkerGlassModTangzlolFPV/test/0.4.0-b2/` (Worker `tinkerglass-mod-tangzlol-fpv-test-0-4-0-b2`, version id
    `c9bf9261-…`, build จาก `1658623d` = โค้ดของ `7b462c28` + ตัวเลขและข้อความ, ส่วนหลังไม่ได้ส่งตรวจซ้ำ); เว็บหลักไม่ได้ deploy ใหม่; curl: ทุกหน้า = 200, bundle sha256 `cd13f3f2…`
    ตรงกับที่ build, มี `noindex`; เว็บหลัก = 200 ไม่มี 0.4.0; หน้า 0.4.0-b1 ยังอยู่
  - ยังไม่ได้ทดสอบ: ทุกอย่างบนแว่นจริง, test Linux ของ branch นี้ = NOT RUN, PAL, การบิน
- 2026-12-24: แก้ 4 ข้อที่ r5 ให้แก้ก่อนบิน และบั๊กอีก 19 จุดที่เจอระหว่างทาง → analog **0.4.0-b3** บน `tz/null-interference`: `view/null4.c` ตามเส้นภาพของกล้องทั้งสองเครื่องเองจากสัญญาณ ไม่ต้องรอตัวถอดภาพ
  - **ไม่ได้ส่ง Antigravity ตามคำสั่ง Owner (2026-12-23)**: มีแต่การตรวจภายในโดยโมเดลเดียวกับที่เขียนโค้ด ไม่นับเป็นการตรวจจากภายนอก
  - ผลจำลอง (seed 98001+ และ 95001+, ไม่เคยใช้พัฒนา; b2 → b3, ในวงเล็บ = ปิดตัวเลือก): เวลาที่ภาพของเราหายเพราะอีกเครื่อง 18.7 → 3.2 % (44.7); บินลำเดียวมีสัญญาณรบกวน 0.91 → 0.07 % (8.5); มีสัญญาณสะท้อน 2.43 → 0.14 % (5.6);
    สัญญาณสะท้อนกับอีกเครื่อง 5.88 → 1.06 % (22.6). ที่ยังพลาด: อีกเครื่องเพิ่งเปิดตอนลำของเราดับ แล้วเราเปิดใหม่ (90 % ของเวลาที่ยังหาย) ต้องปิดตัวเลือกสองวินาทีแล้วเปิดใหม่ก่อนบินขึ้น (ห้ามเปลี่ยนตอนบิน: ภาพหายราว 1 วินาที); ข้ออื่นอยู่ใน `docs/tangzlol/evidence/null4/README.md`
  - ทดสอบบนพีซีว่าโค้ดไม่อ่านหรือเขียนเกินหน่วยความจำ (`guard.c`, `fuzz.c`: เฟรมสุ่ม 128,000 เฟรม) ผ่าน; เฟรมที่คำนวณนานสุดราวสองเท่าของค่าเฉลี่ย
  - deploy **หน้าทดสอบเท่านั้น** `/TinkerGlassModTangzlolFPV/test/0.4.0-b3/` (Worker `tinkerglass-mod-tangzlol-fpv-test-0-4-0-b3`, version id
    `ac386958-a95b-4a0b-983f-061b7fc8fb8b`, build จาก `dff4a888` = โค้ดของ `91a952b2` + ตัวเลขและข้อความ); เว็บหลักไม่ได้ deploy ใหม่; curl: ทุกหน้า = 200, bundle sha256 `d4c167f8…`
    ตรงกับที่ build, มี `noindex`; เว็บหลัก = 200 ไม่มี 0.4.0; หน้า 0.4.0-b2 ยังอยู่
  - ยังไม่ได้ทดสอบ: ทุกอย่างบนแว่นจริง (โหลดของ CPU, สี่เสาจริง, VTX สองตัว), test Linux ของ branch นี้ = NOT RUN, PAL บนแว่น, การบิน
