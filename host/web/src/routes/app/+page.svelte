<script lang="ts">
  import { onMount } from "svelte";
  import { afterNavigate } from "$app/navigation";
  import { app } from "#web/app.svelte.ts";
  import { FORK_REPO_URL, REPO_URL } from "#web/site.ts";
  const cliRepo = (FORK_REPO_URL || REPO_URL).replace(/\/+$/, "").replace(/\.git$/, "");
  import UsbClaimNote from "#web/components/UsbClaimNote.svelte";
  import Connect from "#web/components/Connect.svelte";
  import DeviceDialog from "#web/components/DeviceDialog.svelte";
  import FirmwareDialog from "#web/components/FirmwareDialog.svelte";
  import RiskDialog from "#web/components/RiskDialog.svelte";
  import Icon from "#web/components/Icon.svelte";
  import Install from "#web/components/Install.svelte";
  import MarketplaceInstall from "#web/components/MarketplaceInstall.svelte";
  import Overview from "#web/components/Overview.svelte";
  import UpdateRequired from "#web/components/UpdateRequired.svelte";
  import Working from "#web/components/Working.svelte";
  import ErrorNote from "#web/components/ErrorNote.svelte";
  import { WRITE_UNKNOWN } from "#web/app.svelte.ts";

  onMount(() => {
    app.appOpen = true;
    return () => { app.appOpen = false; };
  });

  const ua = typeof navigator !== "undefined" ? navigator.userAgent : "";
  const webusb = typeof navigator !== "undefined" && "usb" in navigator && window.isSecureContext;
  // every iOS browser is Safari underneath (iPadOS also says "Macintosh", but has touch)
  const ios = /iPhone|iPad|iPod/.test(ua) || (/Macintosh/.test(ua) && navigator.maxTouchPoints > 1);

  // a press on a control an operation disabled points at its progress, so the wait does not look
  // like a dead button (Chromium sends pointer events to disabled controls, no clicks)
  const blockedPress = (e: PointerEvent) => {
    if (app.busy && e.target instanceof Element && e.target.closest("button:disabled, input:disabled")) app.nudges++;
  };

  const demo = import.meta.env.DEV && typeof location !== "undefined" && location.search.includes("demo=");
  if (demo)
    void import("#web/demo.ts").then((m) => m.demo(new URLSearchParams(location.search).get("demo") ?? ""));

  afterNavigate((nav) => {
    if (!demo && nav.to?.route.id === "/app" && app.status?.installed &&
        (app.screen === "install" || app.screen === "marketplace")) {
      app.screen = "overview";
    }
  });
</script>

<svelte:head><title>TinkerGlass Mod Tangzlol_FPV — แอป</title></svelte:head>

<svelte:document onpointerdowncapture={blockedPress} />

