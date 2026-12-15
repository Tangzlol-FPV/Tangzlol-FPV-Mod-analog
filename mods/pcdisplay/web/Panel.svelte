<script lang="ts">
  // PC Display panel: stream this computer's screen to the goggles (WebCodecs
  // H.264/H.265 → the bridge on the USB video interface, started through the control link),
  // optional head tracking. No ADB involved.
  import { onDestroy } from "svelte";
  import type { PanelClient } from "#tg/panel";
  import { describe, refusal, type AccelPref, type CodecPref, type Selection } from "./encoder.ts";
  import { PoseView } from "./posegfx.ts";
  import { H, W, measureRefresh, probeEncoders, startStream, type ActualEncoder, type StreamHandle, type StreamStats } from "./stream.ts";
  let { client }: { client: PanelClient } = $props();

  let handle: StreamHandle | null = $state(null);
  let starting = $state(false);
  let fps = $state(60);
  let mbps = $state(20);
  // an explicit codec or encoder is used or refused; only Auto falls back (and says what it took)
  let codec = $state<CodecPref>("auto");
  let accel = $state<AccelPref>("hardware");
  let head = $state(false);
  let stats = $state<StreamStats | null>(null);
  let running = $state<ActualEncoder | null>(null);
  let note = $state("");
  let canvas: HTMLCanvasElement | undefined = $state();
  let pose: PoseView | null = null;
  const lifetime = new AbortController();

  $effect(() => { if (canvas && !pose) pose = new PoseView(canvas); });
  // phones (Chrome on Android) can't share their screen with a page
  const capture = typeof navigator !== "undefined" && !!navigator.mediaDevices?.getDisplayMedia;
  const webcodecs = typeof window !== "undefined" && "VideoEncoder" in window;
  const linux = typeof navigator !== "undefined" && /Linux/.test(navigator.userAgent) && !/Android/.test(navigator.userAgent);

  const want = $derived({ codec, accel, fps, bitrate: mbps * 1e6, width: W, height: H });
  // what the browser confirms for the current choices (undefined: still asking)
  let probe = $state<Selection | undefined>(undefined);
  $effect(() => {
    const w = want;
    probe = undefined;
    if (!webcodecs) return;
    let current = true;
    probeEncoders(w.fps, w.bitrate, w.codec, w.accel).then((s) => { if (current) probe = s; });
    return () => { current = false; };
  });
  const planned = $derived(probe?.candidates[0]);
  const hwRefused = $derived(!!probe?.refused.some(([, a]) => a === "hardware"));

  // this page's display refresh rate (a screen at 60 Hz gives at most 60 new frames a second)
  let refresh = $state<number | null>(null);
  $effect(() => { measureRefresh().then((r) => (refresh = r)); });

  async function start() {
    note = ""; starting = true;
    let media: MediaStream | null = null;
    try {
      media = await navigator.mediaDevices.getDisplayMedia({
        video: { frameRate: { ideal: fps, max: fps }, width: { ideal: W }, height: { ideal: H } } as MediaTrackConstraints,
        audio: false,
      });
      lifetime.signal.throwIfAborted();
      handle = await startStream({
        client, media, signal: lifetime.signal, fps, bitrate: mbps * 1e6, codec, accel, headTracking: head,
        onEncoder: (e) => (running = e),
        onStatus: (s) => (stats = s),
        onPose: (p) => pose?.set(p.yaw, p.pitch, p.roll),
        onLog: (l) => console.info(`pcdisplay: ${l}`),
        onStop: (r) => { note = `หยุดแล้ว: ${r}`; handle = null; stats = null; running = null; pose?.reset(); },
      });
    } catch (e) {
      media?.getTracks().forEach((track) => track.stop());
      note = e instanceof Error ? e.message : String(e);
      handle = null; running = null;
    } finally {
      starting = false;
    }
  }
  const stop = () => handle?.stop("stopped");
  onDestroy(() => { lifetime.abort(); void handle?.stop("page left"); });

  // the capture delivers clearly less than asked for: say where the limit usually is
  const slowCapture = $derived(!!stats && stats.captureFps > 0 && stats.captureFps < fps * 0.9);
</script>

