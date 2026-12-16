// Tangzlol-FPV Mod: the tester count. The Worker (worker/testers.ts) against a fake D1 and rate limiter, and the
// app's side (lib/testers.ts): who sends, what is sent, and that a failure never reaches the app.
import assert from "node:assert/strict";
import { test } from "node:test";
import worker, { API, ORIGIN, counts, type D1, type Env } from "../worker/testers.ts";
import { reportTester, testerCounts, testerId, type Env as AppEnv } from "../src/lib/testers.ts";

type Row = { id: string; kind: string; version: string; day: string };
function fakeD1(rows: Row[]): D1 {
  return {
    prepare(sql: string) {
      let args: unknown[] = [];
      const st = {
        bind: (...v: unknown[]) => { args = v; return st; },
        run: async () => {
          if (!sql.startsWith("INSERT OR IGNORE")) throw new Error(`unexpected ${sql}`);
          const [id, kind, version, day] = args as string[];
          if (!rows.some((r) => r.id === id && r.kind === kind && r.version === version)) rows.push({ id, kind, version, day });
          return {};
        },
        all: async <T,>() => {
          const ids = (f: (r: Row) => boolean) => new Set(rows.filter(f).map((r) => r.id)).size;
          const days = rows.map((r) => r.day).sort();
          return { results: [{ testers: ids(() => true), installs: ids((r) => r.kind !== "try"), tries: ids((r) => r.kind === "try"), since: days[0] ?? null }] as T[] };
        },
      };
      return st;
    },
  };
}
function env(rows: Row[] = [], allow = () => true): Env {
  return {
    ASSETS: { fetch: async () => new Response("asset") },
    TESTERS: fakeD1(rows),
    TESTERS_LIMIT: { limit: async () => ({ success: allow() }) },
  };
}
const url = `${ORIGIN}${API}`;
const id = "0123456789abcdef0123456789abcdef";
const post = (body: unknown, origin: string | null = ORIGIN) =>
  new Request(url, { method: "POST", headers: { "content-type": "application/json", ...(origin ? { origin } : {}) }, body: typeof body === "string" ? body : JSON.stringify(body) });

test("worker: other paths are the site's assets", async () => {
  const r = await worker.fetch(new Request(`${ORIGIN}/TinkerGlassModTangzlolFPV/app/`), env());
  assert.equal(await r.text(), "asset");
});

test("worker: a report is counted once per browser, kind and version", async () => {
  const rows: Row[] = [];
  const e = env(rows);
  for (const kind of ["try", "try", "install"]) assert.equal((await worker.fetch(post({ id, kind, version: "0.5.0-dev-4f29ca6" }), e)).status, 204);
  assert.equal((await worker.fetch(post({ id: "f".repeat(32), kind: "try", version: "0.5.0" }), e)).status, 204);
  assert.equal(rows.length, 3);
  assert.deepEqual(Object.keys(rows[0]).sort(), ["day", "id", "kind", "version"]);   // nothing else is stored
  const r = await worker.fetch(new Request(url), e);
  assert.equal(r.status, 200);
  assert.match(r.headers.get("cache-control") ?? "", /max-age=60/);
  const c = await r.json() as Awaited<ReturnType<typeof counts>>;
  assert.equal(c.testers, 2); assert.equal(c.installs, 1); assert.equal(c.tries, 2);
  assert.match(c.since ?? "", /^\d{4}-\d{2}-\d{2}$/);
});

test("worker: bad reports are refused and store nothing", async () => {
  const rows: Row[] = [];
  const e = env(rows);
  const bad: [Request, number][] = [
    [post({ id, kind: "try", version: "1" }, null), 403],
    [post({ id, kind: "try", version: "1" }, "https://evil.example"), 403],
    [post("{not json"), 400],
    [post({ id: "XYZ", kind: "try", version: "1" }), 400],
    [post({ id, kind: "remove", version: "1" }), 400],
    [post({ id, kind: "try", version: "<script>" }), 400],
    [post({ id, kind: "try", version: "1", extra: "x".repeat(600) }), 413],
    [post([1, 2]), 400],
    [new Request(url, { method: "DELETE" }), 405],
  ];
  for (const [req, status] of bad) assert.equal((await worker.fetch(req, e)).status, status);
  assert.equal(rows.length, 0);
});

test("worker: past the rate limit a report is refused", async () => {
  const rows: Row[] = [];
  let n = 0;
  const e = env(rows, () => ++n <= 2);
  const st = [];
  for (let i = 0; i < 3; i++) st.push((await worker.fetch(post({ id: `${i}`.repeat(32), kind: "try", version: "1" }), e)).status);
  assert.deepEqual(st, [204, 204, 429]);
  assert.equal(rows.length, 2);
});

function appEnv(over: Partial<AppEnv> = {}) {
  const sent: { url: string; body: unknown }[] = [];
  const store = new Map<string, string>();
  const e: AppEnv = {
    api: "/TinkerGlassModTangzlolFPV/api/testers", origin: "https://tangzlol-fpv.com", noTrack: false,
    storage: { getItem: (k) => store.get(k) ?? null, setItem: (k, v) => { store.set(k, v); } },
    random: (a) => a.fill(171),
    fetch: (async (u: string, init?: RequestInit) => {
      sent.push({ url: u, body: init?.body ? JSON.parse(String(init.body)) : null });
      return new Response(JSON.stringify({ testers: 3, installs: 1, tries: 2, since: "2026-12-16" }), { status: 200 });
    }) as typeof fetch,
    ...over,
  };
  return { e, sent, store };
}

test("app: the live site reports a random id, the kind and the version, and nothing else", () => {
  const { e, sent, store } = appEnv();
  reportTester("install", "0.5.0-dev-4f29ca6", e);
  reportTester("try", "0.5.0-dev-4f29ca6", e);
  assert.equal(sent.length, 2);
  assert.deepEqual(sent[0].body, { id: "ab".repeat(16), kind: "install", version: "0.5.0-dev-4f29ca6" });
  assert.equal((sent[1].body as { id: string }).id, store.get("tz.tester"));   // the same id each time
});

test("app: nothing is sent off the live site, without the API, with Do Not Track or without storage", () => {
  for (const over of [{ origin: "http://localhost:5173" }, { api: "" }, { noTrack: true }, { storage: null }] as Partial<AppEnv>[]) {
    const { e, sent } = appEnv(over);
    reportTester("try", "1", e);
    assert.equal(sent.length, 0, JSON.stringify(over));
  }
});

test("app: a failing network or storage never throws", async () => {
  const { e } = appEnv({ fetch: (async () => { throw new Error("offline"); }) as typeof fetch,
    storage: { getItem: () => null, setItem: () => { throw new Error("full"); } } });
  assert.doesNotThrow(() => reportTester("try", "1", e));
  assert.equal(testerId(e), null);
  assert.equal(await testerCounts(e), null);
  assert.equal(await testerCounts(appEnv({ origin: "http://localhost" }).e), null);
  assert.deepEqual(await testerCounts(appEnv().e), { testers: 3, installs: 1, tries: 2, since: "2026-12-16" });
});
