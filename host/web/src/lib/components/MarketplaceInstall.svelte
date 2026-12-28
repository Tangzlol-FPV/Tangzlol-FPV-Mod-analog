<script lang="ts">
  import { onDestroy, onMount } from "svelte";
  import { goto } from "$app/navigation";
  import { resolve } from "$app/paths";
  import { app, localMods, type MarketplacePreview } from "#web/app.svelte.ts";
  import { fitsRamInstall } from "#core/plan.ts";
  import { OWN_MODS } from "#web/site.ts";
  import { device, targetPlatform } from "#core/contract.ts";
  import type { KnownMod } from "#core/mod/proxy.ts";
  import type { InstalledMods } from "#core/mod/installed.ts";
  import {
    DEFAULT_MODS,
    fromElsewhere,
    isLegacyMod,
    compatibleManifest,
    marketplaceSelection,
    modSelectionKey,
    modVariantKey,
    startingMods,
  } from "#web/mod-catalog.ts";
  import AddRepository from "./AddRepository.svelte";
  import ModCatalog from "./ModCatalog.svelte";
  import ErrorNote from "./ErrorNote.svelte";
  import ExperimentalWarning from "./ExperimentalWarning.svelte";
  import InstallSpace from "./InstallSpace.svelte";
  import ModReview from "./ModReview.svelte";
  import UsbClaimNote from "./UsbClaimNote.svelte";

  let selectedMods = $state<KnownMod[]>([]);
  let selectedLocal = $state<string[]>([]);
  let files = $state<File[]>([]);
  let remove = $state<string[]>([]);
  let busy = $state(false);
  let adding = $state(false);
  let error = $state("");
  let catalogRevision = $state(0);
  let preview = $state<MarketplacePreview | null>(null);
  let snapshot = $state<InstalledMods | null>(null);
  let snapshotLoading = $state(true);
  let snapshotError = $state("");
  const installed = $derived(snapshot?.mods ?? []);
  const locals = $derived(
    localMods.map(({ id, directory }) => ({
      id,
      directory,
      manifest: app.bundle?.meta.mods.find((mod) => mod.manifest.id === id)
        ?.manifest,
    })),
  );
  const selected = $derived(selectedMods.map(modSelectionKey));
  const selectedVariants = $derived(
    Object.fromEntries(
      selectedMods.map((mod) => [modSelectionKey(mod), modVariantKey(mod)]),
    ),
  );
  const sources = $derived([
    ...new Set(selectedMods.map((mod) => mod.source.url)),
  ]);

  async function loadInstalled() {
    snapshotLoading = true;
    snapshotError = "";
    try {
      snapshot = await app.installedSnapshot();
    } catch (e) {
      snapshotError = e instanceof Error ? e.message : String(e);
    } finally {
      snapshotLoading = false;
    }
  }
  // a site with its own mods: what starts out ticked, once, as the bundled first install does (mod-catalog.ts)
  let defaultsDone = false;
  let finderAdded = $state(false);
  $effect(() => {
    if (!OWN_MODS || defaultsDone || snapshotLoading || snapshotError || !app.bundle) return;
    defaultsDone = true;
    // only what the list below shows for this firmware
    const ticked = startingMods(locals, installed, !app.status?.installed, (manifest) =>
      compatibleManifest(manifest, app.fw?.platform ?? targetPlatform(), app.fw?.version ?? "", false, app.bundle?.meta.sdk ?? device.sdk));
    selectedLocal = ticked;
    finderAdded = installed.length > 0 && ticked.length > 0;
  });
  onMount(() => {
    void loadInstalled();
    if (localMods.length) void app.loadBundle().catch(() => {});
  });
  onDestroy(() => {
    void app.releaseMarketplace();
  });

  function toggleMod(mod: KnownMod, isSelected: boolean) {
    const next = marketplaceSelection(
      mod,
      isSelected,
      installed,
      selectedMods,
      remove,
    );
    selectedMods = next.requests;
    remove = next.removed;
    selectedLocal = selectedLocal.filter((id) => id !== mod.id);
    preview = null;
  }
  function toggleLocal(id: string) {
    const wasSelected = selectedLocal.includes(id);
    selectedLocal = wasSelected
      ? selectedLocal.filter((item) => item !== id)
      : [...selectedLocal, id];
    selectedMods = selectedMods.filter((item) => item.id !== id);
    remove =
      wasSelected && installed.some((item) => item.id === id)
        ? [...new Set([...remove, id])]
        : remove.filter((item) => item !== id);
    preview = null;
  }
  function selectVersion(mod: KnownMod) {
    const key = modSelectionKey(mod);
    const previous = installed.find(
      (item) =>
        item.id === mod.id && item.release?.identity.source === mod.source.url,
    );
    if (
      selected.includes(key) ||
      (previous && !remove.includes(mod.id) && !selectedLocal.includes(mod.id))
    ) {
      selectedMods = selectedMods.filter((item) => item.id !== mod.id);
      if (
        !previous?.release ||
        previous.release.identity.tag !== mod.tag ||
        previous.release.identity.sha256 !== mod.sha256
      )
        selectedMods = [...selectedMods, mod];
    }
    preview = null;
  }
  function addMods(mods: KnownMod[]) {
    for (const mod of mods) {
      selectedMods = [
        ...selectedMods.filter((item) => item.id !== mod.id),
        mod,
      ];
      selectedLocal = selectedLocal.filter((id) => id !== mod.id);
      remove = remove.filter((id) => id !== mod.id);
    }
    preview = null;
    catalogRevision++;
  }
  function removeSource(url: string) {
    selectedMods = selectedMods.filter((mod) => mod.source.url !== url);
    preview = null;
  }
  function keepVersion(id: string) {
    selectedMods = selectedMods.filter((mod) => mod.id !== id);
    remove = remove.filter((item) => item !== id);
    preview = null;
  }
  async function prepare() {
    busy = true;
    error = "";
    preview = null;
    const requested = selectedMods, removals = remove, chosenFiles = files, installed = snapshot, local = selectedLocal;
    try {
      const ready = await app.previewMarketplace(requested, removals, chosenFiles, installed, local);
      // a selection that changed while it ran makes this plan stale
      if (requested !== selectedMods || removals !== remove || chosenFiles !== files || installed !== snapshot || local !== selectedLocal) return;
      preview = ready;
    } catch (e) {
      error = e instanceof Error ? e.message : String(e);
    } finally {
      busy = false;
      catalogRevision++;
    }
  }
  function apply(ram: boolean) {
    if (!preview) return;
    const selected = preview.prepared.plan.mods
      .filter((mod) => !mod.manifest.id.startsWith("core."))
      .map((mod) => mod.manifest.id);
    void app.install(selected, {
      ram,
      marketplace: preview,
      downgrade: !!preview.downgrade,
    });
  }
