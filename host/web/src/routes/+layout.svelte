<script lang="ts">
  import "../app.css";
  import { onMount } from "svelte";
  import { browser } from "$app/env";
  import { resolve } from "$app/paths";
  // Tangzlol-FPV Mod: the fork's own logo, beside tinkerglass's mark (Owner, 2026-12-16)
  import tzLogo from "#web/assets/tangzlol-logo-48.png";
  import tzLogo2x from "#web/assets/tangzlol-logo.png";
  import { page } from "$app/state";
  import { app, CONNECTING, RECONNECTING } from "#web/app.svelte.ts";
  import Banner from "#web/components/Banner.svelte";
  import Icon from "#web/components/Icon.svelte";
  import UpdateNotice from "#web/components/UpdateNotice.svelte";
  import { connection } from "#web/connection.svelte.ts";
  import { firmwareWarning } from "#web/firmware.ts";
  import { noticeId } from "#web/notices.ts";
  import { COLORS, DARK } from "#web/pwa.ts";
  import { BUILD_SOURCE_URL, FORK_FEEDBACK_URL, FORK_NAME, FORK_SITE_URL, IS_DEV, OTHER_LANG_BASE, PREVIEW_PR, PREVIEW_TITLE, PREVIEW_URL, REPO_URL, SITE_BASE, SITE_LANG, SITE_URL, SOURCE, TEST_LABEL, TEST_MAIN_URL, TEST_SOURCE_URL, VERSION } from "#web/site.ts";
  import { nextThemeMode, themeColorFor, themeLabel } from "#web/theme.ts";
  import { theme } from "#web/theme.svelte.ts";
  import { updates } from "#web/update.svelte.ts";
  import firmware from "../../../../contract/firmware.json";
  let { children } = $props();

  onMount(() => {
    document.documentElement.lang = SITE_LANG;
    const stopTheme = theme.start();
    updates.idle = () => !app.g && !app.busy;   // nothing connected, nothing running: a switch costs nothing
    updates.busy = () => !!app.busy;
    void updates.start();
    return stopTheme;
  });
  // closing the tab mid-operation (install, apply, restart) leaves the goggles half-changed: the
  // browser's own "leave site?" box. Attached only while busy, a handler costs the page its bfcache.
  // Connecting changes nothing worth keeping, and a reload is the way out when it hangs.
  const LEAVABLE = [CONNECTING, RECONNECTING];
  $effect(() => {
    if (!app.busy || LEAVABLE.includes(app.busy)) return;
    const guard = (e: BeforeUnloadEvent) => { e.preventDefault(); e.returnValue = ""; };   // returnValue: older browsers
    addEventListener("beforeunload", guard);
    return () => removeEventListener("beforeunload", guard);
  });
  const fwWarn = $derived(firmwareWarning(connection.fw, connection.connected, connection.build));
  // the same page in the other language's edition (another build under its own path: a full page load)
  // (a prerendered page has no query; the mod pages of the fallback do)
  const otherLang = $derived(OTHER_LANG_BASE && page.url.pathname.startsWith(SITE_BASE)
    ? `${OTHER_LANG_BASE}${page.url.pathname.slice(SITE_BASE.length)}${browser ? page.url.search + page.url.hash : ""}` : "");
  const otherCode = SITE_LANG === "th" ? "en" : "th";
  // a switch loads a page: it would cut a running step short, and it drops the connection to the goggles
  function switchLang(e: MouseEvent) {
    if (app.busy) { e.preventDefault(); return; }
    if ((connection.connected || app.g || app.dev) && !confirm("เปลี่ยนภาษาแล้วหน้านี้จะโหลดใหม่ และต้องกดเชื่อมต่อแว่นอีกครั้ง เปลี่ยนเลยไหม")) e.preventDefault();
  }
  const here = (p: string) => page.url.pathname.endsWith(p) ? "page" : undefined;
  // the app's state is in this bundle anyway (UpdateNotice); the header shows whether the mods run
  const running = $derived(connection.connected && app.running && !app.lost);
</script>

