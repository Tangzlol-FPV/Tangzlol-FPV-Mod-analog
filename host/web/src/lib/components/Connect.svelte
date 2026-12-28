<script lang="ts">
  // Start: connect the goggles. One button; the stages show while it works, and a second
  // click is asked for only when the browser needs a fresh permission for the ADB device.
  import { app, type ConnectStage } from "#web/app.svelte.ts";
  import { resolve } from "$app/paths";
  import Icon from "./Icon.svelte";
  import UsbClaimNote from "./UsbClaimNote.svelte";

  const ua = typeof navigator !== "undefined" ? navigator.userAgent : "";
  const mobile = /iPhone|iPad|iPod|Android/.test(ua);
  const windows = /Windows/.test(ua);
  const stages: [ConnectStage, string][] = [
    ["usb", "กำลังเปิดการเข้าถึง USB ของแว่น"],
    ["waiting", "รอแว่นเชื่อมต่อกลับมา"],
    ["reading", "กำลังอ่านสิ่งที่ติดตั้งอยู่บนแว่น"],
  ];
  const at = $derived(stages.findIndex(([k]) => k === app.stage));
  const connecting = $derived(app.screen === "connecting");
</script>

<div class="connect card">
  <div class="head">
    <span class="badge"><Icon name="goggles" size={30} /></span>
    <div class="stack tight">
      <span class="eyebrow">เริ่มต้น</span>
      <h2>{app.needClick ? "กดอีกหนึ่งครั้ง" : connecting ? "กำลังเชื่อมต่อ…" : "เชื่อมต่อแว่นของคุณ"}</h2>
    </div>
  </div>

  {#if app.disconnected && !connecting && !app.needClick}
    <div class="note info" role="status">
      <Icon name="unlink" />
      <strong>ตัดการเชื่อมต่อแล้ว</strong>
      <span>หน้านี้ปล่อยการเชื่อมต่อ USB แล้วเท่านั้น ไม่มีอะไรบนแว่นเปลี่ยน: mod การเริ่มเองตอนเปิดแว่น และการตั้งค่าทั้งหมดยังเหมือนเดิม
        โปรแกรมอื่น (adb, tg, eyepiece-pc) ใช้การเชื่อมต่อได้แล้ว เชื่อมต่อใหม่ได้ทุกเมื่อ</span>
    </div>
  {/if}

  {#if app.noneChosen && !connecting}
    <div class="note info" role="status">
      <Icon name="info" />
      <strong>ยังไม่ได้เลือกแว่น</strong>
      <span>ไม่เห็นแว่นในรายการ? ดูว่าเปิดแว่นแล้วและเสียบด้วยสายข้อมูล USB ที่ใช้ได้ (ดูด้านล่าง) แล้วลองอีกครั้ง</span>
    </div>
  {/if}

  {#if app.needClick}
    <p>แว่นเริ่มการเชื่อมต่อ USB ใหม่ในอีกโหมดหนึ่ง กดปุ่มด้านล่างแล้วเลือกแว่นในรายการอีกครั้ง
      (ชื่อที่แสดงอาจต่างจากเดิม)</p>
  {:else if connecting}
    <ol class="stages" aria-live="polite">
      {#each stages as [key, label], i (key)}
        <li class:done={i < at} class:now={i === at}>
          <span class="mark">{#if i < at}<Icon name="check" size={14} />{/if}</span>{label}
        </li>
      {/each}
    </ol>
  {:else}
    <ol class="how">
      <li>เปิดแว่น แล้วรอจนเมนูขึ้น</li>
      <li>เสียบแว่นเข้า{mobile ? "โทรศัพท์" : "คอมพิวเตอร์"}เครื่องนี้ด้วยสาย USB-C</li>
      <li>กด "เชื่อมต่อ" แล้วเลือกแว่นในรายการ</li>
    </ol>
  {/if}

  <div class="row">
    {#if app.needClick}
      <button class="primary big" onclick={app.pickDevice} disabled={!!app.busy}><Icon name="plug" /> เลือกแว่น</button>
    {:else}
      <button class="primary big" onclick={app.connect} disabled={!!app.busy}>
        <Icon name="plug" /> {connecting ? "กำลังเชื่อมต่อ…" : "เชื่อมต่อ"}
      </button>
    {/if}
  </div>

  {#if app.claimError !== null && !connecting}<UsbClaimNote />{/if}

  {#if !connecting}
    <div class="help">
      {#if windows && app.claimError === null}
        <div class="zadig">
          <strong>ใช้ Windows ครั้งแรก? ต้องลง driver ด้วย Zadig ก่อน (ทำครั้งเดียว)</strong>
          <p class="small">ถ้ายังไม่ลง จะไม่เห็นแว่นในรายการตอนกดเชื่อมต่อ</p>
          <div><a class="btn primary" href="https://zadig.akeo.ie" target="_blank" rel="noopener"><Icon name="download" size={18} /> ดาวน์โหลด Zadig</a></div>
          <details>
            <summary>วิธีลง driver ด้วย Zadig ทีละขั้น</summary>
      <ol>
              <li>ดาวน์โหลด Zadig จาก <a href="https://zadig.akeo.ie" target="_blank" rel="noopener">zadig.akeo.ie</a> (ฟรี ไม่ต้องติดตั้ง เปิดไฟล์ได้เลย)</li>
              <li>เปิดแว่น เสียบ USB แล้วเปิด Zadig ไปที่เมนู <b>Options → List All Devices</b></li>
              <li>ในช่องรายการ เลือก <b>BULK Interface (Interface 4)</b> (USB ID <code>2CA3 0020 04</code>)</li>
              <li>ช่องขวาของลูกศรเลือก <b>WinUSB</b> แล้วกด <b>Install Driver</b> หรือ <b>Replace Driver</b> รอจนขึ้นว่าสำเร็จ</li>
              <li>ถอดสายแล้วเสียบใหม่ จากนั้นโหลดหน้านี้ใหม่</li>
            </ol>
            <p class="small">เลือกเฉพาะ Interface 4 เท่านั้น อย่าเปลี่ยน driver ของรายการอื่น และปิด DJI Assistant 2 ก่อนเชื่อมต่อ</p>
          </details>
        </div>
      {/if}
      <details open={app.noneChosen}>
        <summary>สาย USB: แบบ USB-A ไป USB-C ใช้ได้แน่นอนที่สุด</summary>
        <p class="small">ช่อง USB-C เป็นได้ทั้งสองฝั่ง ถ้าใช้สาย USB-C ไป USB-C แว่นอาจกลายเป็นฝั่งหลัก
          และ{mobile ? "มือถือ" : "คอมพิวเตอร์"}เครื่องนี้กลายเป็นอุปกรณ์แทน แว่นจึงไม่ขึ้นในรายการ สายข้อมูล USB-A ไป USB-C
          (ไม่ใช่สายชาร์จอย่างเดียว) ไม่เจอปัญหานี้ เพราะฝั่ง USB-A เป็นฝั่งหลักเสมอ</p>
        {#if mobile}
          <p class="small">เสียบหัว USB-A เข้ามือถือผ่านตัวแปลง USB-C (OTG) ที่มีช่อง USB-A</p>
        {:else}
          <p class="small">คอมพิวเตอร์มีแต่ช่อง USB-C? ใช้ตัวแปลง USB-C ที่มีช่อง USB-A แล้วเสียบหัว USB-A ของสายเข้าไป</p>
          <p class="small">มีแต่สาย USB-C ไป USB-C? เปิด <b>OTG Wired Connection</b> บนแว่นที่
            Settings → About แล้วปิดกลับก่อนบิน</p>
        {/if}
        <p class="small">ช่องของ Goggles 3 เป็น USB 2.0 สายที่เร็วกว่า (USB 3 ตั้งแต่ 5 Gbit/s) จึงไม่ช่วยให้เร็วขึ้น</p>
      </details>
      {#if !mobile && app.claimError === null}
        <details>
          <summary>Windows: ไม่เห็นแว่นในรายการ หรือ ADB ของแว่นไม่ตอบ</summary>
          <p class="small">ลง driver WinUSB หนึ่งครั้ง: เปิด <a href="https://zadig.akeo.ie">Zadig</a> ไปที่ Options → List All Devices เลือก
            <b>BULK Interface (Interface 4)</b> (USB ID 2CA3 0020 04) เลือก WinUSB แล้วกด Install หรือ Replace Driver ต้องทำเฉพาะ Interface 4 เท่านั้น
            จากนั้นถอดแล้วเสียบแว่นใหม่ และโหลดหน้านี้ใหม่</p>
          <p class="small">กดเชื่อมต่อแล้วยังไม่เห็น? ปิดโปรแกรมอื่นที่ใช้แว่นอยู่ เช่น DJI Assistant 2 หรือ <code>adb</code> ที่ค้างอยู่
            (<code>adb kill-server</code>): บน Windows ใช้แว่นได้ทีละโปรแกรมเท่านั้น</p>
          <p class="small">หลังติดตั้งแล้ว ถ้าจะอัปเดต เพิ่มหรือลบ mod หรือเปิดเริ่มเองตอนเปิดแว่น แล้วขึ้นว่า ADB ของแว่นไม่ตอบ
            หรือหน้านี้บอกว่า mod หยุดทั้งที่แว่นยังมีเมนู mod: ถอดสายแว่นแล้วเสียบใหม่ กดเชื่อมต่อ แล้วทำขั้นตอนนั้นอีกครั้ง
            ไม่มีอะไรบนแว่นเสียหายจากอาการนี้</p>
        </details>
        <details>
          <summary>Linux: permission denied หรือเชื่อมต่อแว่นไม่ได้</summary>
          <p class="small">รันสองคำสั่งนี้ แล้วถอดและเสียบแว่นใหม่:</p>
          <pre class="cmd">echo 'SUBSYSTEM=="usb", ATTR&#123;idVendor&#125;=="2ca3", MODE="0660", TAG+="uaccess"' | sudo tee /etc/udev/rules.d/51-dji-goggles.rules
sudo udevadm control --reload</pre>
        </details>
      {/if}
      <details>
        <summary>การเชื่อมต่อทำอะไรกับแว่น?</summary>
        <p class="small">เปิดการเข้าถึงสำหรับนักพัฒนาผ่าน USB (ADB) ของแว่น แบบเดียวกับที่เครื่องมือของ DJI ทำ แล้วอ่านว่ามีอะไรติดตั้งอยู่
          ไม่มีอะไรบนแว่นเปลี่ยนจนกว่าคุณจะกดลองหรือติดตั้ง ปิดแล้วเปิดแว่นใหม่ การเข้าถึงนี้จะปิดไปเอง</p>
      </details>
      <p class="small muted">เชื่อมต่อไม่ได้ หรืออยากเก็บ log และดูว่ามี mod อื่นอยู่ไหม?
        <a href={resolve("/app/diagnostics")}>เปิดหน้าตรวจหาปัญหา</a></p>
    </div>
  {/if}

  {#if app.lines.length && (app.needClick || app.error)}
    <details><summary>รายละเอียด</summary><pre class="log">{app.lines.join("\n")}</pre></details>
  {/if}
</div>

<style>
  .connect { max-width: 620px; margin-inline: auto; width: 100%; padding: 28px; gap: 18px; }
  .head { display: flex; gap: 16px; align-items: center; }
  .badge { display: inline-grid; place-items: center; width: 58px; height: 58px; border-radius: 16px; background: var(--accent-soft); color: var(--accent); flex: none; }
  .tight { gap: 4px; }
  .how { margin: 0; padding-left: 22px; display: grid; gap: 6px; color: var(--muted); }
  .how li::marker { color: var(--accent); font-weight: 700; }
  .stages { list-style: none; margin: 0; padding: 0; display: grid; gap: 10px; color: var(--muted); }
  .stages li { display: flex; gap: 12px; align-items: center; }
  .mark { width: 22px; height: 22px; border-radius: 50%; border: 2px solid var(--line-strong); display: inline-grid; place-items: center; flex: none; }
  .done { color: var(--ink); }
  .done .mark { background: var(--ok); border-color: var(--ok); color: var(--surface); }
  .now { color: var(--ink); font-weight: 620; }
  .now .mark { border-color: var(--accent); border-top-color: transparent; animation: spin 0.9s linear infinite; }
  @keyframes spin { to { transform: rotate(360deg); } }
  .help { display: grid; gap: 4px; border-top: 1px solid var(--line); padding-top: 12px; }
  .help p { padding: 6px 0 4px; }
  .zadig { display: grid; gap: 6px; padding: 12px 14px; margin-bottom: 8px; border: 1px solid var(--line-strong); border-radius: var(--r-sm); background: var(--warn-soft); }
  .zadig ol { padding-left: 20px; display: grid; gap: 4px; font-size: 13.5px; }
  .cmd { margin: 6px 0 2px; padding: 8px 10px; border: 1px solid var(--line); border-radius: 8px; background: var(--surface-2); font-size: 12px; line-height: 1.5; white-space: pre-wrap; overflow-wrap: anywhere; max-width: 100%; }
  @media (max-width: 600px) { .connect { padding: 20px; } .connect .big { width: 100%; } }
</style>
