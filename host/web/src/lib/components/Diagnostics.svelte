<script lang="ts">
  // Read-only scan: collect logs, directory listings, system info, and check for
  // tinkerglass and other mods or leftover shims over plain ADB.
  import { resolve } from "$app/paths";
  import { app } from "#web/app.svelte.ts";
  import { diagnostics } from "#web/diagnostics.svelte.ts";
  import Icon from "./Icon.svelte";
  import ErrorNote from "./ErrorNote.svelte";
  import UsbClaimNote from "./UsbClaimNote.svelte";

  let copied = $state(false);
  let confirmRemove = $state(false);
  const connected = $derived(!!app.dev || (!!app.g && !app.g.link.lost));
  const res = $derived(diagnostics.result);
  const summary = $derived(res?.summary ?? null);

  function fmtBytes(n: number): string {
    if (n >= 1024 * 1024) return `${(n / (1024 * 1024)).toFixed(1)} MiB`;
    if (n >= 1024) return `${(n / 1024).toFixed(1)} KiB`;
    return `${n} B`;
  }

  async function remove(purge: boolean) {
    confirmRemove = false;
    await diagnostics.removeTinkerglass(purge);
  }

  async function copy() {
    if (await diagnostics.copySummary()) {
      copied = true;
      setTimeout(() => (copied = false), 2000);
    }
  }
</script>

