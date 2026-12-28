<div align="center">

# TinkerGlass Mod Tangzlol_FPV

### Analog FPV on the DJI Goggles 3, with a signal alarm, a lost-drone finder and Thai menus

An unofficial fork of [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) by Tangzlol_FPV

![Analog FPV 0.3.10](https://img.shields.io/badge/Analog%20FPV-0.3.10%20test%20version-0a7266)
![Firmware 01.00.1600 only](https://img.shields.io/badge/Goggles%203%20firmware-01.00.1600%20only-0b64a0)
[![License: AGPL-3.0-or-later](https://img.shields.io/badge/license-AGPL--3.0--or--later-informational)](LICENSE)

**[Install from the browser](https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/en/)** &nbsp;·&nbsp;
**[ติดตั้ง (ภาษาไทย)](https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/)** &nbsp;·&nbsp;
**[Version history](docs/version-history.md)** &nbsp;·&nbsp;
**[Original project](https://github.com/tinkerglass-org/tinkerglass)**

</div>

---

With tinkerglass and its Analog FPV mod, the DJI Goggles 3 show analog 5.8 GHz video received by
their own radio: no receiver module, no soldering. This fork builds on that work and adds tools for
the pilot. It is free and open source.

> [!WARNING]
> **Test version, at your own risk.** This is unofficial software for goggles you own. It is not
> made or endorsed by DJI or by the tinkerglass maintainers. It works on firmware `01.00.1600` only:
> do not update past it. The goggles have no recovery partition and no known way to reflash them, so
> read [Before you install](#before-you-install) first.

## What this fork adds

- **Signal alarm.** The goggles beep when the analog picture gets weak: two short beeps near the end
  of range, three quick ones when the picture tears, two long low ones when it is gone. Set it to
  Off, Soft or Loud. It starts at Soft.
- **Lost-drone finder.** Push the joystick up and choose **Lost drone**. The goggles beep faster as
  the drone's video signal gets stronger, and show the level, the strongest level so far, and how
  strong it is at the left, middle and right of the headset. It works without a picture. The drone's
  battery must still be connected and its video transmitter on. Since 0.3.10 it is a
  [mod of its own](mods/tangzlol_finder/README.md), ticked for you in the installer.
- **An aiming frame for the finder.** Push the joystick up once more, stand still and look slowly to
  the left and to the right: a blinking frame over the picture shows about which way the signal comes
  from. When the picture is gone, a blue frame shows which way you last looked. It is no compass, and
  it is new: see [what has been tested](#what-has-been-tested). On the ground only, never in flight.
- **Picture controls.** Brightness, contrast and colour, 10 steps each way, changed over the live
  picture. Four cameras can each keep their own settings.
- **Thai on the goggles.** The tinkerglass menus and the Analog FPV pages in Thai or English.
- **An installer in Thai and English.** It warns when the goggles report `01.00.1600` but run another
  build inside, and sets the goggles' clock so that recordings get sensible dates.

<p align="center">
  <img src="docs/images/tangzlol-lost-drone-finder.jpg" alt="The lost-drone finder over a live analog picture: level -48 dB, strongest -44 dB, and bars for left, middle and right" width="720">
  <br>
  <sub><i>The lost-drone finder's first page over the live analog picture, with the drone parked on the ground. Menu in Thai.</i></sub>
</p>

<p align="center">
  <img src="docs/images/tangzlol-picture-controls.jpg" alt="The same analog picture twice: brightness, contrast and colour all at 0, then at -2, +3 and +1" width="900">
  <br>
  <sub><i>Picture controls. Left: all at 0. Right: brightness -2, contrast +3, colour +1. Menu in Thai.</i></sub>
</p>

<p align="center"><sub><i>Both are from the goggles' own recording on 23 December 2026, with test build 0.3.9-b5 (the same code as 0.3.9). Houses and people in the background are blurred.</i></sub></p>

<p align="center">
  <img src="docs/images/tangzlol-thai-menu.png" alt="The Analog FPV settings in Thai, shown over the DJI home screen" width="720">
  <br>
  <sub><i>The Analog FPV settings in Thai, captured on real goggles on 15 December 2026 with an earlier build.</i></sub>
</p>

<details>
<summary><b>Smaller changes, and where this fork differs from the original on purpose</b></summary>

- After switching on, analog waits for DJI's own screen to be ready before it starts. Before this,
  the menu buttons sometimes did nothing after a restart with analog on.
- Noisy lines show the line from the frame before, for up to two frames. The original changed this;
  we kept the older behaviour after our own test flights.
- Only the four fold-out antennas are used. The original can also switch to the ones in the headband.
- If the goggles' 2.4 GHz module, which keeps the time, had to be reset for analog, the date is set
  again afterwards. This part has not yet been seen running on real goggles.
- For developers: record the raw radio signal to the SD card and replay it through the same code on
  a PC. See the [Analog FPV notes](mods/analog/README.md#recording-the-radios-frames-tangzlol-fpv-mod).

</details>

## What comes from tinkerglass

The platform, the installer's foundation and the analog reception itself are the work of the
tinkerglass project and the Analog FPV authors. That includes the receive code in the goggles'
radio, the four-antenna combining, the video decoder, band search and Live Spectrum, the quick bar,
the reception display and recording. Analog FPV 0.3.10 here is based on the original's analog
**v0.7.0**. The version numbers are our own, so our 0.3.10 is not older than their 0.7.0.

The platform under it is tinkerglass as of 27 December 2026, which is newer than their last release:
faster menus, the RC Motion 3 as a pointer, an Info page with temperatures, colour themes, and an
installer that talks to running mods over USB without ADB. What each of these is, is in their
[CHANGELOG.md](CHANGELOG.md).

The other mods, such as Themes (by stv0g), Quality of Life (by yi5), PC Display, Screen Cast, Background,
OSD Fonts and Sounds, are also theirs, at the versions released by then. PC Display now needs version 0.5.0 of the
eyepiece-pc program: older ones cannot connect to the goggles any more.

Quality of Life has an FCC mode for DJI drones. It is set to Auto, which leaves things as they are, or goes by the
marker file `ham_cfg_support` if you once put one there yourself. FCC transmit power is higher than many countries
allow: turn it on only where your local radio rules permit it. The settings on the goggles do not show this warning.
The mod goes by the words of DJI's messages (English and German) and by the names of the OSD's parts, so it can hide
an important warning by mistake: switch on only what you need. On our goggles we have only seen that it starts: none
of its hiding switches has been tried, nor a DJI drone.

If you want the original, go to [tinkerglass.org](https://tinkerglass.org).

## What has been tested

| | Flown | On the bench | Not tested yet |
|---|---|---|---|
| **Signal alarm** | Yes, 23 Dec 2026 | Yes | Whether its timing and loudness suit every setup |
| **Lost-drone finder** | Opened during the 23 Dec session | Yes | Finding a drone that is really lost |
| **Its aiming frame** | Never: on the ground only | Four searches on 28 Dec 2026 | In the open as it is now; how far off it is |
| **Picture controls** | Yes, 23 Dec 2026 | Yes | |
| **The new base and USB mode** | No | Installed for good, restarted and connected to a Windows 10 computer, 29 Dec 2026 | Flying with it, other computers |
| **NTSC cameras** | Yes | Yes | |
| **PAL cameras** | No | Synthetic signal only, by the original project | A real PAL camera |

The flights on 23 December used one set of goggles and NTSC cameras. The goggles' log shows about
twelve and a half minutes of picture in four stretches. The weak-signal alarm sounded twice in
flight, and the lost-picture alarm sounded all four times the video transmitter was switched off.

The four searches with the aiming frame were for a drone on the ground, by one pilot, who walked up to
it every time. Two in the open were with an earlier test build: the frame came after 48 and 52
seconds, too late, so it was changed to come sooner. Two indoors were with the changed one, 7 and 9
seconds, but there the frame came from the signal's strength alone. Comparing the left and the right
antenna, which is what was changed, is not proven yet.

**Known limits**

- The alarm is a help, not a guarantee. A picture can go without a warning.
- The finder hears the channel, not your drone. Someone else on the same channel can lead you to theirs.
- The aiming frame can be some 30 degrees off at first, and can point the wrong way where only reflections
  are left, as behind a building or a hill.
- In those flights about 2 pictures in 100 had a narrow strip that arrived late and still showed the
  picture before. We do not know the cause yet.
- Bands H and U use different frequencies here from most published charts. H2, for example, is
  5703 MHz here and 5693 MHz on most charts. On those bands, go by the frequency, not the channel name.
- We have not measured the delay from camera to eye ourselves. We have not compared range with other
  receivers either.

## Version history

The fork started on 15 December 2026. Every release so far is a test version.

| Version | Released | What it brought |
|---|---|---|
| **0.3.10** | 29 Dec 2026 | An aiming frame for the finder, which is a mod of its own now, and tinkerglass of 27 December 2026 as the new base |
| **0.3.9** | 24 Dec 2026 | Signal alarm, lost-drone finder, picture controls |
| **0.3.8** | 21 Dec 2026 | The original's analog v0.7.0 as the new base, and a fix for the goggles' date |
| **0.3.5** | 18 Dec 2026 | The original's analog v0.6.0 as the new base, with a delay that no longer grows in flight |
| **0.3.3** | 16 Dec 2026 | Slightly less delay inside the goggles |
| **First version** | 15 Dec 2026 | Thai on the goggles and an installer in Thai |

Everything since the first day, with the test builds and what was flown, is in the
[full version history](docs/version-history.md).

## Before you install

- **Goggles:** DJI Goggles 3 with firmware `01.00.1600`. Not the Goggles 2, the Goggles N3 or any
  other firmware.
- **Computer:** Chrome or Edge on a computer, or Chrome on Android, and a USB-C cable. iPhone and
  iPad cannot connect.
- **Warranty:** DJI has not authorized this. It may void your warranty.
- **What it changes:** DJI's own system files are not modified. The mod's files sit beside them, and
  the radio program is loaded into memory only while analog is on.
- **While analog is on:** the mod only receives and has no command to transmit. The 2.4 GHz link to
  DJI's remotes is off.
- **Your video transmitter:** follow your country's rules on channels and power.

## Install

1. **Windows only, once:** install the WinUSB driver with [Zadig](https://zadig.akeo.ie). Choose
   **Options → List All Devices**, then **BULK Interface (Interface 4)**, and no other entry.
2. Close DJI Assistant 2, switch the goggles on and plug them in.
3. Open the [installer](https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/en/) and click **Connect**.
4. Leave **Analog FPV** and **Lost drone finder** ticked. Choose **Try** to run them until the next power-off,
   or **Install** to keep them. After an update from 0.3.9 switch the goggles off and on once.
5. On the goggles, press the middle button and go to **Status → Switch → ANALOG**.

**The goggles' menu starts in Thai.** For English, open **More → tinkerglass**, then
**ม็อด (Mods) → การแสดงผล (Display) → ภาษา (Language) → English**.

Try the alarm on the ground first, then fly close by.

The installer counts successful tries and installs with a random number made by your browser. It
stores no IP address and nothing from your goggles, and it respects Do Not Track. The site also uses
Cloudflare Web Analytics.
[Details](https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/en/about).

## Remove it

- **Uninstall:** connect in the installer, open the **More** tab and choose **Uninstall**. You can
  keep or delete your settings.
- **If the menu misbehaves:** tap BACK repeatedly from power-on for about 25 seconds. The goggles
  then start with DJI's own menu for that session, and you can connect and uninstall.
- **If you only tried it:** switch the goggles off and on.

We have not yet logged an uninstall of this fork on real goggles. How the platform protects the
goggles, and what has been checked, is in [docs/safety.md](docs/safety.md).

## Report a problem

Report problems with this fork here or to Tangzlol_FPV at [tangzlol-fpv.com](https://tangzlol-fpv.com),
**not to the tinkerglass team**. Please say:

- your camera, and whether it is NTSC or PAL
- the video transmitter's power and the channel
- what you saw and when, with a recording if you have one

Pilots with **PAL cameras** can help the most: we have no test with one yet.

## Build it yourself

```sh
pnpm install        # Node.js 24 or newer
pnpm tg doctor      # checks for adb and the Android NDK
pnpm tg dev build   # builds the bundle
pnpm tg dev push    # runs it from memory on the goggles; a reboot undoes it
```

More: [development](docs/dev.md) ·
[architecture](docs/architecture.md) · [Analog FPV in detail](mods/analog/README.md) ·
[safety and hardware status](docs/safety.md).

This repository does not publish a `tinkerglass-mod.zip`, so it cannot be added to the original
tinkerglass app by its repository URL. Use the installer above.

## ภาษาไทย

ม็อดนี้พัฒนาต่อจาก tinkerglass สำหรับ DJI Goggles 3 เฟิร์มแวร์ 01.00.1600 เท่านั้น ใช้ดูภาพ analog 5.8 GHz
ด้วยวิทยุของแว่นเอง ส่วนที่ Tangzlol_FPV เพิ่มคือเสียงเตือนเมื่อสัญญาณอ่อน ตัวหาโดรนตกพร้อมกรอบเล็งบอกทิศ การปรับภาพ
และเมนูภาษาไทย

ตอนนี้ยังเป็นรุ่นทดสอบ ใช้โดยยอมรับความเสี่ยงเอง และห้ามอัปเดตเฟิร์มแวร์เกิน 01.00.1600
[ติดตั้งจากเว็บภาษาไทย](https://tangzlol-fpv.com/TinkerGlassModTangzlolFPV/) ·
[ประวัติทุกรุ่นตั้งแต่แรก](docs/version-history.md#thai)

## Credits

This fork stands on other people's work. Thank you to:

- **[tinkerglass](https://github.com/tinkerglass-org/tinkerglass)** by Zuim and contributors: the platform and the installer
- **[Analog FPV](https://github.com/tinkerglass-org/tinkerglass-mod-analog)** by
  [MacieGx](https://github.com/MacieGx), [yi5](https://github.com/0x796935),
  [LAP87](https://github.com/LAP87) ([OpenDJI](https://github.com/LAP87/OpenDJI)) and contributors.
  Everyone is named in the [mod's credits](mods/analog/README.md#credits)
- **[kalabayevaltair](https://github.com/kalabayevaltair):** Live Spectrum
- **[dmitrii-galantsev](https://github.com/dmitrii-galantsev):** Network, and the method our date fix is ported from
  ([tinkerglass-mod-clock](https://github.com/dmitrii-galantsev/tinkerglass-mod-clock))
- **[yi5](https://github.com/0x796935):** Quality of Life, with [FLORIANSV35](https://github.com/FLORIANSV35) (its FCC mode),
  [stv0g](https://github.com/stv0g) and [zoladkow](https://github.com/zoladkow)
- **[stv0g](https://github.com/stv0g):** Themes. **[rodrigoniebla-cyber](https://github.com/rodrigoniebla-cyber):** Screen Cast.
  **Zuim** and **grom-labs:** Background and the other mods on the site
- **toolya — https://toolya.dev** and **[natartos](https://github.com/grom-labs/natartos)** by grom-labs, which tinkerglass is based on
- **[Noto Sans Thai](https://github.com/notofonts/thai):** the Thai font, SIL Open Font License

## License

[AGPL-3.0-or-later](LICENSE), like the original. The notices of every project it is based on are in
[NOTICE](NOTICE) and [THIRD-PARTY-NOTICES](THIRD-PARTY-NOTICES).

Not affiliated with, authorized, or endorsed by DJI or the tinkerglass maintainers. DJI and Goggles 3
are trademarks of SZ DJI Technology Co., Ltd.
