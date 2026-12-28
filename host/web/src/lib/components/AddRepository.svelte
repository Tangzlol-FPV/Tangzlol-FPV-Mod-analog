<script lang="ts">
  import { addBrowserRepository } from "#web/mod-proxy.ts";
  import { app } from "#web/app.svelte.ts";
  import ErrorNote from "./ErrorNote.svelte";
  import type { KnownMod } from "#core/mod/proxy.ts";

  let { sources, disabled = false, onadd, onremove, onbusychange }: {
    sources: string[];
    disabled?: boolean;
    onadd: (mods: KnownMod[]) => void;
    onremove: (url: string) => void;
    onbusychange: (busy: boolean) => void;
  } = $props();

  let url = $state("");
  let busy = $state(false);
  let error = $state("");

  async function add(event: SubmitEvent) {
    event.preventDefault();
    error = "";
    try {
      busy = true;
      onbusychange(true);
      const mods = await addBrowserRepository(url, sources, app.fw?.version ?? "", app.bundle?.meta.sdk, app.allowUntrusted, app.fw?.platform);
      onadd(mods);
      url = "";
    } catch (e) {
      error = e instanceof Error ? e.message : String(e);
      onadd([]);
    } finally {
      busy = false;
      onbusychange(false);
    }
  }
</script>

<section class="card options" aria-labelledby="repository-heading">
  <div>
    <h3 id="repository-heading">เพิ่ม mod จาก Git repository</h3>
    <p class="small muted">ใส่ URL ของ GitHub repository หนึ่งรายการที่มี topic "tinkerglass-mod" เพื่อเพิ่มรุ่นล่าสุดของ mod นั้น</p>
  </div>
  <form onsubmit={add}>
    <label>URL ของ repository
      <input type="text" inputmode="url" bind:value={url} disabled={disabled || busy} required
        placeholder="https://github.com/owner/repository" />
    </label>
    <button type="submit" disabled={disabled || busy}>เพิ่ม mod</button>
  </form>
  {#if busy}<p class="small muted" role="status">กำลังดาวน์โหลดและตรวจสอบรุ่นนี้…</p>{/if}
  {#if error}<ErrorNote title="เพิ่ม mod ไม่ได้" text={error} ondismiss={() => { error = ""; }} />{/if}
  {#if sources.length}
    <div>
      <h4>repository ที่เลือกไว้</h4>
      <ul class="sources">
        {#each sources as source (source)}
          <li>
            <span class="mono">{source}</span>
            <button type="button" class="ghost" disabled={disabled || busy} onclick={() => onremove(source)}
              aria-label={`ลบ ${source} ออก`}>ลบออก</button>
          </li>
        {/each}
      </ul>
    </div>
  {/if}
</section>

<style>
  .options { gap: 14px; }
  h3 + p { margin-top: 5px; }
  form { display: flex; flex-wrap: wrap; align-items: end; gap: 10px; }
  label { display: grid; gap: 6px; flex: 1 1 260px; min-width: 0; font-weight: 620; }
  input { width: 100%; }
  .sources { display: grid; gap: 8px; list-style: none; padding: 8px 0 0; margin: 0; }
  .sources li { display: flex; flex-wrap: wrap; align-items: center; justify-content: space-between; gap: 4px 10px; }
  .sources .mono { min-width: 0; overflow-wrap: anywhere; }
</style>
