<script lang="ts">
  import { onMount } from "svelte";
  import { app, localModIds, localMods } from "#web/app.svelte.ts";
  import { OWN_MODS } from "#web/site.ts";
  import ModCatalog from "#web/components/ModCatalog.svelte";
  import ErrorNote from "#web/components/ErrorNote.svelte";

  let localError = $state("");
  const locals = $derived(
    localMods.map(({ id, directory }) => ({
      id,
      directory,
      manifest: app.bundle?.meta.mods.find((mod) => mod.manifest.id === id)
        ?.manifest,
    })),
  );

  async function loadLocalMods() {
    localError = "";
    try {
      await app.loadBundle();
    } catch (e) {
      localError = e instanceof Error ? e.message : String(e);
    }
  }
  onMount(() => {
    if (localModIds.length) void loadLocalMods();
  });
</script>

<svelte:head><title>TinkerGlass Mod Tangzlol_FPV — {OWN_MODS ? "mod ของรุ่นนี้" : "คลัง mod"}</title></svelte:head>

<section class="wrap stack page">
  <h1>{OWN_MODS ? "mod ของรุ่นนี้" : "คลัง mod"}</h1>
  {#if localError}<ErrorNote title="โหลดรายละเอียด mod ในเครื่องไม่สำเร็จ" text={localError} onretry={loadLocalMods} />{/if}
  <ModCatalog {locals} browseAllWhenDisconnected />
</section>

<style>
  .page {
    padding-block: 32px 40px;
  }
</style>
