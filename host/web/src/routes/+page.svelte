<script lang="ts">
  import { onMount } from "svelte";
  import { resolve } from "$app/paths";
  import { testerCounts, type TesterCounts } from "#web/testers.ts";
  import Icon, { type IconName } from "#web/components/Icon.svelte";
  import { FORK_FEEDBACK_URL, FORK_NAME, FORK_REPO_URL, FORK_SITE_URL, REPO_URL, SITE_URL } from "#web/site.ts";
  import firmware from "../../../../contract/firmware.json";

  let counts = $state<TesterCounts | null>(null);
  onMount(async () => { counts = await testerCounts(); });

  const features: { icon: IconName; title: string; text: string }[] = [
    { icon: "monitor", title: "เมนูภาษาไทยบนแว่น", text: "เมนูของ TinkerGlass บนแว่นแสดงเป็นภาษาไทย เลือกภาษาได้ในหน้าตั้งค่า" },
    { icon: "image", title: "รับภาพ analog", text: "ดูภาพจาก VTX analog 5.8 GHz บน DJI Goggles 3 ด้วย mod Analog FPV (ติ๊กเลือก Analog FPV ตอนติดตั้งในหน้าแอป)" },
    { icon: "sparkle", title: "Mod อื่น ๆ ของ tinkerglass", text: "PC Display, พื้นหลังหน้าจอ และอื่น ๆ แต่ละ mod เพิ่มรายการในเมนูของแว่นเอง" },
  ];
  const safety: { icon: IconName; title: string; text: string }[] = [
    { icon: "shield", title: "ไม่แตะระบบของ DJI", text: "ไฟล์ของ mod ถูกวางแยกไว้ข้างซอฟต์แวร์ของ DJI ไม่แก้ไฟล์ของ DJI แม้แต่ไฟล์เดียว" },
    { icon: "refresh", title: "ถอยกลับเองเมื่อมีปัญหา", text: "ถ้า mod ล่ม แว่นจะกลับไปเมนูปกติ และแอปจะบอกว่าเป็น mod ตัวไหน" },
    { icon: "power", title: "คุณเลือกเองว่าจะให้อยู่ถาวรไหม", text: "ปุ่ม \"ลอง\" รัน mod จนกว่าจะปิดแว่น ปิดแล้วเปิดใหม่ทุกอย่างกลับเป็นเหมือนเดิม การให้เริ่มเองทุกครั้งที่เปิดแว่นเป็นสวิตช์แยก และจะปิดตัวเองเมื่อพบสิ่งผิดปกติ" },
    { icon: "trash", title: "ถอนออกได้ในคลิกเดียว", text: "ถอนการติดตั้งแล้วแว่นกลับเป็นเหมือนเดิม เลือกเก็บการตั้งค่าไว้ใช้ภายหลังได้" },
  ];
</script>

<svelte:head>
  <title>{FORK_NAME} — mod ภาษาไทยสำหรับ DJI Goggles 3</title>
  <meta name="description" content="ติดตั้ง mod บน DJI Goggles 3 จากเบราว์เซอร์ พร้อมเมนูภาษาไทย รุ่นทดสอบของ Tangzlol_FPV ดัดแปลงจาก tinkerglass" />
</svelte:head>