<div class="stack tight">
  <p class="small muted">วิธีลองแบบเร็ว: ส่งภาพหน้าจอหรือหน้าต่างของคอมพิวเตอร์เครื่องนี้ไปที่แว่น ถ้าใช้ประจำ (หน่วงน้อยกว่า ใช้ได้ทุก GPU ส่งออก opentrack ได้) ให้ใช้ eyepiece-pc</p>
  <p class="small muted">หน้าเว็บของ eyepiece-pc อยู่ที่ <code>http://127.0.0.1:4174/</code> เมื่อมันทำงานบนคอมพิวเตอร์เครื่องนี้ สองตัวนี้ส่งภาพได้ทีละตัวเท่านั้น</p>
  {#if !capture && !handle}
    <div class="note warn small">
      <strong>การส่งภาพต้องใช้คอมพิวเตอร์</strong>
      <span>เบราว์เซอร์นี้แชร์หน้าจอให้หน้าเว็บไม่ได้ (โทรศัพท์ทำไม่ได้) เปิดหน้านี้บนคอมพิวเตอร์ หรือใช้ eyepiece-pc</span>
    </div>
  {:else if !webcodecs && !handle}
    <div class="note warn small">
      <strong>เบราว์เซอร์นี้ไม่มีตัวเข้ารหัสวิดีโอ WebCodecs</strong>
      <span>ใช้ Chrome หรือ Edge หรือใช้ eyepiece-pc</span>
    </div>
  {:else if !handle}
    <div class="row small">
      <label>fps <select id="pc-fps" bind:value={fps} disabled={starting}><option value={60}>60</option><option value={100}>100</option></select></label>
      <label>Mbit/s <select id="pc-mbps" bind:value={mbps} disabled={starting}><option value={10}>10</option><option value={20}>20</option><option value={40}>40</option></select></label>
      <label>codec <select id="pc-codec" bind:value={codec} disabled={starting}><option value="auto">อัตโนมัติ (H.265 ถ้าไม่ได้ใช้ H.264)</option><option value="h264">H.264</option><option value="hevc">H.265</option></select></label>
      <label>ตัวเข้ารหัส <select id="pc-accel" bind:value={accel} disabled={starting}><option value="auto">อัตโนมัติ (ฮาร์ดแวร์ ถ้าไม่ได้ใช้ซอฟต์แวร์)</option><option value="hardware">ฮาร์ดแวร์</option><option value="software">ซอฟต์แวร์</option></select></label>
      <label class="check"><input type="checkbox" id="pc-head" bind:checked={head} disabled={starting} /> head tracking</label>
    </div>
    {#if probe === undefined}
      <p class="small muted">กำลังถามเบราว์เซอร์ว่าใช้ตัวเข้ารหัสไหนได้…</p>
    {:else if planned}
      <p class="small"><span class="muted">จะใช้:</span> <span class="mono">{describe(planned, want)}</span></p>
      {#if planned.accel === "software"}
        <p class="small muted">ตัวเข้ารหัสแบบซอฟต์แวร์อาจทำงานไม่ทันที่ {W}x{H} และ {fps} fps (ภาระ CPU ความหน่วง) ตัวเลขระหว่างส่งภาพจะบอกว่าทำได้เท่าไร</p>
      {/if}
    {:else}
      <div class="note warn small">
        <strong>เบราว์เซอร์นี้ยังไม่ยืนยัน</strong>
        <span>{refusal(want, probe.refused)}.</span>
        {#if hwRefused}
          <span>เบราว์เซอร์อาจยังมีตัวเข้ารหัสแบบฮาร์ดแวร์ที่ไม่ได้รายงานสำหรับการตั้งค่านี้{#if linux} บน Linux ตัวเข้ารหัสของ Chrome ปิดไว้เป็นค่าเริ่มต้น (เปิด Chrome ด้วย <code>--enable-features=AcceleratedVideoEncoder,VaapiVideoEncoder</code> ต้องมีไดรเวอร์ VA-API และ chrome://gpu จะแสดง "Video Encode: Hardware accelerated" เมื่อใช้ได้){:else} ดูที่ chrome://gpu ว่าพบอะไรบ้าง (Video Acceleration Information){/if}</span>
        {/if}
      </div>
    {/if}
    <div><button class="primary" onclick={start} disabled={!planned || starting}>{starting ? "กำลังเริ่ม…" : "ส่งภาพไปที่แว่น"}</button></div>
  {:else}
    <div class="row">
      <button onclick={stop}>หยุด</button>
      <label class="check small"><input type="checkbox" id="pc-head-live" bind:checked={head} onchange={() => handle?.setHeadTracking(head)} /> head tracking</label>
      {#if head}<button class="link" onclick={() => handle?.recenter()}>ตั้งศูนย์ใหม่</button>{/if}
    </div>
    {#if running}
      <p class="small"><span class="muted">ตัวเข้ารหัส:</span> <span class="mono">{running.summary}</span><br />
        <span class="muted">ผลลัพธ์:</span> <span class="mono">{running.codecString}, {running.width}x{running.height}</span></p>
    {/if}
    {#if stats}
      <p class="small mono">จับภาพ {stats.captureFps.toFixed(0)} fps{#if stats.source} จาก {stats.source}{/if}{#if stats.trackFps} (track {stats.trackFps.toFixed(0)}){/if}
        · เข้ารหัส {stats.fps.toFixed(0)} fps · {stats.mbps.toFixed(1)} Mbit/s{#if stats.encDropped} · {stats.encDropped} ข้าม (ตัวเข้ารหัสไม่ว่าง){/if}
        · ส่ง→แสดง {stats.sendToShownP50.toFixed(0)}/{stats.sendToShownP95.toFixed(0)} ms · ใช้เวลาเข้ารหัส {stats.encodeP50.toFixed(1)} ms</p>
      {#if slowCapture}
        <p class="small muted">จับภาพได้ {stats.captureFps.toFixed(0)} จาก {fps} fps เบราว์เซอร์ส่งเฟรมเฉพาะเมื่อหน้าจอที่แชร์มีการเปลี่ยนแปลง และไม่เกินอัตรารีเฟรชของจอ{#if refresh} (จอของหน้านี้: ประมาณ {refresh} Hz){/if} จอ 60 Hz ให้ได้ 60 fps ถ้าต้องการ {fps} fps ให้แชร์หน้าจอที่ทำงานที่ {fps} Hz ขึ้นไป และมีภาพเคลื่อนไหว</p>
      {/if}
    {/if}
  {/if}
  <canvas bind:this={canvas} width="160" height="120" class:hidden={!head || !handle} aria-label="ท่าทางของศีรษะ"></canvas>
  {#if note}<div class="small muted">{note}</div>{/if}
</div>

<style>
  .tight { gap: 8px; }
  label { display: inline-flex; gap: 6px; align-items: center; }
  .hidden { display: none; }
</style>
