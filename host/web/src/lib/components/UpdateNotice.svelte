<script lang="ts">
  // "A new version is ready": the switch happens only on this click, never during an operation.
  import { app } from "#web/app.svelte.ts";
  import { updates } from "#web/update.svelte.ts";
</script>

{#if (updates.waiting || updates.stale) && !updates.dismissed}
  <div class="update" role="status">
    <p>
      <strong>{updates.stale ? "tinkerglass ถูกอัปเดตในแท็บอื่นแล้ว" : "tinkerglass รุ่นใหม่พร้อมแล้ว"}</strong>
      {#if app.busy}โหลดหน้าใหม่เมื่อ “{app.busy}” เสร็จ{:else if updates.blocked}แท็บ tinkerglass อีกแท็บกำลังทำงานอยู่ โหลดหน้าใหม่เมื่อแท็บนั้นเสร็จ{:else if app.dev}การโหลดหน้าใหม่จะตัดการเชื่อมต่อกับแว่น ต้องเชื่อมต่ออีกครั้งหลังจากนั้น{/if}
    </p>
    <div class="row">
      <button class="primary" onclick={() => updates.reload()} disabled={!!app.busy}>โหลดหน้าใหม่</button>
      <button class="link" onclick={() => (updates.dismissed = true)}>ไว้ทีหลัง</button>
    </div>
  </div>
  <!-- room to scroll the end of the page out from under the notice -->
  <div class="room" aria-hidden="true"></div>
{/if}

<style>
  .update {
    position: fixed; z-index: 15; right: 16px; bottom: max(16px, env(safe-area-inset-bottom, 0px)); max-width: 420px;
    display: grid; gap: 10px; padding: 14px 16px; border-radius: var(--r);
    background: var(--surface); border: 1px solid var(--accent); box-shadow: 0 10px 30px rgb(0 0 0 / 0.18);
    font-size: 14px;
  }
  .room { height: 150px; }
  @media (max-width: 600px) { .update { left: 12px; right: 12px; bottom: max(12px, env(safe-area-inset-bottom, 0px)); max-width: none; } }
</style>
