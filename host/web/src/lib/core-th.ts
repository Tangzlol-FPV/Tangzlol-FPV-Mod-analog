// Tangzlol-FPV Mod: Thai for texts the web app would otherwise take in English from host/core (which the CLI and
// its tests share, so they stay English there). Each function mirrors the core one named beside it: when the core
// text changes, change it here too. SPDX-License-Identifier: AGPL-3.0-or-later
import { device } from "#core/contract.ts";
import type { TgdStatus } from "#core/tgd.ts";
import type { TrustRole } from "#core/mod/trust.ts";

/** bootStartNote (core/bootstart.ts) */
export function bootStartNoteTh() {
  return {
    what: "mod จะเริ่มเองทุกครั้งที่เปิดแว่นตามปกติ ประมาณ 20 วินาทีหลังเปิด ต่อจากเมนูเดิมของแว่น",
    oneBoot: {
      title: "ข้ามเฉพาะการเปิดแว่นครั้งนั้น",
      items: [
        "คุณกดปุ่ม BACK ซ้ำ ๆ ในช่วงราว 25 วินาทีแรกหลังเปิดแว่น",
        "แว่นเปิดในโหมดชาร์จ (เสียบ USB ขณะปิดเครื่อง)",
        "DJI กำลังจะทดสอบการอัปเดต firmware",
      ],
    },
    untilOn: {
      title: "ปิดไว้จนกว่าคุณจะเปิดใหม่ที่นี่",
      items: [
        `เริ่มติดกัน ${device.limits.boot_attempts_max} ครั้งแล้วทำงานไม่ถึง ${device.limits.health_check_s} วินาทีโดยไม่มีปัญหา (ล่ม ค้าง หรือไฟดับ/ปิดแว่นในช่วงนั้น)`,
        "DJI อัปเดต firmware ของแว่น",
        "DJI ล้าง cache ของแว่น",
      ],
    },
  };
}

/** bootStartPause (core/bootstart.ts) */
export function bootStartPauseTh(s: TgdStatus | null): string | null {
  if (!s?.armed) return null;
  if (s.attempts >= s.attempts_max)
    return `เริ่มติดกัน ${s.attempts} ครั้งแล้วทำงานไม่ถึง ${device.limits.health_check_s} วินาทีโดยไม่มีปัญหา`;
  if (s.build.installed && s.build.current !== s.build.installed) return "firmware ของแว่นเปลี่ยนไปจากตอนติดตั้ง";
  if (s.boot_trigger === false) return "ตัวเริ่มตอนเปิดแว่นหายไป (DJI ล้าง cache)";
  return null;
}

/** The texts lastBoot (core/bootstart.ts) makes; a detail it passes through from the goggles stays as it is. */
export function lastBootTextTh(text: string): string {
  const fixed: Record<string, string> = {
    "Started fine": "เริ่มได้ปกติ",
    "Skipped: BACK at power-on": "ข้าม: กด BACK ตอนเปิดแว่น",
    "Skipped: the firmware changed": "ข้าม: firmware เปลี่ยน",
    "Paused after starts that went wrong": "หยุดไว้หลังเริ่มแล้วมีปัญหาหลายครั้ง",
    "Failed, boot start paused": "ล้มเหลว หยุดการเริ่มเองไว้",
  };
  return fixed[text] ?? text.replace(/^Skipped: /, "ข้าม: ").replace(/^Failed/, "ล้มเหลว");
}

/** TRUST_LABELS (core/mod/trust.ts) */
export const TRUST_LABELS_TH: Record<TrustRole, string> = {
  org: "build โดย tinkerglass",
  maintainer: "ผู้ดูแลรับรอง",
  provenance: "build โดย GitHub Actions",
};
