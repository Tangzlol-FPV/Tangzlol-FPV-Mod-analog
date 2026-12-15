// The firmware warning: shown on every page while connected goggles run a firmware other than
// the tested one (untested, or not known at all), however the connection came about, or one
// whose kernel tinkerglass can't make permissive.
import type { FirmwareInfo } from "#core/contract.ts";

export interface FirmwareWarning {
  title: string;
  body: string;
}

export function firmwareWarning(fw: FirmwareInfo | null, connected: boolean, enforcing: string | null = null): FirmwareWarning | null {
  if (connected && enforcing) return { title: "SELinux ยังเป็น enforcing", body: `${enforcing}.` };
  if (!connected || !fw || fw.status === "supported") return null;
  return {
    title: fw.version ? `firmware ${fw.version} ยังไม่ได้ทดสอบ` : "ไม่รู้จัก firmware นี้",
    body: `tinkerglass ทดสอบกับ firmware ${fw.latest} เท่านั้น mod อาจทำให้เมนูของแว่นล่ม (เมนูจะกลับมาเอง) ` +
      `หรือใช้ไม่ได้เลย ทางที่ปลอดภัยคืออัปเดตแว่นเป็น ${fw.latest} ด้วย DJI Fly`,
  };
}
