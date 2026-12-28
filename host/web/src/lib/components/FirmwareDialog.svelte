<script lang="ts">
  // The explicit "yes" for an untested firmware: at connect (before ADB is enabled over DUML)
  // or, when the connection came without that question, before the first install.
  import { app } from "#web/app.svelte.ts";
  import { platformName } from "#core/contract.ts";
  import Icon from "./Icon.svelte";
  const q = $derived(app.fwQuestion!);
</script>

<div class="scrim" role="presentation">
  <div class="card dialog" role="alertdialog" aria-labelledby="fw-title" aria-describedby="fw-body" aria-modal="true">
    <span class="ico"><Icon name="alert" size={28} /></span>
    <h2 id="fw-title">{q.fw.version ? `Firmware ${q.fw.version} ยังไม่ได้ทดสอบ` : "ระบุ firmware นี้ไม่ได้"}</h2>
    <div id="fw-body" class="stack tight">
      {#if q.fw.latest}
        <p>
          tinkerglass ทดสอบแล้วเฉพาะบน firmware <strong>{q.fw.latest}</strong> บนรุ่นอื่น mod อาจทำให้เมนูของแว่นล่ม
          (เมนูจะกลับมาเอง) และบางส่วนอาจใช้ไม่ได้
        </p>
        {#if q.fw.platform === "zv902"}
          <p><strong>ข้อควรระวัง:</strong> อย่าอัปเดตเป็น firmware 01.00.1700 ด้วย DJI Fly หรือ DJI Assistant 2 เพราะยังไม่รองรับ</p>
        {:else}
          <p><strong>ทางที่ปลอดภัย:</strong> ใช้ firmware {q.fw.latest} แล้วกลับมาใหม่</p>
        {/if}
      {:else}
        <p>
          tinkerglass ยังไม่มี firmware ของ <strong>{platformName(q.fw.platform)}</strong> ที่ทดสอบครบ mod อาจทำให้เมนูของแว่นล่ม
          (เมนูจะกลับมาเอง) และบางส่วนอาจใช้ไม่ได้
        </p>
      {/if}
      {#if q.when === "connect"}
        <p class="small muted">การทำต่อจะเปิดแค่การเข้าถึงสำหรับนักพัฒนาผ่าน USB ของแว่น อย่างอื่นไม่เปลี่ยนจนกว่าคุณจะติดตั้ง</p>
      {:else}
        <p class="small muted">ถ้า mod ทำงานผิดปกติ ปิดแล้วเปิดแว่นใหม่ เมนูปกติจะกลับมา</p>
      {/if}
    </div>
    <div class="row">
      <button class="primary" onclick={() => app.answerFirmware(false)}>หยุดแค่นี้</button>
      <button class="danger" onclick={() => app.answerFirmware(true)}>{q.when === "connect" ? "ยังไงก็ทำต่อ" : "ยังไงก็ติดตั้ง"}</button>
    </div>
  </div>
</div>

<style>
  .scrim { position: fixed; inset: 0; background: color-mix(in srgb, var(--bg) 60%, rgb(0 0 0 / 0.35)); backdrop-filter: blur(3px); display: grid; padding: 16px; z-index: 20; overflow-y: auto; }
  /* auto margins centre it and, unlike place-items, never push its top off a short screen */
  .dialog { margin: auto; max-width: 560px; box-shadow: var(--shadow-lg); border-top: 5px solid var(--warn); padding: 26px; }
  .tight { gap: 8px; }
  .ico { display: inline-grid; place-items: center; width: 52px; height: 52px; border-radius: 14px; background: var(--warn-soft); color: var(--warn); }
</style>
