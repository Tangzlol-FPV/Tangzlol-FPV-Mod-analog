<script lang="ts">
  import { afterNavigate } from "$app/navigation";
  import { app } from "#web/app.svelte.ts";
  import ErrorNote from "#web/components/ErrorNote.svelte";
  import Connect from "#web/components/Connect.svelte";
  import FirmwareDialog from "#web/components/FirmwareDialog.svelte";
  import Icon from "#web/components/Icon.svelte";
  import Install from "#web/components/Install.svelte";
  import MarketplaceInstall from "#web/components/MarketplaceInstall.svelte";
  import Overview from "#web/components/Overview.svelte";
  import Working from "#web/components/Working.svelte";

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

<svelte:head><title>tinkerglass — app</title></svelte:head>

<svelte:document onpointerdowncapture={blockedPress} />

<section class="wrap stack page">
  <!-- the marketplace page shows it beside its buttons -->
  {#if app.error && app.screen !== "working" && app.screen !== "marketplace"}
    <ErrorNote text={app.error} ondismiss={() => { app.error = null; }} />
  {/if}

  {#if !webusb && !app.dev}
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

      <h2>No such browser? Install with the command line</h2>
      <p class="muted">The same install is available as a command, <code>tg</code>, from the
        <a href="https://github.com/tinkerglass-org/tinkerglass">source repository</a>. You need
        <a href="https://nodejs.org">Node.js</a> 24 or newer, <a href="https://pnpm.io">pnpm</a>, git and Android's
        <code>adb</code> on a computer:</p>
      <pre class="cmd">git clone https://github.com/tinkerglass-org/tinkerglass
cd tinkerglass
pnpm install
./tg doctor     # checks this computer's tools and the goggles
./tg adb        # turns on ADB over USB (the goggles on, plugged in)
./tg install    # installs tinkerglass with its default mods</pre>
      <p class="small muted">On Windows use <code>.\tg</code> instead of <code>./tg</code>. <code>tg status</code> shows what is
        installed, and <code>tg logs -f</code> follows the goggles' log. The CLI installs, updates and removes tinkerglass,
        starts and stops the mods and sets their options (<code>tg config</code>); the app in the browser stays the nicer way to
        manage and set up mods. Details: <a href="https://github.com/tinkerglass-org/tinkerglass/blob/main/docs/dev.md">docs/dev.md</a>.</p>
    </div>
  {:else if app.screen === "start" || app.screen === "connecting"}
    <Connect />
  {:else if app.screen === "working"}
    <Working />
  {:else if app.screen === "install"}
    <Install />
  {:else if app.screen === "marketplace"}
    <MarketplaceInstall />
  {:else}
    <Overview />
  {/if}
</section>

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
