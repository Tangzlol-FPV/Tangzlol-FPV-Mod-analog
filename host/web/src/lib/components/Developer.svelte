<script lang="ts">
  import { onDestroy } from "svelte";
  import { resolve } from "$app/paths";
  import { app } from "#web/app.svelte.ts";
  import { INTERACTIVE_SHELL } from "#core/contract.ts";
  import type { ShellSession } from "#core/link.ts";
  import Icon from "./Icon.svelte";
  import Remote from "./Remote.svelte";

  let termEl: HTMLDivElement | undefined = $state();
  let remoteOpen = $state(false);
  let term = $state<{ dispose(): void } | null>(null);
  let shell: ShellSession | null = null;
  /** the shell in `term` ended; its last output stays until a new one opens */
  let ended = $state(false);
  /** the root terminal's warning was read and accepted (this page view only) */
  let rootOk = $state(false);
  let path = $state("/data/tinkerglass/state/last_crash");
  /** the power action waiting for its confirmation */
  let confirm = $state<"reboot" | "off" | null>(null);
  let scan = $state((() => { try { return localStorage.getItem("tg.scan") === "1"; } catch { return false; } })());

  /** the terminal's code is being loaded: a second click must not open a second one */
  let opening = $state(false);
  async function openTerminal() {
    if (opening) return;
    opening = true;
    try { await startTerminal(); }
    catch (e) { app.error = `เปิด terminal ไม่สำเร็จ: ${e instanceof Error ? e.message : e}`; }
    finally { opening = false; }
  }
  async function startTerminal() {
    if (!app.g || (term && !ended) || !termEl) return;
    await shell?.close().catch(() => {});
    shell = null;
    term?.dispose();
    term = null;
    ended = false;
    const [{ Terminal }, { FitAddon }] = await Promise.all([import("@xterm/xterm"), import("@xterm/addon-fit")]);
    await import("@xterm/xterm/css/xterm.css");
    const t = new Terminal({ fontSize: 13, cursorBlink: true, convertEol: true });
    const fit = new FitAddon();
    t.loadAddon(fit);
    t.open(termEl);
    fit.fit();
    term = t;
    try {
      // not a plain login shell: DJI's rc asks production units for a debug password (contract.ts)
      const pty = await app.g.link.openShell({
        command: INTERACTIVE_SHELL, rows: t.rows, cols: t.cols, term: "xterm-256color",
        onData: (d) => t.write(d),
      });
      shell = pty;
      let inputLost = false;
      t.onData((d) => void pty.write(d).catch((e) => {
        if (inputLost) return;
        inputLost = true;
        t.writeln(`\r\n[input lost: ${e instanceof Error ? e.message : e}]`);
      }));
      t.onResize(({ rows, cols }) => void pty.resize(rows, cols).catch(() => {}));
      void pty.exited.then((code) => `exit ${code}`, (e) => (e instanceof Error ? e.message : String(e))).then((why) => {
        t.writeln(`\r\n[shell ended: ${why}]`);
        if (shell === pty) shell = null;
        if (term === t) ended = true;
      });
    } catch (e) {
      t.writeln(`\r\n[could not open shell: ${e instanceof Error ? e.message : e}]`);
      if (term === t) ended = true;
    }
  }
  onDestroy(() => { void shell?.close().catch(() => {}); shell = null; term?.dispose(); });

  async function pull() {
    if (!app.g) return;
    try {
      const data = await app.g.device().pull(path);
      const url = URL.createObjectURL(new Blob([data as BlobPart]));
      const a = document.createElement("a");
      a.href = url;
      a.download = path.split("/").pop() || "file";
      a.click();
      URL.revokeObjectURL(url);
    } catch (e) { app.error = `ดาวน์โหลด ${path} ไม่สำเร็จ: ${e instanceof Error ? e.message : e}`; }
  }
  function setScan(on: boolean) { scan = on; try { localStorage.setItem("tg.scan", on ? "1" : "0"); } catch { /* ignore */ } }
  import { TRUST_POLICY } from "#core/mod/trust.ts";
</script>