<svelte:head>
  <title>{FORK_NAME}</title>
  <!-- browser and installed-app title bar: the page background (app.css --bg; previews: --warn-soft) -->
  {#if theme.mode === "system"}
    <meta name="theme-color" media="(prefers-color-scheme: light)" content={SOURCE === "preview" ? COLORS.warnSoft : COLORS.bg} />
    <meta name="theme-color" media="(prefers-color-scheme: dark)" content={SOURCE === "preview" ? DARK.warnSoft : DARK.bg} />
  {:else}
    <meta name="theme-color" content={themeColorFor(theme.mode, SOURCE === "preview")} />
  {/if}
  {#if TEST_LABEL}<meta name="robots" content="noindex, nofollow" />{/if}
</svelte:head>

<div class="banners">
  <div class="fork-note" role="note">
    <div class="wrap">
      <strong>รุ่นทดสอบของ Tangzlol_FPV</strong> · ดัดแปลงจาก <a href={SITE_URL}>tinkerglass</a> เพื่อเพิ่มภาษาไทยบนแว่น
      ไม่ใช่เว็บของ tinkerglass และไม่ได้รับการรับรองจาก tinkerglass หรือ DJI
    </div>
  </div>
  {#if TEST_LABEL}
    <div class="preview" role="alert" data-testid="test-build">
      <div class="wrap">
        <div class="pv-top"><Icon name="alert" size={18} /><span class="pv-head">
          <strong>หน้าทดสอบ {TEST_LABEL} สำหรับผู้ร่วมพัฒนา: ยังไม่ได้ลองบนแว่นและยังไม่ได้บินทดสอบ</strong>
        </span></div>
        <span class="pv-body">ติดตั้งจากหน้านี้แล้ว mod บนแว่นจะเป็นรุ่นนี้แทนรุ่นปกติ
          {#if TEST_MAIN_URL}จะกลับไปใช้รุ่นปกติ ให้ถอนการติดตั้งในหน้านี้ก่อน (เก็บการตั้งค่าไว้ได้) แล้วติดตั้งใหม่จาก <a href={TEST_MAIN_URL}>เว็บหลัก</a>{/if}
          {#if TEST_SOURCE_URL}· <a href={TEST_SOURCE_URL}>ซอร์สของรุ่นนี้</a>{/if}</span>
      </div>
    </div>
  {/if}
  {#if SOURCE === "preview"}
    <Banner id={IS_DEV ? "dev-build" : noticeId("preview-pr", PREVIEW_PR ?? "unknown")} tone="warn" more="More...">
      {#snippet title()}
        <span class="pv-head">
          {#if IS_DEV}
            <strong>Development build: latest main branch, not a release.</strong>
            <span class="pv-sub">This build may be unstable; use <a href={SITE_URL}>tinkerglass.org</a> for normal use.</span>
          {:else}
            <strong>Unchecked code: a preview of
              {#if PREVIEW_URL}<a href={PREVIEW_URL} target="_blank" rel="noopener">pull request #{PREVIEW_PR}</a>{:else}a pull request{PREVIEW_PR ? ` (#${PREVIEW_PR})` : ""}{/if}.</strong>
            {#if PREVIEW_TITLE}<span class="pv-title" title={PREVIEW_TITLE}>{PREVIEW_TITLE}</span>{/if}
          {/if}
        </span>
      {/snippet}
      {#if IS_DEV}
        <span class="pv-body">"Try" runs it until the goggles restart.</span>
        <!-- Temporary notice during the mod marketplace rollout; remove once settled. -->
        <span class="pv-body pv-note"><strong>Temporary notice:</strong> Expect occasional issues and breakage here while the mod marketplace is being rolled out. The current state is already on <a href={SITE_URL}>tinkerglass.org</a>, so please use that instead.</span>
      {:else}
        <span class="pv-body">Nobody has reviewed it yet. Use it only if you trust the change. "Try" runs it until the goggles restart.</span>
      {/if}
    </Banner>
  {/if}
  <!-- Temporary notice until firmware 01.00.1700 is supported; remove once verified. -->
  <Banner id="zv902-fw-01.00.1700-advisory" tone="bad" testid="fw-1700-warning"
    title="อย่าเพิ่งอัปเดต DJI Goggles 3 เป็น firmware 01.00.1700">
    tinkerglass ทดสอบกับ firmware {firmware.platforms.zv902.latest} เท่านั้น ยังไม่รองรับ 01.00.1700 ให้อยู่ที่ {firmware.platforms.zv902.latest} ต่อไป และอย่าอัปเดตด้วย DJI Fly หรือ DJI Assistant 2 จนกว่าจะประกาศว่ารองรับ
  </Banner>
  {#if fwWarn}
    <!-- per platform and version (and build, when it is not the version's own): another untested firmware warns again -->
    <Banner id={noticeId("fw-untested", connection.fw?.platform ?? "unknown", connection.fw?.version || "unknown", ...(connection.build ? [connection.build] : []))}
      tone="warn" testid="fw-warning" title={`${fwWarn.title}: mod อาจใช้ไม่ได้`}>
      {fwWarn.body}
    </Banner>
  {/if}
</div>

<header class="top">
  <div class="wrap top-in">
    <a class="brand" href={resolve("/")}>
      <!-- the two-lens mark of docs/images/mark.svg, in the theme's colours -->
      <svg viewBox="66 132 380 248" width="46" height="30" aria-hidden="true"><defs><linearGradient id="brand" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="var(--accent)"/><stop offset="1" stop-color="var(--accent-2)"/></linearGradient></defs><circle cx="190" cy="256" r="104" fill="none" stroke="url(#brand)" stroke-width="40"/><circle cx="190" cy="256" r="38" fill="var(--accent)"/><circle cx="322" cy="256" r="104" fill="none" stroke="url(#brand)" stroke-width="40" opacity="0.45"/></svg>
      <img class="tz-logo" src={tzLogo} srcset="{tzLogo} 1x, {tzLogo2x} 2x" width="47" height="36" alt="Tangzlol_FPV" />
      <span class="brand-name">TinkerGlass <small>mod Tangzlol_FPV</small></span>
    </a>
    <!-- the app is the centrepiece: always in the middle, the same on every page; it is lit
         while you are in it, and a green dot on its corner says the mods run (the dot is out of
         the layout flow, so the header never changes size or moves) -->
    <a class="app" href={resolve("/app")} aria-current={here("/app/") || here("/app/install/")}>
      <Icon name={connection.connected ? "monitor" : "plug"} size={18} /> แอป
      {#if running}<span class="dot live" title="mod กำลังทำงาน"></span><span class="sr">(mod กำลังทำงาน)</span>{/if}
    </a>
    <nav class="row">
      <a href={resolve("/mods")} aria-current={here("/mods/")}>Mod</a>
      <a class="hide-xs" href={resolve("/about")} aria-current={here("/about/")}>เกี่ยวกับ</a>
      {#if otherLang}
        <a class="lang" href={otherLang} rel="external alternate" data-sveltekit-reload lang={otherCode} hreflang={otherCode}
          aria-disabled={app.busy ? "true" : undefined} onclick={switchLang}
          title={app.busy ? "กำลังทำงานกับแว่นอยู่ รอให้เสร็จก่อนจึงเปลี่ยนภาษาได้" : "เปลี่ยนภาษาของเว็บ (เมนูบนแว่นและแผงตั้งค่าของ mod บางตัวยังเป็นภาษาไทย)"}>{SITE_LANG === "th" ? "English" : "ไทย"}</a>
      {/if}
      <button
        type="button"
        class="theme-btn ghost"
        onclick={() => theme.cycle()}
        aria-label={`สีของเว็บ: ${themeLabel(theme.mode)} (กดเพื่อเปลี่ยนเป็น${themeLabel(nextThemeMode(theme.mode))})`}
        title={`สีของเว็บ: ${themeLabel(theme.mode)} (กดเพื่อเปลี่ยนเป็น${themeLabel(nextThemeMode(theme.mode))})`}
      >
        <Icon name={theme.mode === "light" ? "sun" : theme.mode === "dark" ? "moon" : "contrast"} size={18} />
      </button>
    </nav>
  </div>
</header>

<main>{@render children()}</main>

<footer>
  <div class="wrap foot">
    <div class="cols">
      <div class="col">
        <h3>{FORK_NAME}</h3>
        <ul>
          <li><a href={resolve("/app")}>แอป</a></li>
          <li><a href={resolve("/mods")}>Mod</a></li>
          <li><a href={resolve("/about")}>เกี่ยวกับ เครดิต และสัญญาอนุญาต</a></li>
        </ul>
      </div>
      <div class="col">
        <h3>ซอร์สโค้ด</h3>
        <ul>
          {#if BUILD_SOURCE_URL}<li><a href={BUILD_SOURCE_URL}>ซอร์สของรุ่นนี้ <span class="muted">· fork ของ Tangzlol_FPV</span></a></li>{/if}
          <li><a href={REPO_URL}>tinkerglass <span class="muted">· ต้นฉบับ: Mod, แอป, CLI</span></a></li>
          <li><a href="https://github.com/tinkerglass-org/eyepiece-pc">eyepiece-pc <span class="muted">· ฝั่ง PC ของ PC Display</span></a></li>
          <li><a href="https://codeberg.org/tinkerglass">Codeberg <span class="muted">· สำเนาของ tinkerglass</span></a></li>
        </ul>
      </div>
      <div class="col">
        <h3>ติดต่อและแจ้งปัญหา</h3>
        <ul>
          {#if FORK_FEEDBACK_URL}<li><a class="ext" href={FORK_FEEDBACK_URL}>ส่ง feedback <span class="muted">· ถึง Tangzlol_FPV</span></a></li>{/if}
          <li><a class="ext" href={FORK_SITE_URL}>tangzlol-fpv.com</a></li>
          <li class="muted">ปัญหาของรุ่นนี้โปรดแจ้ง Tangzlol_FPV ไม่ใช่ทีม tinkerglass</li>
        </ul>
      </div>
    </div>
    <!-- toolya's attribution must stay in the footer (its AGPL section 7(b) term, see NOTICE) -->
    <p class="fine muted">
      <span>
        {FORK_NAME} {VERSION} เป็น<a class="plain" href="{REPO_URL}/blob/main/LICENSE">ซอฟต์แวร์เสรี (AGPL-3.0-or-later)</a>
        ดัดแปลงจาก <a class="plain" href={SITE_URL}>tinkerglass</a> ซึ่งพัฒนาต่อจาก
        toolya - <a class="plain" href="https://toolya.dev">https://toolya.dev</a> และ <a class="plain" href="https://github.com/grom-labs/natartos">natartos</a>
        ไม่มีส่วนเกี่ยวข้อง ไม่ได้รับอนุญาต และไม่ได้รับการรับรองจาก DJI หรือ tinkerglass
        เว็บนี้เองไม่เก็บข้อมูลผู้ใช้ แต่โดเมน tangzlol-fpv.com ใช้ Cloudflare Web Analytics นับจำนวนการเข้าชม (ไม่ใช้ cookie)
      </span>
    </p>
  </div>
</footer>

<UpdateNotice />

<style>
  /* stay on screen while scrolling, on every page */
  .banners { position: sticky; top: 0; z-index: 10; }
  .fork-note { background: var(--surface-2); color: var(--ink); font-size: 14px; padding-block: 6px; border-bottom: 1px solid var(--line-strong); }
  .brand-name small { font-size: 0.6em; font-weight: 500; opacity: 0.75; margin-left: 4px; }
  a:is(:global(.warn) *) { color: inherit; text-decoration: underline; }
  .pv-body { display: block; padding-bottom: 4px; }
  .pv-note { margin-top: 4px; padding-top: 6px; border-top: 1px solid color-mix(in srgb, var(--warn) 35%, transparent); }
  /* a test page's own banner (TEST_LABEL): it cannot be closed */
  .preview { background: var(--warn-soft); color: var(--ink); font-size: 15px; padding-block: 8px; border-bottom: 3px solid var(--warn); }
  .preview a { color: inherit; text-decoration: underline; }
  .preview .pv-top { padding-block: 4px; display: flex; gap: 8px; align-items: center; color: var(--ink); }
  .preview .pv-top :global(svg) { color: var(--warn); flex: none; }
  /* lined up with the text next to the icon */
  .preview .pv-body { padding-left: 26px; }
  /* the PR's title on a second line, one line long (the full title on hover and on the PR) */
  .pv-head { display: flex; flex-direction: column; min-width: 0; }
  .pv-sub { font-size: 14px; font-weight: 400; }
  .pv-title { font-size: 0.93em; font-weight: 400; color: var(--muted); overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
  .top { border-bottom: 1px solid var(--line); background: color-mix(in srgb, var(--surface) 82%, transparent); backdrop-filter: blur(10px) saturate(1.4); }
  /* brand left, the app in the middle, the rest right: three columns, so nothing moves between pages */
  .top-in { display: grid; grid-template-columns: 1fr auto 1fr; align-items: center; gap: 16px; padding-block: 12px; }
  .brand { display: inline-flex; gap: 10px; align-items: center; font-weight: 760; font-size: 19px; color: var(--ink); text-decoration: none; letter-spacing: -0.02em; justify-self: start; }
  /* the logo is dark red and black: in the dark theme it sits on a light chip so it can be read */
  .tz-logo { display: block; height: 36px; width: auto; }
  :global(:root[data-theme="dark"]) .tz-logo { background: #f1f2f4; border-radius: 8px; padding: 2px 4px; box-sizing: content-box; height: 32px; }
  @media (prefers-color-scheme: dark) { :global(:root:not([data-theme="light"])) .tz-logo { background: #f1f2f4; border-radius: 8px; padding: 2px 4px; box-sizing: content-box; height: 32px; } }
  nav { gap: 4px; justify-self: end; flex-wrap: nowrap; }
  nav a { color: var(--muted); text-decoration: none; font-weight: 600; padding: 8px 12px; border-radius: 8px; transition: background-color 0.15s, color 0.15s; }
  nav a:hover { color: var(--ink); background: var(--accent-soft); }
  nav a[aria-current="page"] { color: var(--accent); background: var(--accent-soft); }
  nav a.lang[aria-disabled="true"] { opacity: 0.5; cursor: not-allowed; }
  .theme-btn { width: 38px; height: 38px; min-height: 0; padding: 0; border-radius: 8px; color: var(--muted); }
  .app { position: relative; display: inline-flex; align-items: center; gap: 8px; padding: 10px 26px; border-radius: 999px; font-weight: 720; font-size: 16px; text-decoration: none;
    background: var(--accent) var(--grad); color: var(--accent-ink); box-shadow: inset 0 1px 0 rgb(255 255 255 / 0.2), var(--glow);
    transition: box-shadow 0.2s, transform 0.15s, filter 0.15s; }
  .app:hover { filter: brightness(1.08) saturate(1.1); transform: translateY(-1px); }
  .app:active { transform: translateY(0); }
  /* on its page: a ring in the header's colour, then the accent */
  .app[aria-current="page"] { box-shadow: 0 0 0 3px var(--surface), 0 0 0 5px var(--accent), var(--glow); }
  /* running: a bright green dot with a white rim on the pill's corner */
  .app .dot { position: absolute; top: 3px; right: 3px; color: var(--live-dot); width: 10px; height: 10px; outline: 2px solid rgb(255 255 255 / 0.9); }
  .sr { position: absolute; width: 1px; height: 1px; overflow: hidden; clip-path: inset(50%); white-space: nowrap; }
  main { min-height: 62vh; }
  footer { border-top: 1px solid var(--line); margin-top: 56px; background: linear-gradient(180deg, var(--surface-2), var(--bg) 70%); position: relative; }
  footer::before { content: ""; position: absolute; inset: -1px 0 auto; height: 2px; background: var(--grad); opacity: 0.7; }
  .foot { padding-block: 32px 36px; display: grid; gap: 24px; }
  .cols { display: grid; grid-template-columns: repeat(auto-fit, minmax(min(210px, 100%), 1fr)); gap: 24px; }
  .col h3 { font-size: 12px; letter-spacing: 0.1em; text-transform: uppercase; color: var(--muted); font-weight: 650; margin-bottom: 10px; }
  .col ul { list-style: none; margin: 0; padding: 0; display: grid; gap: 6px; }
  .col a { text-decoration: none; font-weight: 580; }
  .col a:hover { text-decoration: underline; }
  .col .muted { font-weight: 400; }
  .col .ext { display: inline-flex; align-items: center; gap: 7px; }
  .fine a.plain { color: inherit; text-decoration: none; }
  .fine a.plain:hover { text-decoration: underline; }
  .fine { width: 100%; max-width: none; font-size: 12.5px; padding-top: 16px; border-top: 1px solid var(--line); }
  .fine > span { display: block; max-width: 90ch; margin-inline: auto; text-align: center; }
  @media (max-width: 600px) {
    .top-in { padding-block: 8px; gap: 8px; }
    /* touch targets: the brand and the nav links get the full 44 px row; the brand shrinks to its mark */
    .brand, nav a, .app { min-height: 44px; display: inline-flex; align-items: center; }
    .brand { font-size: 0; gap: 0; }
    nav a { padding-inline: 10px; }
    .theme-btn { width: 44px; height: 44px; }
    .app { padding-inline: 18px; }
  }
  /* this fork's header has its logo and the other language too: "about" (also in the footer) goes first, then the two-lens mark */
  @media (max-width: 480px) { .hide-xs { display: none !important; } }
  @media (max-width: 411px) { .brand svg { display: none; } }
</style>
