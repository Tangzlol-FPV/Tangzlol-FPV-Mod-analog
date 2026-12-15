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
2. **Build จาก commit ที่ push แล้ว** (working tree สะอาด):
   `VITE_TZ_REPO=<URL ของ repo> ./tg web --build --with-mods --base=/TinkerGlassModTangzlolFPV`
   (ใส่ `VITE_TZ_FEEDBACK=<URL>` ถ้ามีช่องทางรับปัญหา)
3. **Deploy** ในโฟลเดอร์ `host/web` (Git Bash) ด้วยบัญชี Cloudflare ที่มีโดเมน — จัดโฟลเดอร์ `deploy/` ใหม่จาก `build/` **ทุกครั้ง** ไม่เช่นนั้นจะส่งของเก่า:
   `rm -rf deploy && mkdir -p deploy/TinkerGlassModTangzlolFPV && cp -r build/. deploy/TinkerGlassModTangzlolFPV/ && mv deploy/TinkerGlassModTangzlolFPV/_headers deploy/TinkerGlassModTangzlolFPV/_redirects deploy/`
   แล้ว `wrangler deploy --config wrangler.tangzlol.jsonc`
   - route `tangzlol-fpv.com/TinkerGlassModTangzlolFPV*` ทำให้ Worker นี้ตอบแทนเว็บหลักเฉพาะ path นี้
4. **ตรวจหลัง deploy**
   - `curl -sI https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/app/` ต้องได้ 200 และ `Permissions-Policy: usb=(self)` **ค่าเดียว**
     ถ้ายังเห็น `usb=()` แปลว่ามี rule ระดับโดเมนเขียนทับ → ต้องยกเว้น path นี้ใน rule นั้น (Owner)
   - `/TinkerGlassModTangzlolFPV` (ไม่มี `/` ท้าย) ต้องไปถึงหน้าแรกได้ และ `/mod/local/analog` ต้องเปิดได้
   - เชื่อมต่อแว่นจากโดเมนจริง (Chrome จะถามสิทธิ์ USB ใหม่ เพราะเป็น origin ใหม่) แล้วดูว่าไม่มีคำขอออกนอก origin
   - หน้า "เกี่ยวกับ" ต้องลิงก์ไป source ที่ commit เดียวกับที่ deploy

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
