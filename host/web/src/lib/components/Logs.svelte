<script lang="ts">
  import { app } from "#web/app.svelte.ts";
  import { devPath } from "#core/contract.ts";
  import { collectReport } from "#core/report.ts";

  let source = $state<"tinkerglass" | "bridge" | "pc">("tinkerglass");
  let comp = $state("all");
  let level = $state<"all" | "warn">("all");
  let follow = $state(false);
  let text = $state("");
  let copied = $state(false);

  async function load() {
    if (source === "pc") { text = app.lines.join("\n"); return; }
    const g = app.g;
    if (!g) { text = ""; return; }
    text = source === "bridge" ? await g.tail(devPath("run", "pcdisplay/bridge.log"), 400) : await app.deviceLog(600);
  }
  // the browser's own log needs no connection: it is what shows why there is none
  // a lost connection makes these fail: the overview says why, the log just stays as it is
  $effect(() => { void source; void app.g; void app.lines; void load().catch(() => {}); });
  $effect(() => {
    if (!follow || source === "pc") return;
    const t = setInterval(() => void load().catch(() => {}), 3000);
    return () => clearInterval(t);
  });

  const lines = $derived(text.split("\n").filter(Boolean));
  const comps = $derived([...new Set(lines.map((l) => l.match(/^\S+ [DIWE] ([^[\s]+)\[/)?.[1]).filter(Boolean))] as string[]);
  const shown = $derived(source === "pc" ? lines : lines.filter((l) =>
    (comp === "all" || l.includes(` ${comp}[`)) && (level === "all" || / [WE] /.test(l.slice(24, 28)))));

  /** Every log, whole and unfiltered (not just what this page shows), as JSON. The bridge's
   *  logs and the state files need a root shell: ADB for this one step. */
  async function report(): Promise<string> {
    const r = await app.adb((dev) => collectReport(dev, {
      client: `web ${app.bundle?.meta.version ?? "?"} (${app.bundle?.meta.git ?? "?"})`,
      firmware: app.fw?.version ?? null, status: app.status, host: app.hostLog,
    }));
    return JSON.stringify(r, null, 2);
  }
  async function copy() {
    try { await navigator.clipboard.writeText(await report()); copied = true; setTimeout(() => (copied = false), 2000); }
    catch { app.error = "คัดลอกไม่สำเร็จ ใช้ปุ่มดาวน์โหลดรายงานแทน"; }
  }
  async function download() {
    try {
      const a = document.createElement("a");
      a.href = URL.createObjectURL(new Blob([await report()], { type: "application/json" }));
      a.download = `tinkerglass-report-${Date.now()}.json`;
      a.click();
      URL.revokeObjectURL(a.href);
    } catch (e) { app.error = `สร้างรายงานไม่สำเร็จ: ${e instanceof Error ? e.message : e}`; }
  }
</script>

<div class="card">
  <div class="row">
    <select id="log-source" bind:value={source} aria-label="Log">
      <option value="tinkerglass">log ของ tinkerglass</option>
      <option value="bridge">bridge ของ PC Display</option>
      <option value="pc">คอมพิวเตอร์เครื่องนี้</option>
    </select>
    {#if source === "tinkerglass"}
      <select id="log-comp" bind:value={comp} aria-label="ส่วนประกอบ">
        <option value="all">ทุกส่วนประกอบ</option>
        {#each comps as c (c)}<option>{c}</option>{/each}
      </select>
      <select id="log-level" bind:value={level} aria-label="ระดับ">
        <option value="all">ทุกระดับ</option>
        <option value="warn">คำเตือนและข้อผิดพลาด</option>
      </select>
    {/if}
    <label class="check small"><input type="checkbox" id="log-follow" bind:checked={follow} disabled={source === "pc"} /> ติดตามต่อเนื่อง</label>
    <button onclick={load}>โหลดใหม่</button>
  </div>
  <pre class="log">{shown.join("\n") || "(ว่างเปล่า)"}</pre>
  <div class="row">
    <button onclick={copy}>{copied ? "คัดลอกแล้ว" : "คัดลอกรายงาน"}</button>
    <button onclick={download}>ดาวน์โหลดรายงาน</button>
    <span class="small muted">รายงานมีสถานะ log ของแว่น และ log ของคอมพิวเตอร์เครื่องนี้แบบครบถ้วน (ทุกส่วนประกอบและทุกระดับ ไม่ใช่แค่ที่แสดงตรงนี้) ไม่มีหมายเลขประจำเครื่อง (serial number)</span>
  </div>
</div>
