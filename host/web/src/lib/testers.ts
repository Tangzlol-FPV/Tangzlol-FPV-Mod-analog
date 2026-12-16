// Tangzlol-FPV Mod: the tester count (worker/testers.ts). After a try or an install that worked, the app sends
// one small report: a random id this browser keeps for itself, the kind and the bundle version. Nothing about the
// goggles or the person. Only the live site sends it (VITE_TZ_API set by build-tangzlol.sh, page on that origin),
// and not when the browser asks for no tracking (Do Not Track or Global Privacy Control).

/** the live site (site.ts FORK_SITE_URL; not imported, so node tests can load this file) */
const LIVE_ORIGIN = "https://tangzlol-fpv.com";
/** the API's path on the live site, both editions; "" in every other build */
const API_BASE: string = import.meta.env?.VITE_TZ_API ?? "";
export const TESTERS_API: string = API_BASE ? `${API_BASE}/testers` : "";

export type TesterKind = "try" | "install" | "update";
export interface TesterCounts { testers: number; installs: number; tries: number; since: string | null }

export interface Env { api: string; origin: string; storage: Pick<Storage, "getItem" | "setItem"> | null; noTrack: boolean;
  fetch: typeof fetch; random: (a: Uint8Array<ArrayBuffer>) => Uint8Array<ArrayBuffer> }

const live = (e: Env) => !!e.api && e.origin === LIVE_ORIGIN;

function browserEnv(): Env {
  const nav = navigator as Navigator & { globalPrivacyControl?: boolean };
  let storage: Env["storage"] = null;
  try { storage = localStorage; } catch { /* storage blocked: no id, no report */ }
  return { api: TESTERS_API, origin: location.origin, storage, noTrack: nav.doNotTrack === "1" || nav.globalPrivacyControl === true,
    fetch: fetch.bind(globalThis), random: (a) => { crypto.getRandomValues(a); return a; } };
}

/** this browser's id: made once, kept in localStorage under tz.tester */
export function testerId(e: Pick<Env, "storage" | "random">): string | null {
  if (!e.storage) return null;
  let id = e.storage.getItem("tz.tester");
  if (!id || !/^[0-9a-f]{32}$/.test(id)) {
    id = [...e.random(new Uint8Array(16))].map((b) => b.toString(16).padStart(2, "0")).join("");
    try { e.storage.setItem("tz.tester", id); } catch { return null; }
  }
  return id;
}

/** Report a try or install that worked. Never throws and never waits on the network for the app. */
export function reportTester(kind: TesterKind, version: string, env?: Env): void {
  try {
    const e = env ?? browserEnv();
    if (!live(e) || e.noTrack) return;
    const id = testerId(e);
    if (!id) return;
    void e.fetch(e.api, { method: "POST", keepalive: true, headers: { "content-type": "application/json" },
      body: JSON.stringify({ id, kind, version: version.slice(0, 48) }) }).catch(() => {});
  } catch { /* a count is never worth an error */ }
}

/** The counts for the home page; null off the live site or when the API does not answer. */
export async function testerCounts(env?: Env): Promise<TesterCounts | null> {
  try {
    const e = env ?? browserEnv();
    if (!live(e)) return null;
    const r = await e.fetch(e.api, { headers: { accept: "application/json" } });
    if (!r.ok) return null;
    const c = await r.json() as TesterCounts;
    return typeof c?.testers === "number" ? c : null;
  } catch { return null; }
}
