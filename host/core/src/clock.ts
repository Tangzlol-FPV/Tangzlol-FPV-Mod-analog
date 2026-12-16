// The goggles' clock from the host's (Tangzlol-FPV Mod). The goggles have no battery-backed clock:
// each boot starts at an old time unless DJI's own links set it, so recordings get wrong dates.
// A host that is connected sets it; tgd saves it (state/clock) and keeps the next boots from
// going back before it (device/runtime/tgd/clock.c).
// SPDX-License-Identifier: AGPL-3.0-or-later
import type { Device } from "./device.ts";

/** A difference this small is left alone (the shell's round trip, a host a little off). */
export const CLOCK_SLACK_S = 30;
const STATE_CLOCK = "/data/tinkerglass/state/clock";

/** toybox date's SETDATE, MMDDhhmmYYYY.ss, in UTC (run with TZ=UTC0: measured, `-u` alone is not). */
export function setDateArg(ms: number): string {
  const d = new Date(ms), p = (n: number) => String(n).padStart(2, "0");
  return `${p(d.getUTCMonth() + 1)}${p(d.getUTCDate())}${p(d.getUTCHours())}${p(d.getUTCMinutes())}${d.getUTCFullYear()}.${p(d.getUTCSeconds())}`;
}

export interface ClockResult {
  /** seconds the goggles were behind (positive) or ahead */
  behind: number;
  set: boolean;
}

/** Set the goggles' clock to `now` when it is off by more than the slack. Null when the goggles'
 *  time cannot be read or `now` is not a sane time (a host clock before 2024). */
export async function syncClock(dev: Device, now: () => number = Date.now): Promise<ClockResult | null> {
  const r = await dev.sh("date +%s");
  const theirs = Number(r.out.trim());
  const ms = now();
  if (r.code !== 0 || !Number.isFinite(theirs) || theirs <= 0 || !(ms > Date.UTC(2024, 0, 1))) return null;
  const behind = Math.round(ms / 1000 - theirs);
  if (Math.abs(behind) <= CLOCK_SLACK_S) return { behind, set: false };
  const at = now();
  const s = await dev.sh(
    `TZ=UTC0 date ${setDateArg(at)} >/dev/null && { [ ! -d ${STATE_CLOCK.replace(/\/clock$/, "")} ] || echo ${Math.floor(at / 1000)} > ${STATE_CLOCK}; }`,
  );
  return { behind, set: s.code === 0 };
}
