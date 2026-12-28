<script lang="ts">
  import Icon from "./Icon.svelte";
  import VerifiedBadge from "./VerifiedBadge.svelte";
  import { isTrusted, type ModTrust } from "#core/mod/trust.ts";
  import { trustReasonTh } from "#web/core-th.ts";
  let { stars = null, downloads = null, attestations = null, trust }: {
    stars?: number | null; downloads?: number | null; attestations?: number | null; trust?: ModTrust;
  } = $props();
  const trusted = $derived(!!trust && isTrusted(trust));
  const reason = $derived(trust ? trustReasonTh(trust, attestations) : "การรับรอง (attestation) ของการ build (ไม่ได้ตรวจสอบที่นี่)");
</script>

{#if stars !== null}
  <span class="stat" role="img" aria-label={`${stars} ดาว`} title="ดาวบน GitHub">
    <span class="star"><Icon name="star" size={14} /></span>{stars}
  </span>
{/if}
{#if downloads !== null}
  <span class="stat" role="img" aria-label={`ดาวน์โหลดผ่านคลัง mod นี้ ${downloads} ครั้ง`} title="จำนวนดาวน์โหลดผ่านคลัง mod นี้">
    <Icon name="download" size={14} />{downloads}
  </span>
{/if}
{#if attestations !== null}
  <span class="stat" role="img" aria-label={`การรับรอง (attestation) ${attestations} รายการ ${reason}`} title={reason}>
    <span class="trust" class:ok={trusted}><VerifiedBadge size={16} /></span>{attestations}
  </span>
{/if}

<style>
  .stat { display: inline-flex; align-items: center; gap: 4px; padding: 4px 9px; border-radius: 6px;
    background: var(--surface-2); color: var(--muted); font-size: 12px; font-weight: 600; }
  .trust { display: inline-flex; color: var(--muted); }
  .trust.ok { color: var(--ok); }
  .star { display: inline-flex; color: var(--star); }
</style>
