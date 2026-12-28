// stands in for the web app's connection state (app.svelte.ts) in the catalog browser test: a connected pair of
// goggles whose installed mods and marketplace preview are whatever main.ts sets up
import type { InstalledMods } from "../../../core/src/mod/installed.ts";

export const localMods: { id: string; directory: string }[] = [];
export const app = {
  allowUntrusted: true,
  fw: { version: "01.00.1600" },
  bundle: null as { meta: { sdk: string; mods: { manifest: unknown }[] } } | null,
  busy: null,
  status: { installed: true },
  legacy: null,
  claimError: null,
  error: null,
  screen: "marketplace",
  snapshot: null as InstalledMods | null,
  previews: [] as { selections: string[]; remove: string[]; local: string[] }[],
  /** what the preview answers with; none: it records the request and fails */
  ready: null as unknown,
  backend: { ram: true },
  g: { systemInfo: async () => ({ memory: null, disks: [{ device: "/dev/block/mmcblk0p22", mount: "/vendor", totalKb: 512000, usedKb: 409600, freeKb: 102400 }] }) },
  async installedSnapshot() { return this.snapshot; },
  async loadBundle() {},
  async releaseMarketplace() {},
  async previewMarketplace(selections: { source: { url: string }; tag: string }[], remove: string[], _files: File[],
    _expected: unknown, local: string[]): Promise<unknown> {
    this.previews.push({ selections: selections.map((mod) => `${mod.source.url}@${mod.tag}`), remove: [...remove], local: [...local] });
    if (this.ready) return this.ready;
    throw new Error("preview recorded");
  },
  async install() {},
};
