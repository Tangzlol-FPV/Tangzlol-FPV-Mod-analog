<script lang="ts">
  // The risks, accepted once per browser before ADB is first enabled over DUML.
  import { onMount } from "svelte";
  import { app } from "#web/app.svelte.ts";
  import { SITE_URL, SOURCE } from "#web/site.ts";

  type Item = { mark: string; warn: boolean; label: string; detail: string };
  const risks: Item[] = [
    { mark: "!", warn: true, label: "ไม่มีการรับประกัน",
      detail: "tinkerglass เป็นซอฟต์แวร์เสรี ให้ใช้ตามสภาพที่เป็นอยู่ ไม่มีการรับประกันใดๆ (AGPL-3.0) ทดสอบกับ firmware ที่รองรับแล้ว แต่ไม่ได้ทดสอบกับแว่นทุกตัว" },
    { mark: "!", warn: true, label: "อาจกระทบประกันของ DJI",
      detail: "DJI อาจไม่รับประกันหรือไม่รับซ่อมแว่นที่ดัดแปลง ถอนการติดตั้งแล้ว tinkerglass จะถูกเอาออกจากแว่น" },
    { mark: "!", warn: true, label: "แว่นอาจเปิดไม่ติด",
      detail: "โอกาสน้อย: tinkerglass แตะเฉพาะไฟล์ของตัวเอง กลับไปใช้เมนูเดิมของ DJI เมื่อมีอะไรผิดพลาด และถ้ากด BACK รัวๆ ตั้งแต่เปิดเครื่อง (จนถึงราววินาทีที่ 25) แว่นจะเปิดแบบเดิมของ DJI แต่ก็ยังรับรองไม่ได้ว่าจะไม่มีปัญหาที่ทำให้แว่นเปิดไม่ติดเลย" },
  ];
  const steps: Item[] = [
    { mark: "1", warn: false, label: "ถอน mod อื่นออกก่อน",
      detail: "mod และเครื่องมือดัดแปลงตัวอื่นอาจชนกับ tinkerglass ถอนด้วยตัวถอนการติดตั้งของมันเองก่อน ให้แว่นกลับเป็นแบบเดิมของ DJI" },
    { mark: "2", warn: false, label: "ทดสอบบนพื้นก่อน",
      detail: "ลอง tinkerglass และ mod ใหม่ทุกตัวบนโต๊ะก่อนเอาไปบิน ปัญหาที่เกิดบนพื้นไม่เสียหาย แต่ถ้าเกิดบนฟ้าเสียหายได้" },
  ];
  let open = $state.raw<Item | null>(null);
  let dlg = $state<HTMLDialogElement>();
  // showModal() contains focus, makes the page inert and restores focus on close; leaving the page cancels
  onMount(() => {
    dlg?.showModal();
    return () => app.answerRisks(false);
  });
</script>

