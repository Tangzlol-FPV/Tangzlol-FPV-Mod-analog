<script lang="ts">
  import { onMount } from "svelte";
  import type { PanelClient } from "#tg/panel";
  import { AP_ADDRESS, BANDS, CHANNELS_5G, DEFAULTS, FALLBACK_COUNTRY, fromConfig, invalid, LIMITS, problems, pskState, toConfig, type Band, type Field, type Network } from "./settings.ts";
  import { thai } from "./th.ts";

  let { client }: { client: PanelClient } = $props();
  let stored = $state<Record<string, string>>({});
  /** Text being typed that is not saved (yet, or because the check refuses it). */
  let typed = $state<Partial<Record<Field, string>>>({});
  /** Fields left with text the check refuses: their error shows, also while typing on. */
  let refused = $state<Partial<Record<Field, true>>>({});
  let showPsk = $state(false);
  let busy = $state(false);
  let ready = $state(false);
  let message = $state("");
  let readMessage = $state("");

  const n = $derived(fromConfig(stored));
  const ap = $derived(n.mode === "hotspot");
  const fiveGhz = $derived(ap ? n.hotspot_5g : n.band !== "24");
  const sf = $derived(ap ? "ap_ssid" : "ssid");
  const pf = $derived(ap ? "ap_psk" : "psk");
  const psk = $derived(pskState(n[pf]));
  const locked = $derived(busy || !ready);
  const channels = Array.from({ length: LIMITS.channelMax - LIMITS.channelMin + 1 }, (_, i) => LIMITS.channelMin + i);
  const BAND_TEXT: Record<Band, string> = {
    both: "ทั้งสองย่าน: 2.4 และ 5 GHz ช่องไหนก็ได้",
    "5low": "5 GHz ช่อง 36 ถึง 48",
    "5": "5 GHz ที่ต่ำกว่า 5.725 GHz",
    "24": "2.4 GHz เท่านั้น",
  };
  const refusals = $derived(Object.fromEntries(Object.entries(problems(n)).map(([f, why]) => [f, thai(why)])) as Partial<Record<Field, string>>);

  let reads = 0;
  let active = true;
  async function readConfig() {
    if (busy) return;
    const read = ++reads;
    try {
      const config = await client.getConfig();
      if (active && read === reads) { stored = config; ready = true; readMessage = ""; }
    } catch (error) {
      if (active && read === reads) readMessage = error instanceof Error ? error.message : String(error);
    }
  }
  onMount(() => {
    void readConfig();
    const timer = setInterval(() => void readConfig(), 5000);
    return () => { active = false; clearInterval(timer); };
  });

  const shown = (f: Field) => typed[f] ?? String(n[f]);
  const error = (f: Field) => (refused[f] && typed[f] !== undefined ? thai(invalid(f, typed[f]) ?? "") : null);

  async function save(f: Field, v: Network[Field]) {
    const values = toConfig({ [f]: v });
    busy = true;
    message = "";
    ++reads;
    try {
      await client.setConfig(values);
      if (!active) return;
      stored = { ...stored, ...values };
      if (typed[f] === undefined || typed[f] === String(v)) {
        delete typed[f];
        delete refused[f];
      }
    } catch (error) {
      if (active) message = error instanceof Error ? error.message : String(error);
    } finally {
      if (active) { busy = false; void readConfig(); }
    }
  }
  /** A text field: saved when it is left with text that passes the check, else kept with the reason. */
  function typing(f: "ssid" | "psk" | "ap_ssid" | "ap_psk" | "country", v: string, left: boolean) {
    typed[f] = v;
    if (!left) return;
    if (invalid(f, v)) refused[f] = true;
    else void save(f, v);
  }
</script>

