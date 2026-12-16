// Tangzlol-FPV Mod: the site's Worker (wrangler.tangzlol.jsonc "main"). It serves the built site from its assets
// as before, plus one small API that counts the testers:
//   POST <BASE>/api/testers  {"id": 32 hex, "kind": "try"|"install"|"update", "version": "..."}  after a try or an
//                            install that worked, sent by the app (lib/testers.ts). Stored: that id, kind, version
//                            and the UTC day. Nothing else: no IP address, no goggles serial, no cookie.
//   GET  <BASE>/api/testers  {"testers": n, "installs": n, "tries": n, "since": "YYYY-MM-DD"} for the home page.
// The id is a random number the browser made for itself, so the figures count browsers, not people, and anyone
// can send made-up ids: the rate limit per address (kept by Cloudflare for a minute, never stored here) and
// the id format only keep that small. The figures are a gauge, not proof.
// Only routes of this Worker reach it: assets are served first, and the API paths are no files.

export const BASE = "/TinkerGlassModTangzlolFPV";
export const API = `${BASE}/api/testers`;
export const ORIGIN = "https://tangzlol-fpv.com";
const KINDS = new Set(["try", "install", "update"]);
const ID = /^[0-9a-f]{32}$/;
const VERSION = /^[0-9A-Za-z.+#\- ]{1,48}$/;

/* the few binding types used, written out so the site needs no @cloudflare/workers-types */
interface D1Result<T> { results: T[] }
interface D1Statement { bind(...v: unknown[]): D1Statement; run(): Promise<unknown>; all<T>(): Promise<D1Result<T>> }
export interface D1 { prepare(sql: string): D1Statement }
export interface Env {
  ASSETS: { fetch(req: Request): Promise<Response> };
  TESTERS: D1;
  TESTERS_LIMIT: { limit(o: { key: string }): Promise<{ success: boolean }> };
}

// made once on the database (docs/tangzlol/DEPLOY.md), not per request
export const SCHEMA = `CREATE TABLE IF NOT EXISTS testers (
  id TEXT NOT NULL, kind TEXT NOT NULL, version TEXT NOT NULL, day TEXT NOT NULL,
  PRIMARY KEY (id, kind, version))`;

const json = (body: unknown, status = 200, extra: Record<string, string> = {}) =>
  new Response(JSON.stringify(body), { status, headers: { "content-type": "application/json; charset=utf-8", "x-content-type-options": "nosniff", ...extra } });

async function report(req: Request, env: Env): Promise<Response> {
  if (req.headers.get("origin") !== ORIGIN) return json({ error: "origin" }, 403);
  const addr = req.headers.get("cf-connecting-ip") ?? "unknown";
  if (!(await env.TESTERS_LIMIT.limit({ key: addr })).success) return json({ error: "rate" }, 429);
  const text = await req.text();
  if (text.length > 512) return json({ error: "size" }, 413);
  let b: { id?: unknown; kind?: unknown; version?: unknown };
  try { b = JSON.parse(text); } catch { return json({ error: "json" }, 400); }
  if (typeof b !== "object" || b === null || typeof b.id !== "string" || !ID.test(b.id) ||
      typeof b.kind !== "string" || !KINDS.has(b.kind) || typeof b.version !== "string" || !VERSION.test(b.version))
    return json({ error: "fields" }, 400);
  const day = new Date().toISOString().slice(0, 10);
  await env.TESTERS.prepare("INSERT OR IGNORE INTO testers (id, kind, version, day) VALUES (?, ?, ?, ?)").bind(b.id, b.kind, b.version, day).run();
  return new Response(null, { status: 204 });
}

export async function counts(db: D1) {
  const r = (await db.prepare(`SELECT
      COUNT(DISTINCT id) AS testers,
      COUNT(DISTINCT CASE WHEN kind <> 'try' THEN id END) AS installs,
      COUNT(DISTINCT CASE WHEN kind = 'try' THEN id END) AS tries,
      MIN(day) AS since FROM testers`).all<{ testers: number; installs: number; tries: number; since: string | null }>()).results[0];
  return { testers: r?.testers ?? 0, installs: r?.installs ?? 0, tries: r?.tries ?? 0, since: r?.since ?? null };
}

export default {
  async fetch(req: Request, env: Env): Promise<Response> {
    const url = new URL(req.url);
    if (url.pathname !== API) return env.ASSETS.fetch(req);
    try {
      if (req.method === "POST") return await report(req, env);
      if (req.method === "GET" || req.method === "HEAD")
        return json(await counts(env.TESTERS), 200, { "cache-control": "public, max-age=60" });
      return json({ error: "method" }, 405, { allow: "GET, HEAD, POST" });
    } catch {
      return json({ error: "server" }, 500);
    }
  },
};