{#snippet list(items: Item[])}
  <ul class="items">
    {#each items as item (item.label)}
      <li>
        <button class="item" class:on={open === item} aria-expanded={open === item} aria-controls="risk-detail"
          onclick={() => { open = open === item ? null : item; }}>
          <span class="i" class:warn={item.warn} aria-hidden={item.warn}>{item.mark}</span><span class="label">{item.label}</span>
        </button>
      </li>
    {/each}
  </ul>
{/snippet}

<dialog bind:this={dlg} class="card dialog" role="alertdialog" aria-labelledby="risk-title" aria-describedby="risk-body" data-testid="risk-dialog"
  oncancel={(e) => { e.preventDefault(); app.answerRisks(false); }}>
    <header>
      <svg class="mark" viewBox="66 132 380 248" aria-hidden="true"><defs><linearGradient id="risk-mark" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="var(--accent)"/><stop offset="1" stop-color="var(--accent-2)"/></linearGradient></defs><circle class="left" cx="190" cy="256" r="104" fill="none" stroke="url(#risk-mark)" stroke-width="40"/><circle class="dot" cx="190" cy="256" r="38" fill="var(--accent)"/><circle class="right" cx="322" cy="256" r="104" fill="none" stroke="url(#risk-mark)" stroke-width="40" opacity="0.45"/></svg>
      <h2 id="risk-title">ก่อนทำต่อ</h2>
      <p class="muted">tinkerglass เป็นซอฟต์แวร์เสรีแบบเปิดซอร์สที่ดัดแปลงแว่นของคุณ</p>
    </header>
    <div id="risk-body" class="lists">
      {@render list(risks)}
      {@render list(steps)}
    </div>
    {#if open}<p id="risk-detail" class="detail small" class:warn={open.warn}>{open.detail}</p>{/if}
    {#if SOURCE === "preview"}
      <p class="note warn small dev"><span>This is a development build. Not a developer? Please use the tested release on <a href={SITE_URL}>tinkerglass.org</a>.</span></p>
    {/if}
    <p class="small muted foot">เมื่อทำต่อ เว็บจะเปิดสิทธิ์นักพัฒนาและโปรแกรมช่วยชั่วคราวจนกว่าจะปิดแว่น ยังไม่ได้ติดตั้งอะไร</p>
    <div class="row actions">
      <button class="primary" onclick={() => app.answerRisks(true)}>เข้าใจแล้ว ทำต่อ</button>
      <button onclick={() => app.answerRisks(false)}>ยกเลิก</button>
    </div>
</dialog>

<style>
  dialog::backdrop { background: color-mix(in srgb, var(--bg) 60%, rgb(0 0 0 / 0.35)); backdrop-filter: blur(3px); }
  .dialog { margin: auto; width: min(520px, calc(100% - 32px)); max-height: calc(100dvh - 32px); overflow-y: auto; color: inherit; box-shadow: var(--shadow-lg); border-top: 5px solid var(--warn); padding: 28px; gap: 18px; }
  .dialog[open] { display: grid; }
  header { display: grid; justify-items: center; gap: 6px; text-align: center; text-wrap: balance; }
  h2 { margin: 4px 0 0; }
  p { margin: 0; }

  /* the logo assembles once: the right ring slides in to meet the left one */
  .mark { width: 96px; height: 62px; overflow: visible; }
  .right { animation: join 700ms cubic-bezier(0.2, 0.8, 0.2, 1) 150ms both; }
  .dot { transform-box: fill-box; transform-origin: center; animation: pop 400ms ease-out 650ms both; }
  @keyframes join { from { transform: translateX(150px); opacity: 0; } to { transform: none; opacity: 0.45; } }
  @keyframes pop { from { transform: scale(0); } 70% { transform: scale(1.2); } to { transform: none; } }
  @media (prefers-reduced-motion: reduce) { .right, .dot { animation: none; } }

  /* the risks and the user's two steps, side by side */
  .lists { display: grid; grid-template-columns: max-content max-content; justify-content: center; gap: 10px 40px; }
  @media (max-width: 520px) { .lists { grid-template-columns: max-content; } }
  .items { list-style: none; margin: 0; padding: 0; display: grid; gap: 10px; align-content: start; font-weight: 600; }
  .item { display: inline-flex; align-items: center; gap: 8px; padding: 0; min-height: 0; border: 0; background: none; color: inherit; font: inherit; text-align: left; cursor: pointer; }
  .item .label { text-decoration: underline dotted color-mix(in srgb, var(--muted) 60%, transparent); text-underline-offset: 4px; }
  .item:hover:not(:disabled) { color: var(--accent); }
  .item.on .label { text-decoration: underline solid; }
  .detail { padding: 10px 14px; border-radius: var(--r-sm); background: var(--accent-soft); }
  .detail.warn { background: var(--warn-soft); }
  .i { display: inline-grid; place-items: center; width: 24px; height: 24px; border-radius: 50%; background: var(--accent-soft); color: var(--accent); font-size: 13px; font-weight: 700; }
  .i.warn { background: var(--warn-soft); color: var(--warn); }
  .foot, .dev { text-align: center; }
  .actions { justify-content: center; }
</style>
