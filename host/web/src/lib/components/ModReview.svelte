<script lang="ts">
  import type { LocalPlan, MarketplaceChange, MarketplacePlan } from "#core/mod/plan.ts";
  import { changeAction, platformAction, reviewWarnings } from "#web/mod-review.ts";
  import Icon from "./Icon.svelte";
  import { OWN_MODS } from "#web/site.ts";

  let { prepared, localIds = [], trustedIds = [], currentVersion = null, downgrade = false, endsTry = false }: {
    prepared: LocalPlan | MarketplacePlan; localIds?: string[]; trustedIds?: string[];
    /** tinkerglass' version on the goggles, null when it is not installed */
    currentVersion?: string | null;
    downgrade?: boolean;
    /** a temporary install is running: a persistent install ends it first */
    endsTry?: boolean;
  } = $props();
  const platform = $derived(platformAction(currentVersion, prepared.plan.version, downgrade));
  const platformLabels = { install: "ติดตั้ง", keep: "คงเดิม", update: "อัปเดต", downgrade: "ถอยรุ่น" };
  const warnings = $derived(reviewWarnings(prepared, trustedIds));
  const names = $derived(new Map(prepared.plan.mods.map(({ manifest }) => [manifest.id, manifest.name])));
  const labels: Record<LocalPlan["changes"][number]["action"] | MarketplaceChange["action"] | "downgrade", string> = {
    keep: "คงเดิม", add: "เพิ่ม", update: "อัปเดต", "replace-source": "เปลี่ยนแหล่งที่มา", migrate: OWN_MODS ? "ใช้ตัวที่มากับเว็บนี้" : "ย้ายเข้าคลัง mod",
    remove: "ลบออก", downgrade: "ถอยรุ่น", "add-local": "เพิ่มตัวที่มากับเว็บนี้", "replace-with-local": "ใช้ตัวที่มากับเว็บนี้",
  };
  const changed = $derived(prepared.changes.filter((change) => changeAction(change) !== "keep"));
  const kept = $derived(prepared.changes.filter((change) => changeAction(change) === "keep"));
  const unchangedSummary = $derived.by(() => {
    const parts: string[] = [];
    if (platform === "keep") parts.push("tinkerglass");
    if (kept.length) parts.push(`mod ${kept.length} ตัว`);
    return `ไม่เปลี่ยน (${parts.join(" + ")})`;
  });
</script>

