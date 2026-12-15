<script lang="ts">
  import { FORK_NAME, FORK_REPO_URL, FORK_SITE_URL, REPO_URL, SITE_URL, VERSION } from "#web/site.ts";
</script>

<svelte:head><title>{FORK_NAME} — เกี่ยวกับ</title></svelte:head>

<section class="wrap stack page">
  <h1>เกี่ยวกับ</h1>
  <p>
    <strong>{FORK_NAME}</strong> (รุ่น {VERSION}) เป็นรุ่นที่ <a href={FORK_SITE_URL}>Tangzlol_FPV</a> ดัดแปลงจาก
    <a href={SITE_URL}>tinkerglass</a> ซึ่งเป็นแพลตฟอร์ม mod สำหรับ DJI Goggles 3: ติดตั้งโมดูลเล็ก ๆ ไว้ข้างซอฟต์แวร์เดิมของแว่น
    สั่งให้ทำงาน และคืนแว่นกลับสู่สภาพเดิมได้เมื่อต้องการ
  </p>
  <p class="small muted">รุ่นนี้ไม่ได้ทำหรือรับรองโดยผู้ดูแล tinkerglass ปัญหาของรุ่นนี้โปรดแจ้ง Tangzlol_FPV</p>

  <h2>รุ่นนี้ต่างจาก tinkerglass ต้นฉบับอย่างไร</h2>
  <p>สิ่งที่ Tangzlol_FPV พัฒนาและแก้ไขเพิ่ม (ฐานคือ tinkerglass 0.5.0):</p>
  <ul>
    <li><strong>ภาษาไทยบนแว่น</strong> — เพิ่มฟอนต์ Noto Sans Thai การวางสระและวรรณยุกต์ การตัดบรรทัดภาษาไทย
      และคำแปลของเมนู TinkerGlass กับเมนูของ mod เลือกภาษาได้ในหน้าตั้งค่าบนแว่น</li>
    <li><strong>เว็บติดตั้งภาษาไทย</strong> — หน้าเว็บนี้ทั้งหมด พร้อม mod ที่ build จากโค้ดของรุ่นนี้เอง (จึงมีภาษาไทยครบ)</li>
    <li><strong>Analog FPV: เครื่องมืออัดสัญญาณดิบ</strong> — อัดสัญญาณที่วิทยุของแว่นรับได้ลง SD card เพื่อนำไปวิเคราะห์และปรับปรุงการรับภาพบน PC
      (สำหรับนักพัฒนา ผู้ใช้ทั่วไปไม่ต้องใช้) และแก้ตัวเล่นไฟล์อัดให้อ่านรูปแบบสี่เสาได้ถูกต้อง</li>
    <li><strong>กำลังพัฒนา</strong> — ลดความหน่วงและปรับปรุงการรับภาพ analog</li>
  </ul>
  <p class="small muted">ส่วนอื่นทั้งหมด รวมถึงตัวรับภาพ analog เอง เป็นผลงานของทีม tinkerglass และผู้พัฒนา mod แต่ละตัว
    รายการแก้ไขทั้งหมดดูได้จากประวัติของซอร์สโค้ด</p>

  <h2>เครดิต</h2>
  <p>รุ่นนี้ดัดแปลงจาก <a href={REPO_URL}>tinkerglass</a> โดย Zuim และผู้ร่วมพัฒนา tinkerglass
    mod Analog FPV เป็นผลงานของ MacieGx, yi5, LAP87 และผู้ร่วมพัฒนา</p>
  <p>tinkerglass พัฒนาต่อจากสองโครงการของ grom-labs (tinkerglass is based on two projects by grom-labs):</p>
  <ul>
    <li><strong>toolya</strong> — <a href="https://toolya.dev">https://toolya.dev</a>, by grom-labs (AGPL-3.0)</li>
    <li><strong>natartos</strong>, by grom-labs (AGPL-3.0)</li>
  </ul>
  <p class="small muted">ประกาศลิขสิทธิ์ของทุกโครงการเก็บไว้ในไฟล์ NOTICE ที่มากับซอร์สโค้ด ส่วนไลบรารีและฟอนต์ที่ใช้
    (รวม Noto Sans Thai, SIL Open Font License) อยู่ใน THIRD-PARTY-NOTICES พร้อมสัญญาอนุญาต</p>

  <h2>สัญญาอนุญาต</h2>
  <p>
    ซอฟต์แวร์นี้เป็นซอฟต์แวร์เสรี คุณแจกจ่ายต่อหรือแก้ไขได้ภายใต้ GNU Affero General Public License รุ่น 3 หรือรุ่นที่ใหม่กว่า
    <strong>ไม่มีการรับประกันใด ๆ</strong> เท่าที่กฎหมายอนุญาต ดูรายละเอียดที่
    <a href="https://www.gnu.org/licenses/agpl-3.0.html">GNU AGPL</a>
  </p>
  <p>
    ซอร์สโค้ดของรุ่นนี้: {#if FORK_REPO_URL}<a href={FORK_REPO_URL}>{FORK_REPO_URL}</a>{:else}กำลังเตรียมเผยแพร่ ติดต่อ Tangzlol_FPV เพื่อขอรับได้{/if}
    · ซอร์สโค้ดต้นฉบับ: <a href={REPO_URL}>{REPO_URL}</a>
  </p>

  <h2>เครื่องหมายการค้า</h2>
  <p class="small muted">ไม่มีส่วนเกี่ยวข้อง ไม่ได้รับอนุญาต และไม่ได้รับการรับรองจาก DJI ชื่อ DJI, Goggles 3 และชื่อผลิตภัณฑ์ที่เกี่ยวข้อง
    เป็นเครื่องหมายการค้าของ SZ DJI Technology Co., Ltd.</p>
</section>