<section class="stack net" aria-labelledby="network-settings">
  <h4 id="network-settings">Network</h4>
  <label class="small field mode">โหมด
    <select id="network-mode" value={n.mode} disabled={locked} onchange={(e) => save("mode", e.currentTarget.value as Network["mode"])}>
      <option value="hotspot">Hotspot: แว่นปล่อย Wi-Fi เอง</option>
      <option value="join">Join: แว่นเข้าร่วม Wi-Fi ของคุณ</option>
    </select>
  </label>

  <p class="small muted">โหมดเป็นตัวเลือกวิธีเชื่อมต่อ ส่วนสวิตช์บนสุดของ More → tinkerglass → Mods → Network บนแว่นใช้เปิดและปิด ชื่อและรหัสผ่านตั้งที่นี่ เพราะแว่นไม่มีคีย์บอร์ด</p>

  {#if n.mode === "hotspot" && psk === "default"}
    <div class="note warn small" role="alert">
      <strong>รหัสผ่าน hotspot ยังเป็นค่าเริ่มต้นที่ใครก็รู้ คือ <code>{DEFAULTS.ap_psk}</code></strong>
      <span>ใครที่อยู่ใกล้และรู้รหัสนี้ (มีเขียนไว้ใน README) เข้า hotspot ได้ ตั้งรหัสของคุณเองด้านล่าง</span>
    </div>
  {:else if psk === "open"}
    <div class="note warn small" role="alert">
      <strong>ไม่มีรหัสผ่าน: {n.mode === "hotspot" ? "hotspot เปิดให้ทุกคน" : "เครือข่ายเปิดให้ทุกคน"}</strong>
      <span>ใครที่อยู่ในระยะก็เข้าได้</span>
    </div>
  {/if}

  {#if fiveGhz}
    <div class="note warn small" role="alert">
      <strong>Wi-Fi 5 GHz ในแว่นอาจรบกวนโดรน DJI และภาพ analog</strong>
      <span>ถ้าไม่จำเป็นต้องใช้ 5 GHz {ap ? "ให้ปิด hotspot 5 GHz" : "ให้ตั้งย่านความถี่ที่เข้าร่วมเป็น 2.4 GHz"}</span>
    </div>
  {/if}

  <div class="grid">
    <label class="small field">{n.mode === "hotspot" ? "ชื่อ hotspot" : "ชื่อเครือข่าย"}
      <input id="network-ssid" type="text" value={shown(sf)} disabled={locked} autocomplete="off" spellcheck="false"
        aria-invalid={!!error(sf)} oninput={(e) => typing(sf, e.currentTarget.value, false)} onchange={(e) => typing(sf, e.currentTarget.value, true)} />
      {#if error(sf)}<span class="err">ยังไม่ได้บันทึก: {error(sf)}</span>
      {:else if refusals[sf] && typed[sf] === undefined}<span class="err">{n.mode === "hotspot" ? "hotspot " : "การเชื่อมต่อ"}จะไม่เริ่ม: ชื่อ{n.mode === "hotspot" ? " hotspot " : "เครือข่าย"}{refusals[sf]}</span>
      {:else}<span class="muted">1 ถึง {LIMITS.ssidMax} ไบต์ ห้ามใช้เครื่องหมายคำพูดหรือ backslash</span>{/if}
    </label>
    <div class="field small">
      <label for="network-psk">{n.mode === "hotspot" ? "รหัสผ่าน hotspot" : "รหัสผ่านเครือข่าย"}</label>
      <div class="row nowrap">
        <input id="network-psk" type={showPsk ? "text" : "password"} value={shown(pf)} disabled={locked} autocomplete="off" spellcheck="false"
          aria-invalid={!!error(pf)} oninput={(e) => typing(pf, e.currentTarget.value, false)} onchange={(e) => typing(pf, e.currentTarget.value, true)} />
        <button type="button" class="ghost" onclick={() => (showPsk = !showPsk)} aria-pressed={showPsk}>{showPsk ? "ซ่อน" : "แสดง"}</button>
      </div>
      {#if error(pf)}<span class="err">ยังไม่ได้บันทึก: {error(pf)}</span>
      {:else}<span class="muted">{LIMITS.pskMin} ถึง {LIMITS.pskMax} ตัวอักษร ASCII ห้ามใช้เครื่องหมายคำพูดหรือ backslash เว้นว่าง: เครือข่ายไม่มีรหัสผ่าน</span>{/if}
    </div>
    {#if n.mode === "hotspot"}
      <label class="small field"><span>hotspot 5 GHz</span>
        <input id="network-hotspot-5g" type="checkbox" checked={n.hotspot_5g} disabled={locked} onchange={(e) => save("hotspot_5g", e.currentTarget.checked)} />
      </label>
      {#if n.hotspot_5g}
        <label class="small field">ช่อง 5 GHz
          <select id="network-channel-5g" value={n.channel_5g} disabled={locked} onchange={(e) => save("channel_5g", e.currentTarget.value)}>
            {#each CHANNELS_5G as c (c)}<option value={c}>{c}</option>{/each}
          </select>
          {#if refusals.channel_5g}<span class="err">hotspot จะไม่เริ่ม: ช่อง {n.channel_5g} {refusals.channel_5g}</span>{/if}
        </label>
      {:else}
        <label class="small field">ช่อง 2.4 GHz
          <select id="network-channel" value={n.channel} disabled={locked} onchange={(e) => save("channel", Number(e.currentTarget.value))}>
            {#each channels as c (c)}<option value={c}>{c}</option>{/each}
          </select>
          {#if refusals.channel}<span class="err">hotspot จะไม่เริ่ม: ช่อง {n.channel} {refusals.channel}</span>{/if}
        </label>
      {/if}
      <label class="small field">ประเทศของ hotspot
        <input id="network-country" type="text" maxlength="2" value={shown("country")} disabled={locked} autocomplete="off" spellcheck="false"
          aria-invalid={!!error("country")} oninput={(e) => typing("country", e.currentTarget.value, false)} onchange={(e) => typing("country", e.currentTarget.value, true)} />
        {#if error("country")}<span class="err">ยังไม่ได้บันทึก: {error("country")}</span>{/if}
        {#if refusals.country}<span class="err">ประเทศที่บันทึกไว้ {refusals.country}</span>{/if}
        <span class="muted">เว้นว่างจะใช้ {FALLBACK_COUNTRY} ใส่ประเทศที่คุณใช้แว่นอยู่ และตรวจกฎในพื้นที่ก่อนใช้กลางแจ้ง</span>
      </label>
    {:else}
      <label class="small field">ย่านความถี่ที่เข้าร่วม
        <select id="network-band" value={n.band} disabled={locked} onchange={(e) => save("band", e.currentTarget.value as Band)}>
          {#each BANDS as b (b)}<option value={b}>{BAND_TEXT[b]}</option>{/each}
        </select>
      </label>
    {/if}
  </div>

  <p class="small muted">
    เปิดด้วยสวิตช์บนสุดของ More → tinkerglass → Mods → Network บนแว่น (สวิตช์เดียวกันใช้ปิด ถ้าเชื่อมต่อไม่ได้หน้านั้นจะบอกสาเหตุ) จากนั้น Screen Cast จะส่งภาพผ่านเครือข่ายนี้ การตั้งค่าเหล่านี้มีผลทันที: ถ้าเชื่อมต่ออยู่จะเชื่อมต่อใหม่ด้วยค่าใหม่
    {#if n.mode === "hotspot"}ที่อยู่ของแว่นบน hotspot คือ <span class="mono">{AP_ADDRESS}</span>{:else}ที่อยู่ของแว่นได้มาจากเครือข่ายของคุณ (ดูได้ในเราเตอร์){/if}
    ดู Screen Cast ด้วย <code>tg screencast --discover</code> ภาพที่ส่งไม่มีรหัสผ่าน ใครที่อยู่ในเครือข่ายนี้ก็ดูได้
  </p>
  {#if readMessage}<p role="alert">{readMessage}</p>{/if}
  {#if message}<p role="alert">{message}</p>{/if}
</section>

<style>
  .net { gap: 12px; min-width: 0; }
  .mode { max-width: 460px; }
  select { width: 100%; min-width: 0; }
  h4 { font-size: 15px; margin: 0; }
  .grid { display: grid; gap: 12px; grid-template-columns: repeat(auto-fit, minmax(min(220px, 100%), 1fr)); max-width: 720px; }
  .field { display: grid; gap: 5px; font-weight: 560; align-content: start; min-width: 0; }
  .field > span { font-weight: 400; }
  .nowrap { flex-wrap: nowrap; gap: 6px; min-width: 0; }
  .nowrap input { flex: 1; min-width: 0; }
  input[aria-invalid="true"] { border-color: var(--bad); }
  .err { color: var(--bad); }
</style>