<section class="wrap stack page">
  {#if app.writeUnknown}
    <ErrorNote title="แว่นอาจยังเขียนอยู่" text={WRITE_UNKNOWN}>
      <div class="row"><button class="small" onclick={() => void app.checkWrite()}><Icon name="refresh" size={16} /> ตรวจสถานะ</button></div>
      {#if app.writeCheckError}<p role="alert" style="color: var(--bad)">{app.writeCheckError}</p>{/if}
    </ErrorNote>
  {/if}
  <!-- the marketplace page shows it beside its buttons -->
  <!-- the N3 needs that interface for every install and start, not only to connect (Connect shows its own) -->
  {#if app.claimError !== null && app.screen === "overview"}<UsbClaimNote scroll />{/if}
  {#if app.error && app.screen !== "working" && app.screen !== "marketplace"}
    <ErrorNote text={app.error} report ondismiss={() => (app.error = null)} />
  {/if}

  {#if !webusb && !app.g}
    <div class="stack unsupported">
      <span class="ico bad"><Icon name="unlink" size={24} /></span>
      {#if ios}
        <h1>iPhone และ iPad เชื่อมต่อแว่นไม่ได้</h1>
        <p class="lead">Apple ไม่ให้เบราว์เซอร์ใดบน iOS หรือ iPadOS คุยกับอุปกรณ์ USB (WebUSB) แม้แต่ Chrome หรือ Edge</p>
      {:else if typeof window !== "undefined" && !window.isSecureContext}
        <h1>เปิดหน้านี้ผ่าน https</h1>
        <p class="lead">เบราว์เซอร์ให้ใช้ USB ได้เฉพาะหน้าที่ปลอดภัย (https หรือ localhost)</p>
      {:else}
        <h1>เบราว์เซอร์นี้คุยกับอุปกรณ์ USB ไม่ได้</h1>
        <p class="lead">หน้านี้เชื่อมต่อแว่นผ่าน USB จากเบราว์เซอร์โดยตรง ซึ่งต้องใช้ WebUSB มีเฉพาะเบราว์เซอร์ตระกูล Chromium
          ส่วน Firefox และ Safari ไม่มี</p>
      {/if}

      <h2>ง่ายที่สุด: ใช้เบราว์เซอร์อื่น</h2>
      <p class="muted">เปิดหน้านี้ใน <strong>Chrome</strong>, <strong>Edge</strong>, Brave หรือ Opera บนคอมพิวเตอร์ Windows, macOS หรือ Linux
        หรือใน Chrome บนโทรศัพท์ Android เสียบแว่นแล้วกดเชื่อมต่อ ไม่ต้องติดตั้งอะไร</p>

      <h2>ไม่มีเบราว์เซอร์แบบนั้น? ติดตั้งด้วย command line</h2>
      <p class="muted">การติดตั้งแบบเดียวกันทำได้ด้วยคำสั่ง <code>tg</code> จาก
        <a href={cliRepo}>source repository</a> ต้องมี
        <a href="https://nodejs.org">Node.js</a> 24 ขึ้นไป, <a href="https://pnpm.io">pnpm</a>, git, Android NDK และ
        <code>adb</code> ของ Android บนคอมพิวเตอร์:</p>
      {#if !FORK_REPO_URL}<p class="small muted">คำสั่งด้านล่างติดตั้ง tinkerglass ต้นฉบับ (ภาษาอังกฤษ ไม่มี mod ของรุ่นนี้) เพราะ source ของรุ่นนี้ยังไม่ได้เผยแพร่</p>{/if}
      <pre class="cmd">git clone {cliRepo}
cd {cliRepo.split("/").pop()}
pnpm install
pnpm tg doctor     # checks this computer's tools and the goggles
pnpm tg adb        # turns on ADB over USB (the goggles on, plugged in)
pnpm tg install    # installs tinkerglass with its default mods</pre>
      <p class="small muted">คำสั่ง <code>pnpm tg status</code> แสดงสิ่งที่
        ติดตั้งอยู่ และ <code>pnpm tg logs -f</code> แสดง log ของแว่นต่อเนื่อง CLI ใช้ติดตั้ง อัปเดต และลบ tinkerglass
        เริ่มและหยุด mod และตั้งค่าตัวเลือกของ mod (<code>pnpm tg config</code>) ส่วนแอปในเบราว์เซอร์ยังเป็นวิธีที่สะดวกกว่า
        ในการจัดการและตั้งค่า mod รายละเอียด: <a href="{cliRepo}/blob/HEAD/docs/dev.md">docs/dev.md</a></p>
    </div>
  {:else if app.screen === "start" || app.screen === "connecting"}
    <Connect />
  {:else if app.screen === "working"}
    <Working />
  {:else if app.outdated}
    <UpdateRequired />
  {:else if app.screen === "install"}
    <Install />
  {:else if app.screen === "marketplace"}
    <MarketplaceInstall />
  {:else}
    <Overview />
  {/if}
</section>

{#if app.riskQuestion}<RiskDialog />{/if}
{#if app.deviceQuestion}<DeviceDialog />{/if}
{#if app.fwQuestion}<FirmwareDialog />{/if}

<style>
  .page { padding-block: 28px 40px; }
  .unsupported { max-width: 680px; gap: 14px; }
  .lead { font-size: 1.05rem; margin: 0; }
  .unsupported h2 { margin: 14px 0 0; font-size: 1.1rem; }
  .unsupported p { margin: 0; }
  .cmd { margin: 0; padding: 14px 16px; border: 1px solid var(--line); border-radius: 10px; background: var(--surface-2); overflow-x: auto; font-size: 0.9rem; line-height: 1.6; }
  .ico { display: inline-grid; place-items: center; width: 48px; height: 48px; border-radius: 14px; }
  .ico.bad { background: var(--bad-soft); color: var(--bad); }
</style>