<div class="diagnostics stack">
  <div class="card main">
    <div class="head">
      <span class="badge"><Icon name="shield" size={28} /></span>
      <div class="stack tight">
        <span class="eyebrow">แก้ปัญหา</span>
        <h2>ตรวจหาปัญหา</h2>
      </div>
    </div>

    <div class="note info" role="status">
      <Icon name="info" />
      <strong>การตรวจนี้อ่านอย่างเดียว ไม่มีอะไรบนแว่นเปลี่ยน</strong>
      <span>เก็บข้อมูลระบบ รายชื่อไฟล์ ไฟล์ของ tinkerglass บันทึกตอนโปรแกรมล่ม และ log ใน <code>/blackbox</code>
        ผ่าน ADB และดูว่ามี mod อื่นหรือไฟล์ที่ mod อื่นทิ้งไว้ไหม ใช้ได้แม้การเชื่อมต่อปกติไม่สำเร็จ</span>
    </div>

    <div class="note warn" role="alert">
      <Icon name="alert" />
      <strong>ไฟล์นี้มีข้อมูลส่วนตัว ส่งให้เฉพาะนักพัฒนาที่คุณไว้ใจ</strong>
      <span>เก็บข้อมูลไว้กว้าง ๆ เพื่อไม่ต้องเก็บซ้ำ: หมายเลขประจำเครื่อง ค่าระบบทั้งหมด การตั้งค่าของ mod
        (รวมรหัส Wi-Fi) และ log ของระบบ กล้อง และวิทยุ ห้ามโพสต์สาธารณะ</span>
    </div>

    <div class="stack tight">
      <label class="check small">
        <input type="checkbox" bind:checked={diagnostics.fullBlackbox} disabled={diagnostics.running || diagnostics.needClick} />
        เก็บ <code>/blackbox</code> ทั้งหมด (ทุกโฟลเดอร์ <code>flight*</code> และ <code>flight_record</code> ขนาดหลาย GB ใช้เวลาหลายนาที)
      </label>
      {#if diagnostics.supportsFilePicker}
        <p class="small muted">เลือกที่เก็บไฟล์ ZIP ก่อน แล้วการตรวจจะเขียนลงไฟล์นั้นโดยตรง</p>
      {:else}
        <p class="small muted">เบราว์เซอร์นี้เขียนลงไฟล์โดยตรงไม่ได้ ไฟล์ ZIP จึงจำกัดที่ 256 MiB และไฟล์ใหญ่ ๆ อาจถูกตัด ถ้าต้องการครบทั้งหมด ใช้ Chrome หรือ Edge บนคอมพิวเตอร์ หรือ <code>tg diagnostics{diagnostics.fullBlackbox ? " --full-blackbox" : ""}</code></p>
      {/if}
    </div>

    <div class="row actions">
      {#if diagnostics.needClick}
        <button class="primary big" onclick={diagnostics.pickDevice} disabled={diagnostics.running || !!app.busy}>
          <Icon name="plug" /> เลือกแว่น
        </button>
      {:else}
        <button class="primary big" onclick={diagnostics.run} disabled={diagnostics.running || !!app.busy}>
          <Icon name={diagnostics.running ? "refresh" : "download"} />
          {diagnostics.running
            ? "กำลังตรวจ…"
            : connected
              ? "เริ่มตรวจ"
              : "เชื่อมต่อแล้วเริ่มตรวจ"}
        </button>
      {/if}
      <a class="small" href={resolve("/app")}>กลับไปที่แอป</a>
    </div>

    {#if diagnostics.running}
      <p class="small muted progress-line" aria-live="polite">
        {#if diagnostics.stage === "usb"}
          กำลังเปิด ADB ผ่าน USB…
        {:else if diagnostics.stage === "waiting"}
          รอแว่นเชื่อมต่อกลับมาในโหมด ADB…
        {:else}
          {diagnostics.progress?.detail ?? "กำลังตรวจ…"}
          {#if diagnostics.progress?.total}
            ({(diagnostics.progress.done ?? 0) + 1}/{diagnostics.progress.total})
          {/if}
          {#if diagnostics.progress?.collectedBytes}
            · อ่านแล้ว {fmtBytes(diagnostics.progress.collectedBytes)} (บีบอัดแล้ว {fmtBytes(diagnostics.progress.archiveBytes ?? 0)})
          {/if}
        {/if}
      </p>
    {/if}

    {#if diagnostics.claimError !== null && !diagnostics.running}
      <UsbClaimNote reason={diagnostics.claimError} ondismiss={() => (diagnostics.claimError = null)} />
    {/if}

    {#if diagnostics.error}
      <ErrorNote title="ตรวจไม่สำเร็จ" text={diagnostics.error} />
    {/if}
  </div>

  {#if res && summary}
    {#if summary.otherMods.blocking.length > 0}
      <div class="note bad" role="alert">
        <Icon name="alert" />
        <strong>พบ mod อื่นหรือไฟล์ที่ mod อื่นทิ้งไว้ ({summary.otherMods.blocking.length})</strong>
        <span>ลบออกด้วยโปรแกรมถอนการติดตั้งของเครื่องมือที่คุณใช้ลงไว้ก่อน แล้วค่อยติดตั้ง tinkerglass ถ้ายังมีตัวใดเหลืออยู่ หน้านี้จะไม่ยอมติดตั้ง</span>
        <ul class="findings small">
          {#each summary.otherMods.blocking as f (`${f.mod}:${f.path}:${f.kind}`)}
            <li>
              <span class="pill">{f.mod}</span>
              <span class="pill">{f.kind}</span>
              <code>{f.path}</code> — {f.detail}
            </li>
          {/each}
        </ul>
      </div>
    {:else if summary.otherMods.warnings.length > 0}
      <div class="note warn" role="status">
        <Icon name="alert" />
        <strong>ไม่พบ mod ที่ขวางการติดตั้ง มีข้อควรระวัง {summary.otherMods.warnings.length} ข้อ</strong>
        <ul class="findings small">
          {#each summary.otherMods.warnings as f (`${f.mod}:${f.path}:${f.kind}`)}
            <li>
              <span class="pill">{f.mod}</span>
              <span class="pill">{f.kind}</span>
              <code>{f.path}</code> — {f.detail}
            </li>
          {/each}
        </ul>
      </div>
    {:else}
      <div class="note ok" role="status">
        <Icon name="check" />
        <strong>ไม่พบ mod อื่นหรือไฟล์ที่ mod อื่นทิ้งไว้</strong>
        <span>โฟลเดอร์ ค่าตอนเปิดเครื่อง และไฟล์ที่ตรวจ ไม่มีร่องรอยของ mod อื่น</span>
      </div>
    {/if}

    <div class="card">
      <div class="row between">
        <div class="stack tight">
          <strong>ไฟล์ผลตรวจพร้อมแล้ว</strong>
          <span class="small muted mono">{diagnostics.savedFileName ?? res.filename} · {summary.collected.length} ไฟล์ · {fmtBytes(res.archiveBytes)}</span>
        </div>
        <div class="row">
          {#if diagnostics.savedFileName}
            <span class="small muted">บันทึกไว้ที่ <code>{diagnostics.savedFileName}</code></span>
          {:else if res.zip}
            <button class="primary" onclick={() => diagnostics.download()}>
              <Icon name="download" size={18} /> ดาวน์โหลดไฟล์ผลตรวจ
            </button>
          {/if}
          <button onclick={copy}>{copied ? "คัดลอกแล้ว" : "คัดลอกสรุป (JSON)"}</button>
        </div>
      </div>
    </div>

    <div class="grid-2">
      <div class="card">
        <h3>ข้อมูลแว่น</h3>
        <dl class="kv small">
          <dt>Platform</dt><dd>{summary.device.platform ?? "ไม่ทราบ"}</dd>
          <dt>Firmware</dt><dd>{summary.device.firmware ?? "ไม่ทราบ"}{summary.device.firmwareStatus ? ` (${summary.device.firmwareStatus})` : ""}</dd>
          <dt>Build</dt><dd class="mono">{summary.device.buildVersion ?? "—"}</dd>
          <dt>Incremental</dt><dd class="mono">{summary.device.incremental ?? "—"}</dd>
          <dt>Slot ที่ใช้อยู่</dt><dd class="mono">{summary.device.slotSuffix ?? "—"}</dd>
          <dt>SELinux</dt><dd>{summary.device.selinux}</dd>
          <dt>Kernel</dt><dd class="mono">{summary.device.uname ?? "—"}</dd>
        </dl>
      </div>

      <div class="card">
        <h3>ไฟล์ของ tinkerglass</h3>
        <dl class="kv small">
          <dt>ติดตั้งอยู่</dt><dd>{summary.tinkerglass.installed ? "ใช่" : "ไม่"}</dd>
          <dt>โครงสร้าง</dt><dd>{summary.tinkerglass.layout}</dd>
          <dt>รุ่น</dt><dd class="mono">{summary.tinkerglass.version ?? "—"}</dd>
          <dt>เริ่มเองตอนเปิดแว่น</dt><dd>{summary.tinkerglass.disabled ? "ถูกปิดไว้ (kill switch)" : summary.tinkerglass.armed ? "เปิด" : "ปิด"}</dd>
          <dt>ตัวเริ่มตอนเปิดแว่น</dt><dd>{summary.tinkerglass.bootTrigger}</dd>
          <dt>จำนวนครั้งที่ลองเริ่ม</dt><dd class="mono">{summary.tinkerglass.attempts ?? "—"}</dd>
          <dt>การเริ่มครั้งล่าสุด</dt><dd class="mono">{summary.tinkerglass.lastBoot ?? "—"}</dd>
          <dt>ล่มครั้งล่าสุด</dt><dd class="mono">{summary.tinkerglass.lastCrash ?? "—"}</dd>
        </dl>
        {#if summary.tinkerglass.vendorPaths.length}
          <p class="small muted">Vendor: <code>{summary.tinkerglass.vendorPaths.join(", ")}</code></p>
        {/if}
        {#if summary.tinkerglass.dataPaths.length}
          <p class="small muted">Data: <code>{summary.tinkerglass.dataPaths.join(", ")}</code></p>
        {/if}
      </div>
    </div>

    {#if summary.tinkerglass.vendorPaths.length}
      <div class="card danger-zone">
        <h3>ถอนการติดตั้ง tinkerglass</h3>
        {#if app.busy}
          <p class="small" role="status"><strong>{app.busy}…</strong> อย่าถอดสายหรือปิดแว่นจนกว่าจะเสร็จ</p>
        {:else if diagnostics.removed}
          <p class="small" role="status">ถอนการติดตั้งเสร็จแล้ว ผลในหน้านี้เป็นของก่อนถอน ตรวจอีกครั้งเพื่อดูว่ามีอะไรเหลืออยู่ไหม</p>
        {:else}
          <p class="muted small">ถอนการติดตั้ง tinkerglass ได้แม้จะเริ่มไม่ขึ้นแล้ว ลบเฉพาะไฟล์ของตัวเอง ส่วน mod อื่นต้องใช้โปรแกรมถอนของตัวนั้น
            เก็บไฟล์ผลตรวจไว้ก่อน เพราะการถอนจะลบสถานะและบันทึกการล่มของ tinkerglass ไปด้วย</p>
          {#if !confirmRemove}
            <div><button class="danger" onclick={() => (confirmRemove = true)} disabled={diagnostics.running}><Icon name="trash" size={18} /> ถอนการติดตั้ง…</button></div>
          {:else}
            <div class="row">
              <button class="danger" onclick={() => remove(false)} disabled={diagnostics.running}>ถอน แต่เก็บการตั้งค่าไว้</button>
              <button class="danger" onclick={() => remove(true)} disabled={diagnostics.running}>ถอนและลบการตั้งค่าด้วย</button>
              <button class="ghost" onclick={() => (confirmRemove = false)}>ยกเลิก</button>
            </div>
          {/if}
        {/if}
        {#if diagnostics.removeFailed && app.claimError !== null}<UsbClaimNote />{/if}
        {#if diagnostics.removeFailed && app.error}<ErrorNote title="ถอนการติดตั้งไม่สำเร็จ" text={app.error} />{/if}
      </div>
    {/if}

    <div class="card details-card">
      <details>
        <summary>ไฟล์ที่เก็บมา ({summary.collected.length})</summary>
        <ul class="file-list small mono">
          {#each summary.collected as f (f.archivePath)}
            <li>
              <span>{f.archivePath}</span>
              <span class="muted">
                {fmtBytes(f.bytes)}{#if f.truncated} (ตัดจาก {fmtBytes(f.totalBytes ?? f.bytes)}){/if}
              </span>
            </li>
          {/each}
        </ul>
      </details>

      {#if summary.skipped.length || summary.otherMods.unreadable.length}
        <details>
          <summary>ข้ามหรืออ่านไม่ได้ ({summary.skipped.length + summary.otherMods.unreadable.length})</summary>
          <ul class="file-list small mono">
            {#each summary.otherMods.unreadable as p (p)}
              <li><span>{p}</span><span class="muted">อ่านไม่ได้</span></li>
            {/each}
            {#each summary.skipped as s, i (i)}
              <li><span>{s.path}</span><span class="muted">{s.reason}</span></li>
            {/each}
          </ul>
        </details>
      {/if}

      <details>
        <summary>summary.json ฉบับเต็ม</summary>
        <pre class="log">{JSON.stringify(summary, null, 2)}</pre>
      </details>

      {#if diagnostics.lines.length}
        <details>
          <summary>บันทึกการตรวจ</summary>
          <pre class="log">{diagnostics.lines.join("\n")}</pre>
        </details>
      {/if}
    </div>
  {:else if diagnostics.lines.length && (diagnostics.needClick || diagnostics.error)}
    <div class="card">
      <details open><summary>บันทึกการตรวจ</summary><pre class="log">{diagnostics.lines.join("\n")}</pre></details>
    </div>
  {/if}
</div>

<style>
  .diagnostics { max-width: 820px; margin-inline: auto; width: 100%; min-width: 0; }
  .diagnostics > *, .main > *, .details-card > *, .details-card details, .note > *, .grid-2 > * { min-width: 0; }
  .main { padding: 26px; gap: 16px; }
  .head { display: flex; gap: 16px; align-items: center; }
  .badge { display: inline-grid; place-items: center; width: 52px; height: 52px; border-radius: 14px; background: var(--accent-soft); color: var(--accent); flex: none; }
  .tight { gap: 4px; }
  .actions { gap: 14px; align-items: center; flex-wrap: wrap; }
  .progress-line { overflow-wrap: anywhere; }
  .findings { margin: 6px 0 0; padding-left: 18px; display: grid; gap: 6px; }
  .findings li { overflow-wrap: anywhere; min-width: 0; }
  .note.ok { background: var(--ok-soft); border-color: color-mix(in srgb, var(--ok) 30%, transparent); }
  .note.ok > :global(svg) { color: var(--ok); }
  .danger-zone { border-color: color-mix(in srgb, var(--bad) 35%, var(--line)); }
  .grid-2 { display: grid; grid-template-columns: repeat(auto-fit, minmax(min(300px, 100%), 1fr)); gap: 14px; }
  .card p { overflow-wrap: anywhere; }
  .kv { display: grid; grid-template-columns: auto 1fr; gap: 4px 12px; margin: 0; }
  .kv dt { color: var(--muted); }
  .kv dd { margin: 0; overflow-wrap: anywhere; }
  .details-card { display: grid; gap: 8px; }
  .file-list { list-style: none; margin: 8px 0 0; padding: 0; display: grid; gap: 4px; }
  .file-list li { display: flex; justify-content: space-between; gap: 12px; flex-wrap: wrap; overflow-wrap: anywhere; min-width: 0; }
  .file-list li > span:first-child { overflow-wrap: anywhere; min-width: 0; }
  @media (max-width: 600px) {
    .main { padding: 18px; }
    .actions .big { width: 100%; }
  }
</style>