<section class="hero">
  <div class="wrap hero-in">
    <div class="copy">
      <span class="eyebrow">สำหรับ DJI Goggles 3 · firmware {firmware.latest} · รุ่นทดสอบ</span>
      <h1>Mod ภาษาไทยสำหรับแว่นของคุณ <span class="grad-text">ติดตั้งจากเบราว์เซอร์</span></h1>
      <p class="lede">
        เสียบแว่นเข้าคอมพิวเตอร์ กดลองหรือติดตั้ง แล้วจะมีรายการใหม่ในเมนูของแว่น ไม่ต้องดาวน์โหลดโปรแกรม
        ไม่ต้องสมัครบัญชี และถอนออกได้ทั้งหมด
      </p>
      <div class="row cta">
        <a class="btn primary big" href={resolve("/app")}><Icon name="plug" /> เปิดแอป</a>
        <a class="btn big" href={resolve("/mods")}>ดู mod ทั้งหมด</a>
      </div>
      {#if counts}
        <p class="testers"><Icon name="goggles" size={18} /> ผู้ร่วมทดสอบตอนนี้ <b>{counts.testers}</b> คน <span class="small muted">· ติดตั้งถาวร {counts.installs} · ลอง {counts.tries}</span></p>
        <p class="small muted">นับจากเบราว์เซอร์ที่ลองหรือติดตั้งสำเร็จผ่านเว็บนี้{counts.since ? ` ตั้งแต่ ${counts.since}` : ""} ไม่เก็บข้อมูลส่วนตัว · <a href={resolve("/about")}>รายละเอียด</a></p>
      {/if}
      <p class="small muted">ใช้ได้กับ Chrome หรือ Edge บนคอมพิวเตอร์ และ Chrome บน Android ฟรีและเป็น
        <a href={FORK_REPO_URL || REPO_URL}>โอเพนซอร์ส</a> ขอบคุณทีม <a href={SITE_URL}>tinkerglass</a> เจ้าของงานต้นฉบับ</p>
    </div>
    <div class="art" aria-hidden="true">
      <svg viewBox="0 0 360 260" width="100%">
        <defs>
          <linearGradient id="lens" x1="0" y1="0" x2="1" y2="1">
            <stop offset="0" stop-color="var(--accent)" />
            <stop offset="1" stop-color="var(--accent-2)" stop-opacity="0.85" />
          </linearGradient>
        </defs>
        <rect x="18" y="58" width="324" height="140" rx="58" fill="var(--surface)" stroke="var(--line-strong)" stroke-width="2" />
        <path d="M150 198c8-16 18-24 30-24s22 8 30 24" fill="var(--bg)" stroke="var(--line-strong)" stroke-width="2" />
        <rect class="lens" x="44" y="82" width="120" height="92" rx="40" fill="url(#lens)" />
        <rect class="lens" x="196" y="82" width="120" height="92" rx="40" fill="url(#lens)" />
        <g fill="var(--accent-ink)" opacity="0.95">
          <rect x="70" y="106" width="68" height="8" rx="4" />
          <rect x="70" y="122" width="48" height="8" rx="4" opacity="0.7" />
          <rect x="70" y="138" width="58" height="8" rx="4" opacity="0.5" />
        </g>
        <circle class="ring" cx="256" cy="128" r="22" fill="none" stroke="var(--accent-ink)" stroke-width="6" />
        <circle cx="256" cy="128" r="8" fill="var(--accent-ink)" />
        <rect x="170" y="20" width="20" height="40" rx="6" fill="var(--surface-2)" stroke="var(--line-strong)" stroke-width="2" />
        <path d="M180 20V6" stroke="var(--line-strong)" stroke-width="4" stroke-linecap="round" />
      </svg>
    </div>
  </div>
</section>

<section class="wrap block">
  <h2>สิ่งที่ได้</h2>
  <div class="grid three">
    {#each features as f (f.title)}
      <div class="card feature">
        <span class="ico"><Icon name={f.icon} size={22} /></span>
        <h3>{f.title}</h3>
        <p class="muted">{f.text}</p>
      </div>
    {/each}
  </div>
</section>

<section class="wrap block">
  <h2>อัปเดตล่าสุด</h2>
  <div class="card need news">
    <h3>Analog FPV 0.4.0-b3 — 24 ธันวาคม 2026 (รุ่นทดลอง)</h3>
    <p><strong>ตัดสัญญาณ VTX ของคนอื่นที่บินช่องเดียวกัน</strong></p>
    <ul>
      <li><b>ตัดสัญญาณเครื่องอื่น</b>: ถ้ามีคนเปิด VTX บนช่องเดียวกับคุณ แว่นจะพยายามรวมเสาทั้งสี่ต้นแบบที่หักล้างสัญญาณของเขา แล้วเหลือภาพของคุณไว้ น่าจะช่วยเรื่องแถบซ่าจาก Wi-Fi 5.8 GHz ได้ด้วย (ลองแค่กับสัญญาณรบกวนที่จำลองขึ้น) ต้องตั้งเสาอากาศเป็นรวมทั้งสี่ต้น เปิดตัวเลือกนี้ที่ "ตัดสัญญาณเครื่องอื่น" ในการตั้งค่าของ Analog FPV ค่าเริ่มต้นคือปิด ถ้าไม่เปิด รุ่นนี้ทำงานเหมือน 0.3.9-b5</li>
      <li><b>ภาพไหนคือของคุณ</b>: ภาพที่มาก่อน หรือตัวที่แรงกว่าถ้ามีสองเครื่องอยู่แล้วตอนเริ่ม ถ้าสัญญาณของคุณหายไปเกินหนึ่งในสี่วินาที แว่นจะแสดงภาพของอีกเครื่องแทน ตอนนั้นแถบสัญญาณบนจอจะขึ้น NO SIG สีแดง และมีเสียงเตือนถ้าเปิดไว้ เพราะภาพที่เห็นไม่ใช่ของคุณ พอได้สัญญาณของคุณอีก ภาพของคุณจะกลับมาเอง ถึงจะปิดแล้วเปิดโดรนใหม่ก็ตาม ถ้าอีกเครื่องเคยส่งพร้อมกับคุณมาก่อน</li>
      <li><b>เช็กก่อนบินขึ้นทุกครั้ง</b>: ถ้าอีกเครื่องเพิ่งเปิดตอนที่โดรนของคุณดับอยู่ เช่นตอนเปลี่ยนแบต แว่นแยกไม่ออกว่าใครเป็นใคร และอาจจำภาพของเขาเป็นของคุณ ถ้ามีคนอื่นอยู่บนช่องเดียวกัน ให้ปิดตัวเลือกนี้ไว้สองวินาทีแล้วเปิดใหม่ก่อนบินขึ้น ขณะที่โดรนของคุณอยู่ใกล้แว่น แม้ภาพของคุณจะขึ้นมาเองแล้วก็ตาม ไม่อย่างนั้นภาพอาจเปลี่ยนเป็นของเขากลางอากาศ ถ้าเห็นภาพของคุณเองแต่แถบสัญญาณขึ้น NO SIG แปลว่าแว่นจำสลับกันอยู่ ให้ทำแบบเดียวกัน <b>อย่าเปิดหรือปิดตัวเลือกนี้ตอนบินอยู่</b> เพราะภาพจะหายไปราวหนึ่งวินาทีทุกครั้งที่เปลี่ยน</li>
      <li><b>บินครั้งแรกกับรุ่นนี้</b>: ลองบนพื้นก่อน ทั้งตอนที่เปิดโดรนของคุณลำเดียว และตอนที่มี VTX อีกตัวบนช่องเดียวกัน ถ้าภาพปกติค่อยบิน ครั้งแรกให้มีคุณคนเดียวบนช่อง บินต่ำ ใกล้ตัว เหนือที่โล่ง เปิดแถบสัญญาณกับเสียงเตือนไว้ และตั้ง failsafe ให้เรียบร้อย รุ่นนี้ลองในการจำลองเท่านั้น จึงรับรองไม่ได้ว่าภาพจะไม่หาย</li>
      <li><b>ช่วยไม่ได้เมื่อ</b>: โดรนสองลำอยู่ทิศเดียวกันพอดี หรือ VTX ของเขาอยู่ใกล้แว่นจนเครื่องรับรับไม่ไหว ถ้ามีคนอื่นส่งพร้อมกันหลายเครื่อง ช่วยได้แค่บางส่วน และแว่นทำงานหนักขึ้นเพราะต้องรวมเสาเองแทนวิทยุ ภาพจึงอาจกระตุกได้</li>
      <li><b>แก้จาก 0.4.0-b2</b>: แว่นดูเส้นภาพของกล้องทั้งสองเครื่องจากสัญญาณโดยตรง จึงรู้เร็วขึ้นว่าใครเป็นใคร และจำโดรนของคุณได้หลังหายไปนาน ถ้าบินลำเดียว สัญญาณรบกวนหรือสัญญาณสะท้อนไม่ทำให้ภาพหายเป็นวินาทีอีก ในการจำลองที่สุ่มให้ยากมาก เวลาที่ภาพของคุณหายเพราะอีกเครื่องลดจากราว 19% เหลือราว 3% (ถ้าปิดตัวเลือกนี้ไว้คือราว 45%) ทั้งหมดนี้ลองในการจำลองเท่านั้น และรุ่นนี้ยังไม่มีคนนอกตรวจโค้ด</li>
      <li><b>ยังไม่รู้</b>: <b>ยังไม่เคยลองบนแว่นจริง และยังไม่เคยบิน</b> ผลที่มีมาจากการจำลองสี่เสาด้วยสัญญาณจริงที่อัดจากแว่น แว่นจริงอาจได้ผลน้อยกว่านี้หรือไม่ได้ผล ยังไม่ได้ลองกับกล้อง PAL</li>
    </ul>
    <p class="small"><b>ช่วยทดสอบ</b>: ลองบนโต๊ะก่อน เปิดโดรนของคุณให้ได้ภาพ เปิดตัวเลือกนี้ แล้วเปิด VTX อีกตัวบนช่องเดียวกัน กำลังส่งต่ำ ห่างแว่นสองสามเมตรและคนละทิศ บอก Tangzlol_FPV ว่าภาพของคุณยังอยู่ไหม และเทียบกับตอนปิดตัวเลือก อย่าใช้บินจนกว่าจะลองบนพื้นแล้ว</p>
  </div>
  <div class="card need news">
    <h3>Analog FPV 0.3.9-b5 — 23 ธันวาคม 2026 (รุ่นทดสอบ)</h3>
    <p><strong>เสียงเตือนสัญญาณ โหมดหาโดรนตก และปรับภาพเอง</strong></p>
    <ul>
      <li><b>เสียงเตือนสัญญาณ</b>: แว่นส่งเสียงเมื่อภาพ analog เริ่มอ่อน สองครั้งสั้นเมื่อใกล้สุดระยะ สามครั้งเร็วเมื่อภาพฉีก สองครั้งยาวเสียงต่ำเมื่อภาพหาย เลือกปิด เบา หรือดังได้ที่ "เสียงเตือนสัญญาณ" ในการตั้งค่าของ Analog FPV ถ้าใช้ mod Sounds และเปิด "ใช้กับทุกเสียง" ไว้ ความดังและการปิดเสียงของมันมีผลด้วย</li>
      <li><b>หาโดรนตก</b>: ดันจอยขึ้นขณะดูภาพ analog แล้วเลือก "โดรนตก" แว่นบี๊บถี่ขึ้นเมื่อสัญญาณจาก VTX แรงขึ้น และโชว์ระดับสัญญาณ ค่าที่แรงสุด กับด้านซ้าย กลาง ขวาของแว่น (เมื่อแว่นรับครบสี่เสา) แบตของโดรนต้องยังต่ออยู่และ VTX ต้องยังส่งสัญญาณ ถ้ามีคนอื่นส่งในช่องเดียวกัน อาจพาไปหาเครื่องของเขา</li>
      <li><b>ปรับภาพ</b>: ดันจอยขึ้นแล้วเลือก "ภาพ" ปรับความสว่าง คอนทราสต์ และความสดสีได้ฝั่งละ 10 ขั้น เห็นผลขณะปรับ เก็บค่าแยกได้ 4 กล้องโดยเลือกเองว่าใช้กล้องไหน และจำค่าไว้หลังปิดแว่น OSD ของโดรนเปลี่ยนตามด้วยเพราะอยู่ในภาพเดียวกัน การปรับนี้ไม่ทำให้รับสัญญาณได้ไกลขึ้น</li>
      <li><b>เปลี่ยน</b>: ถ้าปิดแว่นขณะใช้ analog แล้วเปิดใหม่ บางครั้งปุ่มเมนูไม่ตอบสนองเลยยกเว้นการดันจอยขึ้น น่าจะเป็นเพราะ analog เริ่มก่อนที่หน้าจอของ DJI จะพร้อม ตอนนี้ analog รอให้หน้าจอพร้อมก่อน จึงอาจกลับมาช้าลงได้ถึงราว 3 วินาทีหลังเปิดแว่น และรอนานสุด 30 วินาที</li>
      <li><b>ยังไม่รู้</b>: ลองทีละส่วนบนแว่นจริงบนโต๊ะแล้วใช้ได้ กับแว่น กล้อง NTSC และ VTX ชุดเดียว แต่ยังไม่ได้บินทดสอบ เสียงเตือนไม่ได้รับประกันว่าจะดังก่อนภาพหายทุกครั้ง และจังหวะกับความดังอาจต้องปรับ ถ้าปุ่มเมนูยังไม่ตอบสนองหลังเปิดแว่น ให้ปิดแล้วเปิดใหม่ และบอก Tangzlol_FPV</li>
    </ul>
    <p class="small"><b>ช่วยทดสอบ</b>: ลองเสียงเตือนบนพื้นก่อน แล้วค่อยบินใกล้ๆ และฟังว่ามาเร็วไป ช้าไป หรือเบาไป ซ่อนโดรนที่เปิด VTX ไว้แล้วลองหาด้วยเสียง ปรับภาพแล้วดูว่า OSD ยังนิ่งและค่ายังอยู่หลังปิดเปิดแว่น และลองปิดเปิดแว่นขณะใช้ analog แล้วกดปุ่มเมนู บอก Tangzlol_FPV พร้อมรุ่นกล้อง (NTSC หรือ PAL) กำลังส่งของ VTX และช่องที่ใช้</p>
  </div>
  <div class="card need news">
    <h3>Analog FPV 0.3.8 — 20 ธันวาคม 2026 (รุ่นทดสอบ)</h3>
    <p><strong>ฐานใหม่จาก tinkerglass analog 0.7.0 และวันที่ของแว่นหลังใช้ analog</strong></p>
    <ul>
      <li><b>มีอะไรใหม่</b>: mod Analog FPV ย้ายฐานไปเป็นรุ่น 0.7.0 ของ tinkerglass ต้นฉบับ ของใหม่จากต้นฉบับ: ระหว่างใช้ analog โมดูล 2.4 GHz ของแว่นถูกสั่งให้หลับแทนการกดค้างไว้ที่ reset นาฬิกาของแว่นจึงเดินต่อ สีดำของกล้อง NTSC ใช้ระดับ blanking มีตัวเลือกใหม่ "ภาพนิ่งเมื่อสัญญาณอ่อน" และจังหวะของเส้นภาพคงอยู่หลังช่วงสัญญาณรบกวน ภาษาไทยบนแว่นยังอยู่ครบ</li>
      <li><b>แก้</b>: ถ้าสั่งโมดูล 2.4 GHz ให้หลับไม่ได้และต้องกดค้างไว้ที่ reset แว่นจะตั้งวันที่กลับเข้าโมดูลเองหลังออกจาก analog (งานของรุ่น 0.3.7 ซึ่งไม่ได้ปล่อย) จอของแว่นยังเดินตามนาฬิกาของกล้อง ขยับนาฬิกาจอได้ไม่เกิน 250 ส่วนในล้าน (เดิม 100) และคืนค่าเดิมทุกครั้งที่ออกจากภาพ analog เส้นภาพที่มีสัญญาณรบกวนยังแสดงเส้นจากเฟรมก่อนแทน และยังใช้เฉพาะเสาพับสี่ต้น</li>
      <li><b>ผล</b>: tinkerglass แจ้งว่ารุ่น 0.7.0 ใช้เวลาจากเสาถึงจอน้อยลงราว 2 ms จากความหน่วงทั้งระบบตั้งแต่กล้องถึงตาที่ราว 27 ms (ตัวเลขของ tinkerglass ทั้งสองค่า) เรายังไม่ได้วัดเอง</li>
      <li><b>ยังไม่รู้</b>: รุ่น 0.3.8 บินทดสอบบนแว่นแล้ว 1 เที่ยว ราว 3 นาทีครึ่ง เมื่อ 21 ธันวาคม 2026 กับแว่น กล้อง NTSC และ VTX ชุดเดียว log ของแว่นแสดงว่าภาพจับจังหวะได้ตลอดเที่ยว และวันที่ของคลิปถูกต้อง การตั้งวันที่กลับเข้าโมดูลยังไม่เคยเห็นทำงานบนแว่นจริง (ในรอบที่ตรวจ โมดูล 2.4 GHz หลับได้ตามปกติ) และกล้อง PAL ยังไม่ได้ทดสอบ</li>
    </ul>
    <p class="small"><b>ช่วยทดสอบ</b>: ติดตั้ง Analog FPV 0.3.8 แล้วบินตามปกติ ถ้าเห็นภาพฉีก กะพริบ ภาพค้าง รู้สึกหน่วงต่างจากเดิม หรือวันที่ของแว่นผิดหลังใช้ analog บอก Tangzlol_FPV พร้อมรุ่นกล้อง (NTSC หรือ PAL) และช่องที่ใช้</p>
  </div>
  <div class="card need news">
    <h3>Analog FPV 0.3.5 — 18 ธันวาคม 2026 (รุ่นทดสอบ)</h3>
    <p><strong>ฐานใหม่จาก tinkerglass analog 0.6.0 และจอเดินตามนาฬิกาของกล้อง</strong></p>
    <ul>
      <li><b>มีอะไรใหม่</b>: mod Analog FPV ย้ายฐานไปเป็นรุ่น 0.6.0 ของ tinkerglass ต้นฉบับ ได้ของใหม่จากต้นฉบับมาด้วย เช่น Live Spectrum ในหน้าค้นหา และการแก้เรื่องการอัดวิดีโอ ภาษาไทยบนแว่นยังอยู่ครบ</li>
      <li><b>แก้</b>: จอของแว่นเดินตามนาฬิกาของกล้อง (ขยับนาฬิกาจอได้ไม่เกิน 100 ส่วนในล้าน และคืนค่าเดิมทุกครั้งที่ออกจากภาพ analog) ความหน่วงในแว่นจึงไม่ไต่ขึ้นระหว่างบินอีก เส้นภาพที่มีสัญญาณรบกวนยังแสดงเส้นจากเฟรมก่อนแทนเหมือน 0.3.3 และยังใช้เฉพาะเสาพับสี่ต้น ไม่ใช้เสาในสายคาดหัว</li>
      <li><b>ผล</b>: ความหน่วงทั้งระบบตั้งแต่กล้องถึงตาอยู่ราว 27 ms (ตัวเลขที่ tinkerglass วัดไว้) จากการบินทดสอบ ส่วนที่เกิดในแว่นนิ่งตลอดเที่ยวบินแทนการไต่ขึ้น ลดลงราว 1 ถึง 5 ms เทียบกับรุ่นก่อน ขึ้นกับว่าบินนานแค่ไหน (ประมาณจากการบินทดสอบ) และผู้บินรู้สึกว่าหน่วงน้อยลงและภาพดีขึ้น</li>
      <li><b>ยังไม่รู้</b>: ทดสอบกับแว่น กล้อง NTSC และ VTX ชุดเดียว รุ่นที่บินทดสอบยังใช้เสาในสายคาดหัวอยู่ ส่วนการปิดเสานั้นตรวจจากโค้ดแล้วแต่ยังไม่ได้บิน กล้อง PAL ยังไม่ได้ทดสอบ ตอนสัญญาณอ่อนยังมีภาพซ่าแวบเข้ามาบ้าง และถ้าท้องฟ้าสว่างมากอาจเห็นแถบภาพเก่าค้าง 1 ถึง 2 เฟรม</li>
    </ul>
    <p class="small"><b>ช่วยทดสอบ</b>: ติดตั้ง Analog FPV 0.3.5 แล้วบินตามปกติ ถ้าเห็นภาพฉีก กะพริบ ภาพค้าง หรือรู้สึกหน่วงต่างจากเดิม บอก Tangzlol_FPV พร้อมรุ่นกล้อง (NTSC หรือ PAL) และช่องที่ใช้</p>
  </div>
  <div class="card need news">
    <h3>ตรวจ firmware ก่อนติดตั้ง — 17 ธันวาคม 2026</h3>
    <ul>
      <li><b>ปัญหา</b>: แว่นบางเครื่องแจ้งว่าเป็น firmware 01.00.1600 แต่ข้างในทำงานด้วย build อื่น เช่น หลังเปิดเครื่องไม่ติดหรือชาร์จผิดปกติแล้วแว่นสลับกลับไปใช้ firmware อีกชุด mod จะใช้ไม่ได้หรือทำงานผิด</li>
      <li><b>แก้</b>: ตอนต่อแว่น เว็บนี้อ่านเลข build ของแว่นมาเทียบกับ build ของ 01.00.1600 ถ้าไม่ตรงจะขึ้นแถบเตือนทุกหน้า ให้ลง firmware 01.00.1600 ซ้ำด้วย DJI Assistant 2 ก่อนติดตั้ง mod และห้ามอัปเป็นรุ่นที่ใหม่กว่า</li>
      <li><b>ทดสอบแล้ว</b>: ด้วย test บนคอมเท่านั้น ยังไม่ได้ทดสอบกับแว่นที่ build ไม่ตรงจริง</li>
    </ul>
  </div>
  <div class="card need news">
    <h3>วันที่ของคลิปที่อัด — 16 ธันวาคม 2026 (รุ่นทดสอบ)</h3>
    <ul>
      <li><b>ปัญหา</b>: แว่นไม่มีนาฬิกาที่มีแบตเลี้ยง ปิดแล้วเปิดใหม่เวลาจะย้อนไปวันเก่าทุกครั้ง คลิปที่อัดตอนบิน analog จึงได้วันที่ผิดและปนกับคลิปเก่า (คลิปยังลง SD card ครบ ที่ DCIM/100MEDIA ชื่อ DJI_xxxx.MOV)</li>
      <li><b>แก้</b>: เว็บนี้ตั้งเวลาแว่นตามคอมทุกครั้งที่ติดตั้งหรืออัปเดต และกดตั้งเองได้ที่แท็บ "เพิ่มเติม" ส่วน tinkerglass บนแว่นจำเวลาไว้ทุกนาที เปิดแว่นครั้งต่อไปเวลาจะไม่ย้อนไปก่อนเวลานั้น</li>
      <li><b>ข้อจำกัด</b>: ช่วงที่ปิดแว่นไว้ แว่นนับไม่ได้ วันที่จึงช้ากว่าจริงเท่าเวลาที่ปิดไว้ แต่คลิปจะเรียงตามลำดับที่อัด ถ้าอยากให้ตรง เสียบคอมแล้วกดตั้งเวลาก่อนบิน</li>
      <li><b>ทดสอบแล้ว</b>: บนแว่นหนึ่งเครื่อง ตั้งเวลาแว่นย้อนไปราว 5 วันแล้วเริ่ม tinkerglass ใหม่ เวลากลับมาที่เวลาที่จำไว้ และการตั้งเวลาตามคอมได้เวลาตรง ยังไม่ได้ทดสอบกับการปิดแล้วเปิดแว่นจริง</li>
    </ul>
    <p class="small">ได้ส่วนนี้หลังอัปเดต tinkerglass จากเว็บนี้</p>
  </div>
  <div class="card need news">
    <h3>Analog FPV 0.3.3: ลดความหน่วงของภาพ analog ในแว่น</h3>
    <ul>
      <li><b>วัดก่อน</b>: แว่นบันทึกความหน่วงช่วงในแว่นลงไฟล์ radio.log ทุก 10 วินาที วัดครั้งแรกพบว่าจอเริ่มช้ากว่าเป้า และความหน่วงไต่ขึ้นเองระหว่างที่เปิดภาพ (3.8 ถึง 8 ms แล้ววนกลับ ราวทุก 11 นาที)</li>
      <li><b>แก้</b>: ตอนภาพเริ่ม ถ้าจอเริ่มช้ากว่าเป้าเกิน 0.6 ms จะเริ่มใหม่อีกครั้ง (อาจกะพริบหนึ่งครั้งก่อนขึ้นบิน) และเมื่อจอต้องตั้งใหม่ จะใช้อัตราที่วัดได้จริงแทนค่าที่คาด ไม่เพิ่ม filter และไม่แตะการรับสัญญาณ</li>
      <li><b>ผล</b>: ความหน่วงทั้งระบบตั้งแต่กล้องถึงตาอยู่ราว 27 ms (ตัวเลขที่ tinkerglass วัดไว้) รุ่นนี้ลดส่วนที่เกิดในแว่นลงราว 0.5 ms หรือราว 2% ของทั้งหมด (ประมาณจากการบินทดสอบหนึ่งเที่ยว) ภาพไม่กะพริบ และผู้บินรู้สึกว่าหน่วงน้อยลง</li>
      <li><b>ยังไม่รู้</b>: วัดจากแว่น กล้อง และ VTX ชุดเดียว ตัวเลขทั้งระบบของรุ่นนี้ยังรอวัดด้วยกล้อง slow-motion และความหน่วงยังไต่ขึ้นระหว่างบินอยู่ ซึ่งเป็นงานรอบถัดไป</li>
    </ul>
    <p class="small"><b>ช่วยทดสอบ</b>: ติดตั้ง Analog FPV แล้วบินตามปกติ ถ้าเห็นภาพฉีก กะพริบกลางบิน หรือรู้สึกหน่วงต่างจากเดิม บอก Tangzlol_FPV พร้อมรุ่นกล้องและช่องที่ใช้</p>
  </div>
</section>

<section class="wrap block">
  <div class="card need">
    <h3>รุ่นนี้ต่างจาก tinkerglass ต้นฉบับอย่างไร</h3>
    <ul>
      <li><b>ภาษาไทยบนแว่น</b>: ฟอนต์ไทย การตัดบรรทัด และคำแปลเมนูของ TinkerGlass กับ mod</li>
      <li><b>เว็บติดตั้งภาษาไทย</b> และ mod ที่ build จากโค้ดของรุ่นนี้เอง</li>
      <li><b>Analog FPV</b>: เครื่องมืออัดสัญญาณดิบสำหรับพัฒนาการรับภาพ และลดความหน่วงช่วงในแว่น (รุ่นทดสอบ)</li>
    </ul>
    <p class="small muted">พัฒนาและแก้ไขโดย Tangzlol_FPV บนฐาน tinkerglass 0.5.0 · <a href={resolve("/about")}>รายละเอียดและเครดิต</a></p>
  </div>
</section>

<section class="wrap block">
  <div class="card need">
    <h3>ใช้ Windows? โหลด Zadig ก่อน (ทำครั้งเดียว)</h3>
    <p class="muted">Windows ต้องลง driver WinUSB ให้แว่นก่อน เบราว์เซอร์จึงจะมองเห็นแว่น ใช้โปรแกรมฟรีชื่อ Zadig ไม่ต้องติดตั้ง เปิดไฟล์ได้เลย</p>
    <ol>
      <li>ดาวน์โหลด Zadig จาก <a href="https://zadig.akeo.ie" target="_blank" rel="noopener">zadig.akeo.ie</a> (ฟรี ไม่ต้องติดตั้ง เปิดไฟล์ได้เลย)</li>
      <li>เปิดแว่น เสียบ USB แล้วเปิด Zadig ไปที่เมนู <b>Options → List All Devices</b></li>
      <li>ในช่องรายการ เลือก <b>BULK Interface (Interface 4)</b> (USB ID <code>2CA3 0020 04</code>)</li>
      <li>ช่องขวาของลูกศรเลือก <b>WinUSB</b> แล้วกด <b>Install Driver</b> หรือ <b>Replace Driver</b> รอจนขึ้นว่าสำเร็จ</li>
      <li>ถอดสายแล้วเสียบใหม่ จากนั้นเปิดแอปแล้วกดเชื่อมต่อ</li>
    </ol>
    <p class="small">เลือกเฉพาะ Interface 4 เท่านั้น อย่าเปลี่ยน driver ของรายการอื่น และปิด DJI Assistant 2 ก่อนเชื่อมต่อ</p>
    <div><a class="btn primary" href="https://zadig.akeo.ie" target="_blank" rel="noopener"><Icon name="download" size={18} /> ดาวน์โหลด Zadig</a></div>
    <p class="small muted">macOS, Linux และ Android ไม่ต้องใช้ Zadig</p>
  </div>
</section>

<section class="wrap block">
  <h2>สามขั้นตอน</h2>
  <ol class="steps">
    <li><span class="n">1</span><div><h3>เชื่อมต่อ</h3><p class="muted">เปิดแว่น แล้วเสียบเข้าคอมพิวเตอร์ด้วยสาย USB-C</p></div></li>
    <li><span class="n">2</span><div><h3>ลองหรือติดตั้ง</h3><p class="muted">เลือก mod ที่ต้องการ แล้วกด "ลอง" (รันจนกว่าจะปิดแว่น) หรือ "ติดตั้ง" ใช้เวลาประมาณหนึ่งนาที</p></div></li>
    <li><span class="n">3</span><div><h3>ใช้งาน</h3><p class="muted">mod อยู่ในเมนูของแว่น อยากให้มีทุกครั้งที่เปิดแว่น เปิดสวิตช์เดียว</p></div></li>
  </ol>
</section>

<section class="wrap block">
  <h2>ออกแบบให้ปลอดภัย</h2>
  <div class="grid two">
    {#each safety as f (f.title)}
      <div class="safe">
        <span class="ico"><Icon name={f.icon} size={20} /></span>
        <div><h3>{f.title}</h3><p class="muted">{f.text}</p></div>
      </div>
    {/each}
  </div>
</section>

<section class="wrap block">
  <div class="card community">
    <div>
      <h2>ช่วยกันทดสอบ</h2>
      <p class="muted">นี่คือรุ่นทดสอบ ลองแล้วเจออะไรแปลก คำแปลตรงไหนอ่านไม่เข้าใจ หรือภาพ analog มีปัญหา บอก Tangzlol_FPV ได้เลย
        ปัญหาของรุ่นนี้โปรดอย่าแจ้งไปที่ทีม tinkerglass</p>
    </div>
    <div class="row cta">
      {#if FORK_FEEDBACK_URL}<a class="btn primary big" href={FORK_FEEDBACK_URL}>ส่ง feedback</a>{/if}
      <a class="btn big" href={FORK_SITE_URL}>tangzlol-fpv.com</a>
    </div>
  </div>
</section>

<section class="wrap block">
  <div class="card need">
    <h3>สิ่งที่ต้องมี</h3>
    <ul>
      <li>DJI Goggles 3 ที่เป็น firmware {firmware.latest} (อัปเดตด้วย DJI Fly ก่อน)</li>
      <li>Chrome หรือ Edge บนคอมพิวเตอร์ หรือ Chrome บน Android และสาย USB-C ส่วน iPhone และ iPad เชื่อมต่อไม่ได้ (iOS ไม่มี WebUSB)</li>
      <li>บน Windows: ลง driver WinUSB ให้ <b>BULK Interface (Interface 4)</b> ของแว่นหนึ่งครั้ง (ใช้ <a href="https://zadig.akeo.ie">Zadig</a>) และอย่าเปิด DJI Assistant 2 ค้างไว้</li>
    </ul>
  </div>
  <p class="small muted fine">
    การเปิด ADB เป็นการดัดแปลงอุปกรณ์ของคุณเองโดยไม่ได้รับอนุญาตจากผู้ผลิต อาจทำให้ประกันสิ้นสุด และข้อตกลงของ DJI
    อาจให้สิทธิ์ DJI ดำเนินการกับบัญชีของคุณ ใช้กับแว่นที่คุณเป็นเจ้าของเท่านั้น ซอฟต์แวร์นี้ไม่มีการรับประกันใด ๆ
  </p>
</section>

<style>
  /* a faint HUD grid that fades out towards the edges, behind the glow */
  .hero::before { content: ""; position: absolute; inset: 0; pointer-events: none;
    background-image: linear-gradient(var(--grid) 1px, transparent 1px), linear-gradient(90deg, var(--grid) 1px, transparent 1px);
    background-size: 44px 44px; -webkit-mask-image: radial-gradient(70% 90% at 70% 40%, #000, transparent 75%); mask-image: radial-gradient(70% 90% at 70% 40%, #000, transparent 75%); }
  .hero-in { position: relative; }
  .hero { position: relative; overflow: hidden; border-bottom: 1px solid var(--line);
    background: radial-gradient(55% 75% at 80% 30%, var(--hero-glow), transparent 70%), radial-gradient(45% 60% at 100% 100%, var(--hero-glow-2), transparent 70%),
      radial-gradient(40% 60% at 0% 100%, var(--hero-glow-2), transparent 70%), radial-gradient(50% 50% at 10% 0%, var(--hero-glow), transparent 70%); }
  .hero-in { display: grid; grid-template-columns: 1.15fr 0.85fr; gap: 40px; align-items: center; padding-block: 64px 56px; }
  .copy { display: grid; gap: 20px; }
  .lede { font-size: 18.5px; color: var(--muted); line-height: 1.55; }
  .cta { gap: 12px; }
  .art svg { display: block; max-width: 420px; margin-inline: auto; filter: drop-shadow(0 24px 40px var(--hero-glow)); animation: float 6s ease-in-out infinite; }
  .art :global(.lens) { filter: drop-shadow(0 0 10px var(--hero-glow)); }
  .art :global(.ring) { transform-box: fill-box; transform-origin: center; animation: pulse 3s ease-in-out infinite; }
  @keyframes float { 50% { transform: translateY(-8px); } }
  @keyframes pulse { 50% { transform: scale(1.12); opacity: 0.75; } }
  .block { padding-top: 56px; display: grid; gap: 20px; }
  /* section headings: a short gradient bar above */
  .block > h2::before { content: ""; display: block; width: 36px; height: 4px; border-radius: 4px; background: var(--grad); margin-bottom: 12px; }
  .grid { display: grid; gap: 16px; }
  .three { grid-template-columns: repeat(auto-fit, minmax(min(250px, 100%), 1fr)); }
  .two { grid-template-columns: repeat(auto-fit, minmax(min(340px, 100%), 1fr)); gap: 24px 32px; }
  .ico { display: inline-grid; place-items: center; width: 40px; height: 40px; border-radius: 11px; background: var(--accent-soft); color: var(--accent); flex: none; }
  .feature .ico { background: var(--accent) var(--grad); color: var(--accent-ink); box-shadow: var(--glow); }
  .feature { gap: 10px; transition: transform 0.2s, box-shadow 0.2s, border-color 0.2s; }
  .feature { position: relative; overflow: hidden; }
  .feature::after { content: ""; position: absolute; inset: -40% -20% auto auto; width: 160px; height: 160px; border-radius: 50%; pointer-events: none;
    background: radial-gradient(circle, var(--hero-glow), transparent 70%); opacity: 0; transition: opacity 0.3s; }
  .feature:hover { transform: translateY(-3px); box-shadow: var(--shadow-lg); border-color: color-mix(in srgb, var(--accent) 45%, var(--line)); }
  .feature:hover::after { opacity: 1; }
  .safe { padding: 14px; border-radius: var(--r-sm); border: 1px solid var(--line); background: var(--surface); transition: border-color 0.2s; }
  .safe:hover { border-color: color-mix(in srgb, var(--accent) 45%, var(--line)); }
  .steps { list-style: none; margin: 0; padding: 0; display: grid; grid-template-columns: repeat(auto-fit, minmax(min(250px, 100%), 1fr)); gap: 16px; }
  .steps li { display: flex; gap: 14px; align-items: flex-start; }
  .n { display: inline-grid; place-items: center; width: 34px; height: 34px; border-radius: 50%; background: var(--accent) var(--grad); color: var(--accent-ink); font-weight: 750; flex: none; box-shadow: var(--glow); }
  .steps h3 { margin-bottom: 4px; }
  .safe { display: flex; gap: 14px; align-items: flex-start; }
  .safe h3 { margin-bottom: 2px; }
  /* the community band: the hero's glow and grid in small, so the page ends where it began */
  .community { position: relative; overflow: hidden; display: flex; flex-wrap: wrap; gap: 20px 32px; align-items: center; justify-content: space-between;
    padding: 28px 32px; border-color: color-mix(in srgb, var(--accent) 35%, var(--line));
    background: radial-gradient(60% 120% at 100% 0%, var(--hero-glow), transparent 70%), radial-gradient(50% 120% at 0% 100%, var(--hero-glow-2), transparent 70%), var(--surface); }
  .community > div:first-child { flex: 1 1 380px; display: grid; gap: 8px; }
  .community p { max-width: 60ch; }
  ul { margin: 0; padding-left: 18px; display: grid; gap: 6px; }
  .fine { padding-top: 8px; }
  .testers { display: flex; flex-wrap: wrap; align-items: center; gap: 6px; font-size: 17px; }
  .testers b { font-size: 22px; color: var(--accent); }
  .news { border-color: color-mix(in srgb, var(--accent) 35%, var(--line)); }
  @media (max-width: 800px) {
    .hero-in { grid-template-columns: 1fr; padding-block: 36px 28px; gap: 24px; }
    .art { order: -1; }
    .art svg { max-width: 210px; }
    .block { padding-top: 40px; }
    .community { padding: 22px 20px; }
  }
</style>
