// The firmware warning: shown on every page while connected goggles run a firmware other than
// the tested one (untested, or not known at all), however the connection came about.
import { platformName, type FirmwareInfo } from "#core/contract.ts";
import { installsEnforcing } from "#core/selinux.ts";

export interface FirmwareWarning {
  title: string;
  body: string;
}

export function firmwareWarning(fw: FirmwareInfo | null, connected: boolean, build: string | null = null): FirmwareWarning | null {
  // Tangzlol-FPV Mod: the reported version is right but the build is not its own (case GG3-20261217-01)
  if (connected && build && fw?.version) return {
    title: `firmware แจ้งว่าเป็น ${fw.version} แต่ build ไม่ตรง`,
    body: `แว่นรายงาน firmware ${fw.version} แต่ build ที่ทำงานอยู่คือ ${build} ไม่ใช่ build ของ ${fw.version} ` +
      `อาจเกิดจากแว่นสลับกลับไปใช้ firmware อีกชุดหลังเปิดเครื่องไม่ติดหรือชาร์จผิดปกติ ยังไม่ควรติดตั้ง mod ` +
      `ให้ลง firmware ${fw.version} ซ้ำด้วย DJI Assistant 2 ก่อน และห้ามอัปเป็นรุ่นที่ใหม่กว่า ${fw.version}`,
  };
  if (!connected || !fw || fw.status === "supported") return null;
  const flat = installsEnforcing(fw)
    ? ` การรองรับ ${platformName(fw.platform)} ยังเป็นขั้นทดลอง` : "";
  const advisory = fw.platform === "zv902"
    ? " อย่าเพิ่งอัปเดตเป็น 01.00.1700 เพราะยังไม่รองรับ"
    : "";
  return {
    title: fw.version ? `firmware ${fw.version} ยังไม่ได้ทดสอบ` : "ไม่รู้จัก firmware นี้",
    body: (fw.latest
      ? `tinkerglass ทดสอบกับ firmware ${fw.latest} เท่านั้น mod อาจทำให้เมนูของแว่นล่ม (เมนูจะกลับมาเอง) ` +
        `หรือใช้ไม่ได้เลย${advisory}`
      : `tinkerglass ยังไม่มี firmware ของ ${platformName(fw.platform)} ที่ทดสอบครบ mod อาจทำให้เมนูของแว่นล่ม (เมนูจะกลับมาเอง) ` +
        `หรือใช้ไม่ได้เลย`) + flat,
  };
}