{#snippet platformCard()}
  <li class="change">
    <div class="change-head">
      <div class="title"><strong>tinkerglass</strong><span class="small muted">ระบบหลัก</span></div>
      <span class="pill" class:idle={platform === "keep"} class:warn={platform === "downgrade"}
        class:accent={platform === "install" || platform === "update"}>{platformLabels[platform]}</span>
    </div>
    <div class="versions">
      <span><span class="muted small">ตอนนี้</span> {currentVersion ?? "ยังไม่ได้ติดตั้ง"}</span>
      <span aria-hidden="true">→</span>
      <span><span class="muted small">จะเป็น</span> {prepared.plan.version}</span>
    </div>
  </li>
{/snippet}

{#snippet modChange(change: LocalPlan["changes"][number] | MarketplaceChange)}
  {@const action = changeAction(change)}
  <li class="change">
    <div class="change-head">
      <div class="title"><strong>{names.get(change.id) ?? change.id}</strong><span class="small muted mono">{change.id}</span></div>
      <span class="pill" class:idle={action === "keep"} class:warn={action === "remove" || action === "downgrade"}
        class:accent={action !== "keep" && action !== "remove" && action !== "downgrade"}>{labels[action]}</span>
    </div>
    <div class="versions">
      <span><span class="muted small">ตอนนี้</span> {change.from?.version ?? "ยังไม่ได้ติดตั้ง"}</span>
      <span aria-hidden="true">→</span>
      <span><span class="muted small">จะเป็น</span> {change.to?.version ?? "ถูกลบออก"}</span>
    </div>
    {#if change.to?.capabilities.length}<p class="small"><strong>สิ่งที่ mod แจ้งว่าจะทำ:</strong> {change.to.capabilities.join("; ")}</p>{/if}
    {#if change.to?.panel}<p class="small muted">มีหน้าตั้งค่าบนเว็บมาด้วย</p>{/if}
    <details>
      <summary>แหล่งที่มาและการตรวจสอบ</summary>
      {#each [{ label: "Current", text: "ตอนนี้", value: change.from }, { label: "Planned", text: "จะเป็น", value: change.to }] as item (item.label)}
        {#if item.value}
          <div class="source">
            <strong>{item.text}</strong>
            {#if item.value.identity}
              <span>{item.value.identity.source} · {item.value.identity.tag}</span>
              <code>sha256:{item.value.identity.sha256}</code>
            {:else if item.value.localSha256}
              <span>{OWN_MODS || (item.label === "Planned" && localIds.includes(change.id)) ? "มากับเว็บนี้" : "ไฟล์ ZIP ในเครื่องนี้"}</span><code>sha256:{item.value.localSha256}</code>
            {:else}
              <span>{item.label === "Current" ? "ติดตั้งแบบเก่าหรือจากเครื่อง ไม่ทราบแหล่งที่มา" : "มากับเว็บนี้"}</span>
            {/if}
          </div>
        {/if}
      {/each}
    </details>
  </li>
{/snippet}

<div class="review">
  <div class="review-header">
    <div><span class="eyebrow">รายการที่เตรียมไว้</span><h3>ยืนยันสิ่งที่จะเปลี่ยน</h3></div>
    <span class="small muted mono">{prepared.plan.dir}</span>
  </div>
  {#if warnings.experimental.length}
    <div class="note warn" role="alert">
      <Icon name="alert" />
      <strong>mod ทดลอง</strong>
      <span>{warnings.experimental.join(", ")} ถูกระบุว่าเป็น mod ทดลอง อาจทำงานไม่เป็นไปตามที่คาด</span>
    </div>
  {/if}
  {#if warnings.untrusted.length}
    <div class="note warn" role="alert">
      <Icon name="shield" />
      <strong>ตรวจดู mod จากผู้พัฒนาภายนอก</strong>
      <span>{warnings.untrusted.join(", ")} ไม่ได้มาจากทีม tinkerglass หรือผู้ดูแลโครงการ ตรวจดูแหล่งที่มาก่อน เพราะ mod ทำงานด้วยสิทธิ์ระดับเครื่องของแว่น</span>
    </div>
  {/if}
  {#if endsTry || platform !== "keep" || changed.length}
    <ul class="changes" aria-label="สิ่งที่จะเปลี่ยน">
      {#if endsTry}
        <li class="change">
          <div class="change-head">
            <div class="title"><strong>ติดตั้งชั่วคราว</strong><span class="small muted">ขั้นแรก</span></div>
            <span class="pill warn">เลิกลอง</span>
          </div>
          <p class="small muted">
            การติดตั้งถาวรจะเลิกการติดตั้งชั่วคราวที่กำลังทำงานอยู่ก่อน: แว่นกลับไปเมนูเดิมของ DJI
            แล้วจึงติดตั้งตามรายการนี้ ถ้าติดตั้งไม่สำเร็จ แว่นจะยังมีสิ่งที่เคยมีอยู่
            ก่อนการติดตั้งชั่วคราว
          </p>
        </li>
      {/if}
      {#if platform !== "keep"}{@render platformCard()}{/if}
      {#each changed as change (change.id)}{@render modChange(change)}{/each}
    </ul>
  {:else}
    <p class="small muted">ไม่มีอะไรเปลี่ยน</p>
  {/if}
  {#if platform === "keep" || kept.length}
    <details class="unchanged">
      <summary>{unchangedSummary}</summary>
      <ul class="changes" aria-label="รายการที่ไม่เปลี่ยน">
        {#if platform === "keep"}{@render platformCard()}{/if}
        {#each kept as change (change.id)}{@render modChange(change)}{/each}
      </ul>
    </details>
  {/if}
  {#each prepared.plan.warnings as warning}
    <p class="note warn" role="alert">{warning}</p>
  {/each}
</div>

<style>
  .review { display: grid; gap: 14px; min-width: 0; }
  .review-header { display: flex; flex-wrap: wrap; align-items: end; justify-content: space-between; gap: 10px; }
  .review-header > div { display: grid; gap: 6px; }
  .review-header .mono { overflow-wrap: anywhere; }
  .changes { display: grid; gap: 10px; list-style: none; padding: 0; margin: 0; }
  .change { display: grid; gap: 10px; min-width: 0; padding: 14px 16px; border: 1px solid var(--line);
    border-radius: var(--r-sm); background: var(--surface-2); overflow-wrap: anywhere; }
  .change-head { display: flex; justify-content: space-between; align-items: flex-start; gap: 10px; }
  .title { display: flex; flex-wrap: wrap; align-items: baseline; gap: 4px 10px; min-width: 0; }
  .versions { display: flex; flex-wrap: wrap; align-items: baseline; gap: 8px; }
  details { font-size: 13px; border-top: 1px solid var(--line-strong); padding-top: 8px; }
  details.unchanged { border-top: 0; padding-top: 0; }
  details.unchanged > summary { cursor: pointer; font-weight: 560; }
  details.unchanged > .changes { margin-top: 10px; }
  summary { color: var(--muted); }
  .source { display: grid; gap: 3px; padding-top: 8px; }
  code { overflow-wrap: anywhere; }
</style>
