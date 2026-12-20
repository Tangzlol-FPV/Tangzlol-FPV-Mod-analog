// The goggles' clock from the host's (Tangzlol-FPV Mod). The goggles have no battery-backed clock:
// dji_sys keeps the time in DJI's 2.4 GHz module, which the analog mod holds in reset while analog is on, so
// recordings got wrong dates. A host that is connected sets the shell clock and, through the analog mod's
// program, the one DJI keeps while the goggles are off; tgd saves it (state/clock) and keeps the next boots
// from going back before it (device/runtime/tgd/clock.c).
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

/** The analog mod's program, which puts the date into the clock DJI keeps while the goggles are off
 *  (mods/analog/view/dclock.c), and its marker for a date the mod lost there. */
export const ANALOG_VIEW = "/vendor/tinkerglass/current/mods/analog/bin/analog_view";
export const DATE_PENDING = "/data/tinkerglass/data/analog/date.pending";
export const DATE_STATUS = "/data/tinkerglass/data/analog/date.status";

export interface ClockResult {
  /** seconds the goggles were behind (positive) or ahead */
  behind: number;
  set: boolean;
  /** DJI's lasting clock (the one kept while the goggles are off) set too; absent when not tried */
  kept?: boolean;
  /** why kept is false: the analog mod's error line */
  keepError?: string;
}

/** The goggles' lasting clock to `now`, through the analog mod's program, when the shell clock was just set
 *  or the analog mod lost that clock. Undefined: not tried (no analog mod, nothing to do). */
async function keepDate(
  dev: Device,
  now: () => number,
  offsetMin: number,
  force: boolean,
): Promise<{ kept: boolean; keepError?: string } | undefined> {
  const when = force ? "true" : `[ -e ${DATE_PENDING} ]`;
  const r = await dev.sh(
    `if [ -x ${ANALOG_VIEW} ] && ${when}; then ${ANALOG_VIEW} set-date --epoch=${Math.round(now())} --offset=${offsetMin}; else echo skipped; fi`,
  );
  const ok = /(^|\n)ok=([01])(\n|$)/.exec(r.out);
  // skipped, or an analog mod older than 0.3.7 (its usage, exit 2, no ok= line): not tried
  if (r.out.trim() === "skipped" || (!ok && r.code === 2)) return undefined;
  if (r.code === 0 && ok?.[2] === "1") return { kept: true };
  const why = /(^|\n)error=([^\n]*)/.exec(r.out)?.[2]?.trim();
  return { kept: false, keepError: why || r.out.trim().split("\n").pop() || `exit ${r.code}` };
}

/** Set the goggles' clock to `now` when it is off by more than the slack. Null when the goggles'
 *  time cannot be read or `now` is not a sane time (a host clock before 2024). */
export async function syncClock(
  dev: Device,
  now: () => number = Date.now,
  offsetMin: number = -new Date().getTimezoneOffset(),
): Promise<ClockResult | null> {
  const r = await dev.sh("date +%s");
  const theirs = Number(r.out.trim());
  const ms = now();
  if (r.code !== 0 || !Number.isFinite(theirs) || theirs <= 0 || !(ms > Date.UTC(2024, 0, 1))) return null;
  const behind = Math.round(ms / 1000 - theirs);
  if (Math.abs(behind) <= CLOCK_SLACK_S) {
    return { behind, set: false, ...(await keepDate(dev, now, offsetMin, false)) };
  }
  const at = now();
  const s = await dev.sh(
    `TZ=UTC0 date ${setDateArg(at)} >/dev/null && { [ ! -d ${STATE_CLOCK.replace(/\/clock$/, "")} ] || echo ${Math.floor(at / 1000)} > ${STATE_CLOCK}; }`,
  );
  if (s.code !== 0) return { behind, set: false };
  return { behind, set: true, ...(await keepDate(dev, now, offsetMin, true)) };
}
