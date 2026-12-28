<script lang="ts">
  // Why the browser could not claim the goggles' USB interface, and what to do about it.
  import { app } from "#web/app.svelte.ts";
  import Icon from "./Icon.svelte";

  const ua = typeof navigator !== "undefined" ? navigator.userAgent : "";
  const mobile = /iPhone|iPad|iPod|Android/.test(ua);
  let { scroll = false, reason = undefined, ondismiss = undefined }: { scroll?: boolean; reason?: string | null; ondismiss?: () => void } = $props();
  const detail = $derived(reason === undefined ? app.claimError : reason);
  const dismiss = () => (ondismiss ? ondismiss() : (app.claimError = null));
  let note = $state<HTMLElement>();
  $effect(() => { if (scroll) note?.scrollIntoView({ block: "center", behavior: "smooth" }); });
</script>

<div class="note bad" role="alert" bind:this={note}>
  <Icon name="alert" />
  <strong>เข้าถึงแว่นผ่าน USB ไม่ได้</strong>
  {#if detail}<span class="small muted">{detail}</span>{/if}
  <ul class="claim-list small">
    {#if !mobile}
      <li><strong>Windows:</strong> Interface 4 ต้องใช้ driver <b>WinUSB</b> เปิด <a href="https://zadig.akeo.ie" target="_blank" rel="noopener">Zadig</a>
        ไปที่ <b>Options → List All Devices</b> เลือก <b>BULK Interface (Interface 4)</b> (<code>2CA3 0020 04</code>) เลือก <b>WinUSB</b> กด <b>Replace Driver</b> แล้วถอดและเสียบแว่นใหม่
        และปิด DJI Assistant, <code>adb</code> ที่ค้างอยู่ (<code>adb kill-server</code>) หรือแท็บอื่นที่ใช้แว่นอยู่ด้วย</li>
      <li><strong>Linux:</strong> รันสองคำสั่งนี้ แล้วถอดและเสียบแว่นใหม่:
        <pre class="cmd">echo 'SUBSYSTEM=="usb", ATTR&#123;idVendor&#125;=="2ca3", MODE="0660", TAG+="uaccess"' | sudo tee /etc/udev/rules.d/51-dji-goggles.rules
sudo udevadm control --reload</pre></li>
    {:else}
      <li>อาจมีแอปอื่นบนโทรศัพท์เครื่องนี้ใช้การเชื่อมต่อ USB อยู่ หรือการเข้าถึง USB ถูกปฏิเสธ ถอดแล้วเสียบแว่นใหม่ แล้วลองอีกครั้ง</li>
    {/if}
  </ul>
  <div class="row"><button class="small" onclick={dismiss}><Icon name="close" size={16} /> ปิดข้อความ</button></div>
</div>

<style>
  .claim-list { margin: 4px 0 0; padding-left: 18px; display: grid; gap: 6px; min-width: 0; }
  .claim-list li { min-width: 0; }
  .cmd { margin: 6px 0 2px; padding: 8px 10px; border: 1px solid var(--line); border-radius: 8px; background: var(--surface-2); font-size: 12px; line-height: 1.5; white-space: pre-wrap; overflow-wrap: anywhere; max-width: 100%; }
</style>
