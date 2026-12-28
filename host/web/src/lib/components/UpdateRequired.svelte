<script lang="ts">
  // The goggles run a tinkerglass whose control protocol is older than this app's: nothing else
  // is offered until it is updated (over ADB, which every version keeps on).
  import { goto } from "$app/navigation";
  import { resolve } from "$app/paths";
  import { app } from "#web/app.svelte.ts";
  import Icon from "./Icon.svelte";

  // installed mods are updated from a reviewed marketplace plan, as on the overview
  const update = () => {
    if ((app.status?.mods ?? []).some((m) => m.kind !== "core")) {
      app.screen = "marketplace";
      void goto(resolve("/app/install"));
    } else void app.install(app.update?.selection ?? app.selection(), { ram: false });
  };
</script>

<div class="note warn">
  <Icon name="alert" />
  <strong>อัปเดตแว่นก่อน</strong>
  <span>แว่นใช้ tinkerglass {app.outdated?.version || app.status?.version || ""} อยู่ ซึ่งเว็บนี้จัดการไม่ได้แล้ว การอัปเดตจะติดตั้ง
    {app.bundle?.meta.version ?? "รุ่นปัจจุบัน"} พร้อม mod ชุดเดิม การตั้งค่า{app.bootState === "on" ? "และการเริ่มเองตอนเปิดแว่น" : ""}ยังเหมือนเดิม</span>
  <div><button class="primary" onclick={update} disabled={!!app.busy || !app.bundle}><Icon name="download" size={18} /> อัปเดต</button></div>
</div>