<div class="card dev">
  <div class="row between">
    <h3><Icon name="terminal" size={18} /> นักพัฒนา</h3>
    <span class="small muted mono">tgd {app.status?.tgd} · {app.g?.via === "usb" ? "ลิงก์ USB" : app.dev?.label ?? "ADB"}{app.status?.ram ? " · ติดตั้งชั่วคราว" : ""}</span>
  </div>
  <p class="small muted">ไฟล์ที่ติดตั้งอยู่ที่ <code>/vendor/tinkerglass</code> (การลอง: RAM overlay ทับอยู่ด้านบน) การตั้งค่าและข้อมูลอยู่ที่
    <code>/data/tinkerglass</code> session ทำงานใน SELinux domain ของเมนูเดิมของ DJI แบบ permissive (ถ้าแว่นเปิดมาเป็นเมนูเดิม การเชื่อมต่อจะสลับให้)
    <a href={resolve("/app/diagnostics")}>ตรวจหาปัญหา</a></p>

  <label class="check small">
    <input type="checkbox" id="dev-scan" checked={scan} onchange={(e) => setScan(e.currentTarget.checked)} />
    ตอนเปิด ADB ให้ลองรหัสคำสั่ง DJI ที่ไม่รู้จักด้วย (เฉพาะ firmware ที่ยังไม่ได้ทดสอบ ไม่ทราบว่าจะมีผลอย่างไร)
  </label>
  <label class="check small">
    <input type="checkbox" bind:checked={app.allowUntrusted} />
    แสดงและติดตั้ง mod ที่ยังไม่ได้รับการยืนยัน: ไม่ได้ build ในองค์กร {TRUST_POLICY.org} หรือไม่ได้รับความเชื่อถือจากผู้ดูแล รวมถึงไฟล์ ZIP และ checkout ในเครื่อง (ไม่แนะนำ มีผลเฉพาะการเปิดหน้านี้ครั้งนี้)
  </label>

  {#if app.g && app.status?.session.running}
    <div class="power">
      <div class="row between">
        <div class="stack tight">
          <strong class="small">เปิดปิดแว่น</strong>
          <span class="small muted">เหมือนกดปุ่มเปิดปิดของแว่น: mod จะหยุดก่อน</span>
        </div>
        <div class="row">
          <button onclick={() => (confirm = "reboot")} disabled={!!app.busy}><Icon name="reboot" size={18} /> ปิดแล้วเปิดแว่นใหม่</button>
          <button onclick={() => (confirm = "off")} disabled={!!app.busy}><Icon name="power" size={18} /> ปิดแว่น</button>
        </div>
      </div>
      {#if confirm}
        <div class="note warn">
          <Icon name={confirm === "off" ? "power" : "reboot"} />
          <strong>{confirm === "off" ? "ปิดแว่นเลยไหม?" : "ปิดแล้วเปิดแว่นใหม่เลยไหม?"}</strong>
          <span>{confirm === "off"
            ? "แว่นจะปิดเหมือนกดปุ่มเปิดปิด การเชื่อมต่อจะหลุด กดปุ่มเปิดปิดเพื่อเปิดอีกครั้ง โดย mod ยังเหมือนเดิม"
            : "แว่นจะเริ่มใหม่พร้อม mod แบบที่เป็นอยู่ตอนนี้ (ประมาณหนึ่งนาที) ระหว่างนั้นการเชื่อมต่อจะหลุด แล้วหน้านี้จะเชื่อมต่อกลับเอง"}</span>
          <div class="row">
            <button class="primary" disabled={!!app.busy}
              onclick={() => { const c = confirm; confirm = null; if (c === "off") app.powerOff(); else app.reboot(); }}>
              {confirm === "off" ? "ปิดแว่นเดี๋ยวนี้" : "ปิดแล้วเปิดใหม่เดี๋ยวนี้"}</button>
            <button class="ghost" onclick={() => (confirm = null)}>ยกเลิก</button>
          </div>
        </div>
      {/if}
    </div>
  {/if}

  <details bind:open={remoteOpen}>
    <summary>รีโมต (หน้าจอ + ปุ่ม)</summary>
    {#if remoteOpen}<Remote />{/if}
  </details>

  <details>
    <summary>Terminal สิทธิ์ root</summary>
    {#if !rootOk}
      <div class="note bad root-warn" role="alert">
        <Icon name="alert" />
        <strong>shell สิทธิ์ root ทำให้แว่นพังถาวรได้</strong>
        <span>ทุกคำสั่งทำงานด้วยสิทธิ์ root ไม่มีอะไรคอยตรวจหรือย้อนกลับให้ คำสั่งที่ผิด
          อาจทำให้แว่นเสียหายถาวร โดยไม่มีวิธีซ่อมที่รู้จัก แม้แต่การอัปเดตของ DJI เอง
          ก็ช่วยไม่ได้ โดยเฉพาะ:</span>
        <ul>
          <li><strong>ห้ามเขียนลง <code>/system</code> เด็ดขาด</strong> (ห้าม remount ห้ามสร้างไฟล์ใหม่): ระบบตรวจความถูกต้อง
            จะรีบูตแว่นซ้ำไปเรื่อย ๆ เมื่อมีอะไรเปลี่ยน</li>
          <li>ห้าม <code>dd</code> ลง partition ใน <code>/dev/block</code> ห้าม remount <code>/vendor</code>
            (มีแค่ตัวติดตั้งของ tinkerglass ที่แก้ได้) ห้าม format หรือลบของใน <code>/data</code> หรือ <code>/cache</code></li>
          <li>ห้ามรันสคริปต์ทดสอบของ DJI (<code>test_fan*.sh</code>, <code>*production_check*</code>,
            <code>*temperature*.sh</code>): สคริปต์พวกนี้สั่งพัดลมและเซนเซอร์เกินขีดจำกัด</li>
          <li>ระวัง <code>setprop</code>, <code>kill</code> และทุกอย่างใน <code>/sys</code> หรือ <code>/proc</code>:
            มันเปลี่ยนระบบที่กำลังทำงานอยู่</li>
        </ul>
        <span>ใช้เฉพาะเมื่อคุณรู้แน่ชัดว่าแต่ละคำสั่งทำอะไร การอ่านอย่างเดียว (<code>ls</code>, <code>cat</code>,
          <code>ps</code>) ปลอดภัย</span>
        <div><button class="danger" onclick={() => (rootOk = true)}>ฉันเข้าใจความเสี่ยง</button></div>
      </div>
    {:else}
      <p class="small muted">ทำงานด้วยสิทธิ์ root ผ่านลิงก์ควบคุม พิมพ์ <code>exit</code> เพื่อจบ</p>
      <div class="term" bind:this={termEl}></div>
      {#if !term || ended}<div><button class="danger" disabled={opening} onclick={openTerminal}><Icon name="terminal" size={18} /> {opening ? "กำลังเปิด…" : ended ? "เปิด terminal สิทธิ์ root ใหม่" : "เปิด terminal สิทธิ์ root"}</button></div>{/if}
    {/if}
  </details>

  <details>
    <summary>ดาวน์โหลดไฟล์</summary>
    <div class="row"><input type="text" id="dev-path" bind:value={path} size="44" /><button onclick={pull}>ดาวน์โหลด</button></div>
  </details>

  <details>
    <summary>สถานะดิบ</summary>
    <pre class="log">{JSON.stringify(app.status, null, 2)}</pre>
  </details>
</div>

<style>
  .dev h3 { display: inline-flex; gap: 8px; align-items: center; }
  .power .tight { gap: 2px; }
  .power { display: grid; gap: 8px; padding: 10px 0; border-top: 1px solid var(--line); border-bottom: 1px solid var(--line); }
  .term { min-height: 320px; margin-top: 8px; }
  .term:empty { min-height: 0; }
  .root-warn { margin-top: 8px; }
  .root-warn ul { margin: 4px 0; padding-left: 20px; display: grid; gap: 4px; }
  /* width 100 %: an input's own width would otherwise widen the card past a phone screen */
  #dev-path { flex: 1 1 16em; width: 100%; min-width: 0; }
</style>
