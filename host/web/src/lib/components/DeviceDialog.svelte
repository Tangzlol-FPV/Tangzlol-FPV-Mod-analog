<script lang="ts">
  // The explicit "yes" for a device whose handshake names no goggles we know, before ADB is
  // enabled over DUML. Apart from the firmware question: a tested version says nothing about the model.
  import { onMount } from "svelte";
  import { app } from "#web/app.svelte.ts";
  import { platformName } from "#core/contract.ts";
  import Icon from "./Icon.svelte";
  const q = $derived(app.deviceQuestion!);
  let dlg = $state<HTMLDialogElement>();
  let stop = $state<HTMLButtonElement>();
  // showModal() contains focus and makes the page inert; leaving the page or Escape answers as "Stop
  // here". An answer removes the dialog without close(), which would put the focus back: done here
  onMount(() => {
    const back = document.activeElement instanceof HTMLElement ? document.activeElement : null;
    dlg?.showModal();
    stop?.focus();
    return () => {
      app.answerDevice(false);
      back?.focus();
      // Connect is disabled while its connect runs, and may be gone: the page's content instead
      if (document.activeElement !== back) {
        const main = document.querySelector("main");
        if (main) { main.tabIndex = -1; main.focus({ preventScroll: true }); }
      }
    };
  });
</script>

<dialog bind:this={dlg} class="card dialog" role="alertdialog" aria-labelledby="dev-title" aria-describedby="dev-body"
  oncancel={(e) => { e.preventDefault(); app.answerDevice(false); }}>
    <span class="ico"><Icon name="alert" size={28} /></span>
    <h2 id="dev-title">ไม่รู้จักอุปกรณ์นี้</h2>
    <div id="dev-body" class="stack tight">
      <p>
        {#if q.id.raw}อุปกรณ์แจ้งว่าเป็น <strong>{q.id.raw}</strong> ซึ่งไม่ใช่รุ่นที่ tinkerglass รู้จัก{:else}อุปกรณ์ไม่ได้แจ้งว่าเป็นรุ่นอะไร{/if}
        ถ้าทำต่อ เว็บจะถือว่าเป็น <strong>{platformName(q.id.assumedPlatform)}</strong> แล้วส่งคำสั่งเปิดสิทธิ์นักพัฒนาของรุ่นนั้นไปให้
        ถ้าเป็นอุปกรณ์อื่น ยังไม่มีใครทดสอบว่าจะเกิดอะไรขึ้น
      </p>
      <p><strong>ทางที่ปลอดภัย:</strong> หยุดตรงนี้ แล้วดูว่าเลือกแว่นอยู่ ไม่ใช่โดรนหรือรีโมต</p>
      <p class="small muted">ตอนนี้อ่านแค่ว่าเป็นอุปกรณ์อะไร ยังไม่ได้เปลี่ยนอะไร</p>
    </div>
    <div class="row">
      <button class="primary" bind:this={stop} onclick={() => app.answerDevice(false)}>หยุดตรงนี้</button>
      <button class="danger" onclick={() => app.answerDevice(true)}>ทำต่อ</button>
    </div>
</dialog>

<style>
  dialog::backdrop { background: color-mix(in srgb, var(--bg) 60%, rgb(0 0 0 / 0.35)); backdrop-filter: blur(3px); }
  .dialog { margin: auto; width: min(560px, calc(100% - 32px)); max-height: calc(100dvh - 32px); overflow-y: auto; color: inherit; box-shadow: var(--shadow-lg); border-top: 5px solid var(--warn); padding: 26px; }
  .dialog[open] { display: grid; }
  .tight { gap: 8px; }
  .ico { display: inline-grid; place-items: center; width: 52px; height: 52px; border-radius: 14px; background: var(--warn-soft); color: var(--warn); }
</style>
