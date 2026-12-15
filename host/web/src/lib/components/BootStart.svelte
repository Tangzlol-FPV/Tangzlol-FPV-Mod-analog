<script lang="ts">
  // "Start automatically at power-on": the one switch that makes the mods persistent, with
  // when it turns itself off, the last boot and the failed-start counter. The text is
  // host/core's (the CLI prints the same). It sits inside the status card ("Mods are running").
  import { goto } from "$app/navigation";
  import { resolve } from "$app/paths";
  import { app } from "#web/app.svelte.ts";
  import { lastBoot, stateUnreadable } from "#core/bootstart.ts";
  import { bootStartNoteTh, bootStartPauseTh, lastBootTextTh } from "#web/core-th.ts";
  import Icon from "./Icon.svelte";

  const note = bootStartNoteTh();
  const s = $derived(app.status);
  const bs = $derived(app.bootState);
  const pause = $derived(bootStartPauseTh(s));
  const lb = $derived(lastBoot(s));
  const ram = $derived(!!s?.ram);
  const fmt = (d: Date) => d.toLocaleString(undefined, { dateStyle: "medium", timeStyle: "short" });
  let more = $state(false);
  // a try can't start at power-on (a restart ends it): offer what makes it possible instead
  const keep = () => { app.screen = "install"; void goto(resolve("/app/install")); };
</script>

{#if ram}
<div class="boot">
  <div class="row between top">
    <div class="title">
      <span class="ico"><Icon name="power" size={22} /></span>
      <div class="stack tight">
        <h3>ติดตั้งชั่วคราว</h3>
        <span class="small muted">ทำงานจนกว่าจะปิดแล้วเปิดแว่นใหม่ ติดตั้งถาวรก่อน แล้วจึงตั้งให้เริ่มเองตอนเปิดแว่นได้</span>
      </div>
    </div>
    <button class="primary" onclick={keep} disabled={!!app.busy}><Icon name="download" size={18} /> ติดตั้งถาวร</button>
  </div>
</div>
{:else}
<div class="boot" class:on={bs === "on"}>
  <div class="row between top">
    <div class="title">
      <span class="ico"><Icon name="power" size={22} /></span>
      <div class="stack tight">
        <h3>เริ่มเองตอนเปิดแว่น</h3>
        <span class="small muted">
          {#if bs === "unavailable"}ทำไม่ได้บน firmware {app.fw?.version ?? "ไม่ทราบรุ่น"}: ต้องเริ่ม mod จากแอปนี้ทุกครั้งหลังเปิดแว่น
          {:else if bs === "on"}เปิดอยู่: {note.what}
          {:else if bs === "unknown"}ไม่ทราบ: แว่นไม่ให้การเชื่อมต่อนี้อ่านค่า ({stateUnreadable(s)})
          {:else if bs === "paused"}ปิดตัวเองไปแล้ว และจะปิดอยู่จนกว่าคุณจะเปิดอีกครั้ง
          {:else}ปิดอยู่: หลังปิดแว่น แว่นจะเริ่มตามปกติโดยไม่มี mod จนกว่าคุณจะเริ่ม mod จากหน้านี้{/if}
        </span>
      </div>
    </div>
    {#if bs !== "unavailable" && bs !== "unknown"}
      <label class="switch">
        <span class="sr">เริ่มเองอัตโนมัติตอนเปิดแว่น</span>
        <input type="checkbox" role="switch" id="boot-start" checked={bs === "on"} disabled={!!app.busy && !(app.finalCheck && bs === "on")}
          onchange={(e) => app.bootStart(e.currentTarget.checked)} />
      </label>
    {/if}
  </div>

  {#if bs === "paused"}
    <div class="note warn">
      <Icon name="alert" />
      <strong>ปิดตัวเองไปแล้ว: {pause}</strong>
      <span>ตรวจว่า mod ทำงานปกติแล้วค่อยเปิดอีกครั้ง</span>
      <div><button class="primary" onclick={() => app.bootStart(true)} disabled={!!app.busy}>เปิดอีกครั้ง</button></div>
    </div>
  {/if}

  {#if bs !== "unavailable" && bs !== "unknown"}
    {#if lb || (s?.armed && s.attempts > 0)}
      <div class="facts">
        {#if lb}
          <div><span class="k">การเปิดแว่นครั้งล่าสุด</span><span class="v"><span class="pill {lb.tone}">{lastBootTextTh(lb.text)}</span>{#if lb.at}<span class="small muted">{fmt(lb.at)}</span>{/if}</span></div>
        {/if}
        {#if s?.armed && s.attempts > 0}
          <div><span class="k">เริ่มไม่สำเร็จ</span><span class="v"><strong>{s.attempts}</strong><span class="small muted">จาก {s.attempts_max} ครั้งก่อนจะปิดตัวเอง</span></span></div>
        {/if}
      </div>
    {/if}

    <button class="link small" onclick={() => (more = !more)} aria-expanded={more}>
      {more ? "ซ่อนรายละเอียด" : "จะปิดตัวเองเมื่อไหร่?"}
    </button>
    {#if more}
      <div class="rules">
        <div>
          <h4>{note.oneBoot.title}</h4>
          <ul>{#each note.oneBoot.items as it (it)}<li>{it}</li>{/each}</ul>
        </div>
        <div>
          <h4>{note.untilOn.title}</h4>
          <ul>{#each note.untilOn.items as it (it)}<li>{it}</li>{/each}</ul>
        </div>
      </div>
    {/if}
  {/if}
</div>
{/if}

<style>
  .boot { display: grid; gap: 14px; padding-top: 18px; border-top: 1px solid var(--line); }
  .top { align-items: flex-start; flex-wrap: nowrap; }
  .title { display: flex; gap: 14px; align-items: flex-start; min-width: 0; }
  .tight { gap: 4px; }
  .ico { display: inline-grid; place-items: center; width: 36px; height: 36px; border-radius: 10px; background: var(--surface-2); color: var(--muted); flex: none; }
  .on .ico { background: var(--accent) var(--grad); color: var(--accent-ink); box-shadow: var(--glow); }
  .sr { position: absolute; width: 1px; height: 1px; overflow: hidden; clip-path: inset(50%); white-space: nowrap; }
  .facts { display: flex; flex-wrap: wrap; gap: 10px 32px; padding: 12px 14px; background: var(--surface-2); border-radius: var(--r-sm); }
  .facts > div { display: grid; gap: 4px; }
  .k { font-size: 12px; text-transform: uppercase; letter-spacing: 0.08em; color: var(--muted); font-weight: 650; }
  .v { display: flex; gap: 8px; align-items: baseline; flex-wrap: wrap; }
  .rules { display: grid; grid-template-columns: repeat(auto-fit, minmax(min(260px, 100%), 1fr)); gap: 12px 24px; font-size: 14px; }
  h4 { margin: 0 0 4px; font-size: 13.5px; font-weight: 680; }
  ul { margin: 0; padding-left: 18px; display: grid; gap: 3px; color: var(--muted); }
  div > .link { justify-self: start; }
</style>