</script>

<div class="install-page">
  <header class="card intro">
    <div class="heading">
      <span class="eyebrow">{OWN_MODS ? "mod ของรุ่นนี้" : "คลัง mod"}</span>
      <h2>{installed.length ? "ติดตั้งหรือลบ mod" : "ติดตั้ง mod"}</h2>
      <p class="muted">
        ติ๊กเลือก mod ที่อยากติดตั้งหรือเก็บไว้ เอาติ๊กออกจาก mod ที่ติดตั้งอยู่เพื่อลบออก แล้วดูรายการที่จะเปลี่ยนก่อนยืนยัน
      </p>
    </div>
    {#if !app.status?.installed}<ExperimentalWarning />{/if}
    <p class="note warn">
      mod ทำงานด้วยสิทธิ์ระดับเครื่องของแว่น ตรวจดู repository หรือไฟล์ ZIP แต่ละตัวก่อน
      ติดตั้ง การตั้งค่าและข้อมูลยังอยู่ครบ
    </p>
  </header>

  <section class="section" aria-labelledby="marketplace-heading">
    <div class="section-heading">
      <h3 id="marketplace-heading">mod ที่มีให้เลือก</h3>
    </div>
    <p class="small muted">
      กดที่ชื่อ mod เพื่อดูรายละเอียดและ manifest
    </p>
    {#if installed.some((mod) => mod.incompatible)}
      <p class="note warn">
        {installed.filter((mod) => mod.incompatible).map((mod) => `${mod.id} ${mod.version}`).join(", ")}
        ทำมาสำหรับ tinkerglass รุ่นอื่น จึงเก็บไว้บนแว่นไม่ได้ ระบบเลือกรุ่นปัจจุบันของแต่ละตัวให้แล้ว
        ตัวที่ไม่มีรุ่นให้เลือกจะถูกเอาออก
      </p>
    {/if}
    {#if OWN_MODS && fromElsewhere(installed, locals.map((item) => item.id))}
      <p class="note info">
        mod บางตัวบนแว่นไม่ได้ติดตั้งจากเว็บนี้ ตัวที่ติ๊กอยู่จะถูกแทนด้วยรุ่นที่มากับเว็บนี้
        ถ้าอยากลบ mod ตัวไหนออกแทน ให้เอาติ๊กออก
      </p>
    {:else if installed.some(isLegacyMod)}
      <p class="note info">
        mod บางตัวที่ติดตั้งอยู่มาจากก่อนมีคลัง mod แต่ละตัวถูกเลือกคู่กับรุ่นของ mod เดียวกัน
        ในคลัง และจะถูกย้ายไปใช้รุ่นนั้น ถ้าอยากลบ mod ตัวไหนออกแทน
        ให้เอาติ๊กออก
      </p>
    {/if}
    {#if finderAdded}<p class="note info">
        ตัวหาโดรนตกแยกออกจาก Analog FPV เป็น mod ของตัวเองแล้ว (Lost drone finder) เลยติ๊กไว้ให้
        ถ้าไม่ใช้ ให้เอาติ๊กออก
      </p>{/if}
    {#if snapshotLoading}<p class="small muted" role="status">
        กำลังอ่าน mod ที่ติดตั้งอยู่…
      </p>
    {:else if snapshotError}<ErrorNote
        title="อ่าน mod ที่ติดตั้งอยู่ไม่ได้"
        text={snapshotError}
        onretry={loadInstalled}
      />
    {:else}
      <ModCatalog
        recommended={app.status?.installed ? [] : DEFAULT_MODS}
        onselect={toggleMod}
        onversion={selectVersion}
        onkeep={keepVersion}
        {selectedVariants}
        disabled={busy || adding}
        {selected}
        {installed}
        {locals}
        {selectedLocal}
        onselectLocal={toggleLocal}
        removed={remove}
        onselectInstalled={(id, isSelected) => {
          remove = isSelected
            ? [...new Set([...remove, id])]
            : remove.filter((item) => item !== id);
          selectedMods = selectedMods.filter((item) => item.id !== id);
          selectedLocal = selectedLocal.filter((item) => item !== id);
          preview = null;
        }}
        revision={catalogRevision}
      />
    {/if}
  </section>

  {#if app.allowUntrusted}
    <AddRepository
      {sources}
      disabled={busy || !!app.busy || snapshotLoading || !!snapshotError}
      onadd={addMods}
      onremove={removeSource}
      onbusychange={(value) => {
        adding = value;
      }}
    />
  {/if}

  {#if app.allowUntrusted}<section
      class="card options"
      aria-labelledby="zip-heading"
    >
      <div>
        <h3 id="zip-heading">เพิ่ม mod จากไฟล์ ZIP</h3>
        <p class="small muted">เลือกไฟล์ ZIP ของ mod ที่ไม่มีในรายการด้านบน</p>
      </div>
      <label class="source-input">
        ไฟล์ ZIP ของ mod
        <input
          type="file"
          accept=".zip,application/zip"
          multiple
          disabled={busy || adding}
          onchange={(e) => {
            files = Array.from(e.currentTarget.files ?? []);
            preview = null;
          }}
        />
      </label>
    </section>{/if}

  {#if !preview}
    <section class="card options" aria-labelledby="review-heading">
      <div class="heading">
        <span class="eyebrow">ขั้นต่อไป</span>
        <h2 id="review-heading">ตรวจดูสิ่งที่จะเปลี่ยน</h2>
        <p class="small muted">ดูให้ชัดว่าจะเกิดอะไรขึ้นบ้าง ก่อนที่จะติดตั้งอะไรลงแว่น</p>
      </div>
      {#if selectedLocal.length && !OWN_MODS}<p class="small muted">
          mod จากโฟลเดอร์ในเครื่องนี้ใช้ได้แค่แบบลอง จนกว่าจะปิดแล้วเปิดแว่นใหม่
        </p>{/if}
      <div class="row">
        <button
          class="primary"
          onclick={prepare}
          disabled={busy ||
            adding ||
            !!app.busy ||
            snapshotLoading ||
            !!snapshotError}
        >
          ดูก่อนติดตั้ง
        </button>
        {#if app.status?.installed}<button
            class="ghost"
            onclick={() => {
              app.screen = "overview";
              void goto(resolve("/app"));
            }}
            disabled={busy || adding || !!app.busy}
          >
            ยกเลิก
          </button>{/if}
      </div>
      {#if error}<ErrorNote
          title="เตรียมรายการดูก่อนติดตั้งไม่ได้"
          text={error}
          ondismiss={() => {
            error = "";
          }}
          scroll
        />{/if}
      {#if app.claimError !== null}<UsbClaimNote scroll />{/if}
      {#if app.error}<ErrorNote
          text={app.error}
          report
          ondismiss={() => {
            app.error = null;
          }}
          scroll
        />{/if}
    </section>
  {:else}
    <section class="card options" aria-label="รายการที่เตรียมไว้">
      {#if preview.downgrade}
        <p class="note warn" role="alert">
          tinkerglass จะถูกถอยกลับไปรุ่นเก่ากว่า: {preview.downgrade.from} → {preview.downgrade.to}
          ตรวจดู mod ที่จะเก็บไว้ก่อนติดตั้ง
        </p>
      {/if}
      <ModReview
        prepared={preview.prepared}
        localIds={selectedLocal}
        trustedIds={preview.trustedIds}
        currentVersion={preview.snapshot?.version ?? null}
        downgrade={!!preview.downgrade}
        endsTry={!!preview.snapshot?.ram}
      />
      {#if !preview.localBuild || OWN_MODS}<InstallSpace plan={preview.prepared.plan} />{/if}
      <div class="row">
        {#if !preview.localBuild || OWN_MODS}<button
            class:primary={!preview.downgrade}
            class:danger={!!preview.downgrade}
            onclick={() => apply(false)}
            disabled={busy ||
              adding ||
              !!app.busy}
          >
            {preview.downgrade
              ? "ถอยกลับรุ่นเก่าแบบถาวร"
              : preview.snapshot?.ram
                ? "เลิกลองแล้วติดตั้งตามรายการนี้"
                : "ติดตั้งตามรายการนี้"}
          </button>{/if}
        {#if app.backend.ram}<button
          onclick={() => apply(true)}
          disabled={busy ||
            adding ||
            !!app.busy ||
            !fitsRamInstall(preview.prepared.plan)}
        >
          ลองจนกว่าจะปิดแว่น
        </button>{/if}
        <button
          class="ghost"
          onclick={() => {
            preview = null;
          }}
          disabled={busy || !!app.busy}
        >
          ยกเลิก
        </button>
      </div>
      {#if !fitsRamInstall(preview.prepared.plan)}<ErrorNote
          title="ใหญ่เกินไปสำหรับการติดตั้งชั่วคราว"
          text="รายการนี้ใหญ่เกินขนาดที่ติดตั้งชั่วคราว (ในหน่วยความจำของแว่น) ได้"
        />{/if}
      {#if app.claimError !== null}<UsbClaimNote scroll />{/if}
      {#if app.error}<ErrorNote
          text={app.error}
          report
          ondismiss={() => {
            app.error = null;
          }}
          scroll
        />{/if}
    </section>
  {/if}
</div>

<style>
  .install-page,
  .section {
    display: grid;
    gap: 18px;
    min-width: 0;
  }
  .intro,
  .options {
    gap: 14px;
  }
  .section-heading {
    display: flex;
    flex-wrap: wrap;
    align-items: center;
    justify-content: space-between;
    gap: 10px;
  }
  .options h3 + p {
    margin-top: 5px;
  }
  .heading {
    display: grid;
    gap: 6px;
  }
  .heading p {
    margin: 0;
  }
  .source-input {
    display: grid;
    gap: 6px;
    min-width: 0;
    font-weight: 620;
  }
  input[type="file"] {
    width: 100%;
    min-width: 0;
  }
</style>
