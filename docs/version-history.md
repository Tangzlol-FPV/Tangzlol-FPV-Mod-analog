# Version history of TinkerGlass Mod Tangzlol_FPV

What this fork has changed since its first commit on 15 December 2026, newest first. Dates are Thai time.
[สรุปภาษาไทยอยู่ท้ายหน้า](#thai)

This page covers our own work. The platform and the analog reception come from
[tinkerglass](https://github.com/tinkerglass-org/tinkerglass) and
[tinkerglass-mod-analog](https://github.com/tinkerglass-org/tinkerglass-mod-analog). Where a version brought in
new work of theirs, it says so. The history of tinkerglass itself is in [CHANGELOG.md](../CHANGELOG.md).

**How to read it**

- **Released:** put on the public installer for everyone. Every release so far is still a test version.
- **Test build:** made to try something out, never put on the public installer.
- **Flown:** flown by Tangzlol_FPV, with one set of goggles and NTSC cameras. No PAL camera has been tested in any version.
- The version numbers are our own. They do not follow the numbers of the original Analog FPV.
  A number missing from the list was not released.

| Version | Date | Status | Flown | Based on the original analog |
|---|---|---|---|---|
| [0.3.10](#analog-fpv-0310) | 29 Dec 2026 | Released | In part: its test build b4, 28 Dec | v0.7.0 |
| [0.3.10-b1 to b6](#test-builds-0310-b1-to-b6) | 27 to 28 Dec 2026 | Test builds | b4 only | v0.7.0 |
| [0.3.9](#analog-fpv-039) | 24 Dec 2026 | Released | Yes, 23 Dec (as 0.3.9-b5) | v0.7.0 |
| [0.3.9-b1 to b5](#test-builds-039-b1-to-b5) | 22 to 23 Dec 2026 | Test builds | b5 only | v0.7.0 |
| [0.3.8](#analog-fpv-038) | 21 Dec 2026 | Released | Yes, one flight, 21 Dec | v0.7.0 |
| [0.3.7](#test-build-037) | 20 Dec 2026 | Test build | No | v0.6.0 |
| [0.3.5](#analog-fpv-035) | 18 Dec 2026 | Released | In part, 18 Dec | v0.6.0 |
| [0.3.4](#test-builds-034) | 18 Dec 2026 | Test builds | Yes, 18 Dec, except the last | v0.6.0 |
| [0.3.3](#analog-fpv-033) | 16 Dec 2026 | Released | Yes, one flight, 16 Dec | 0.3.2 |
| [First public version](#first-public-version) | 15 Dec 2026 | Released | Yes, two flights, 15 Dec | 0.3.2 |

---

## Analog FPV 0.3.10

**Released 29 December 2026.** [Release page](https://github.com/Tangzlol-FPV/Tangzlol-FPV-Mod-analog/releases/tag/0.3.10)

- **An aiming frame for the lost-drone finder.** Stand still and look slowly to the left and to the right. The goggles
  compare what the left and the right fold-out antenna hear, and put a blinking frame over the picture, about where the
  video transmitter's signal comes from. Off the screen, an arrow at the edge shows which way to turn. When the
  picture is gone, a blue frame shows which way the pilot last looked, for 30 minutes.
- **The finder is a mod of its own,** [Lost drone finder](../mods/tangzlol_finder/README.md) 0.2.1. It opens from the same place.
- **New base for everything around it:** tinkerglass as of 27 December 2026, newer than its last release. From the original:
  faster menus and no lost presses, mods switched from the home page, the RC Motion 3 as a pointer, an Info page
  with temperatures, colour themes, a new USB mode in which the SD card of some goggles shows up on the computer, and an installer that
  talks to running mods without ADB, checks for mods of other programs and says how much space an install takes.
- **The other mods at their newest versions,** and Themes by stv0g as a new one. Network now starts on 2.4 GHz,
  and a 5 GHz choice from before goes back to it once. PC Display now needs version 0.5.0 of the eyepiece-pc program.
- **Quality of Life 0.2.0** by yi5 and contributors, also new here, for flying DJI drones: hides DJI's nagging messages and
  parts of its OSD, one switch each. It is not ticked by default. It goes by the words of DJI's messages (English and
  German) and can hide an important warning by mistake: switch on only what you need. Its FCC mode is set to Auto, which
  leaves things as they are, or goes by the marker file `ham_cfg_support` if you once put one there yourself; FCC power is
  only for places whose radio rules allow it. On our goggles we have only seen that it starts.
- The analog reception is that of 0.3.9, still on the original's v0.7.0.

**Tested:** four searches for a drone on the ground, all on 28 December by one pilot, who walked up to it every time. In the
open with 0.3.10-b4: the frame came after 48 and 52 seconds. Indoors with 0.3.10-b6, whose finder is the released one but for
its words on the screen: after 7 and 9 seconds, but from the signal's strength alone. 0.3.10 itself was installed for good
on 29 December: after a restart everything started, analog with a recording and the finder too, and a Windows 10
computer connected to the goggles from the site and with eyepiece-pc 0.5.0.

**Not known yet:** whether the frame comes as soon in the open, and how far off it is. Its first direction can be some 30
degrees off. A drone that is really lost has not been looked for. 0.3.10 itself has not been flown, and its USB mode has
been tried with Windows 10 only.

### Test builds 0.3.10-b1 to b6

| Build | Date | What was new |
|---|---|---|
| b1 | 27 Dec | The aiming frame, from the signal's strength while the pilot turns round |
| b2 | 27 Dec | The direction from the phase between the antennas. Too much work for the goggles, the picture came later |
| b3 | 28 Dec | The same from what the radio works out anyway, so the picture comes as early as without it |
| b4 | 28 Dec | The finder as a mod of its own. Tried in the open and flown |
| b6 | 28 Dec | A wide frame first and much sooner. Its finder became 0.3.10's, which has new words on the screen |

There was no b5 to try: the number was left out.

## Analog FPV 0.3.9

**Released 24 December 2026.** [Release page](https://github.com/Tangzlol-FPV/Tangzlol-FPV-Mod-analog/releases/tag/0.3.9)

- **Signal alarm.** The goggles beep when the analog picture gets weak, tears or is gone. Off, Soft or Loud.
- **Lost-drone finder.** Beeps that come faster as the drone's video signal gets stronger, with the level, the
  strongest so far, and the left, middle and right of the headset.
- **Picture controls.** Brightness, contrast and colour, 10 steps each way, with separate settings for four cameras.
- **Menu buttons after switching on.** Analog waits for DJI's own screen before it starts. The buttons sometimes did
  nothing after a restart with analog on, probably because analog started first.

**Tested:** flown on 23 December as 0.3.9-b5. The release has the same code, with a new version number and new texts.
The goggles' log shows about twelve and a half minutes of picture in four stretches. The weak-signal alarm sounded
twice in flight, and the lost-picture alarm all four times the video transmitter was switched off.

**Not known yet:** finding a drone that is really lost has not been tried. About 2 pictures in 100 had a narrow strip
that arrived late, and the cause is not known.

### Test builds 0.3.9-b1 to b5

| Build | Date | What was new |
|---|---|---|
| b1 | 22 Dec | Signal alarm and lost-drone finder |
| b2 | 22 Dec | Picture controls |
| b3 | 22 Dec | A quick bar that closes and changes page with less waiting |
| b4 | 22 Dec | Analog waits for DJI's screen after switching on |
| b5 | 23 Dec | Small fixes to b4. This is the build that was flown and became 0.3.9 |

b1 and b2 were tried on the goggles on the bench, and the pilot reported that b4 worked. The faster quick bar has not
been timed on the goggles.

## Analog FPV 0.3.8

**Released 21 December 2026.** The code is from 20 December.

- **New base:** the original analog v0.7.0. From the original: the goggles' 2.4 GHz module is put to sleep instead of
  held in reset, so the goggles' clock keeps running; the black level of NTSC cameras; the "Calm weak picture" option;
  steadier timing after noise; and less delay between the antenna and the panel, about 2 ms by the original project's
  own figure.
- **Ours:** the date fix from 0.3.7, now used only when that module still has to be held in reset. The goggles' menu
  shows this fork's version number.
- **Replaced:** our two timing changes from 0.3.3 gave way to the original's own timing.

**Tested:** one flight of about three and a half minutes on 21 December. The picture was in sync for the whole flight
by the goggles' log, and the recording had the right date.

**Not known yet:** setting the date again after a reset has not been seen running on real goggles.

## Test build 0.3.7

**20 December 2026. Not released, not flown.**

- **The goggles' date after analog.** The goggles keep their time in the 2.4 GHz module, and holding that module in
  reset for analog lost it. This build sets the date again afterwards. The method is ported from
  [tinkerglass-mod-clock](https://github.com/dmitrii-galantsev/tinkerglass-mod-clock) by dmitrii-galantsev.
- This work went out in 0.3.8.

## Analog FPV 0.3.5

**Released 18 December 2026.**

- **New base:** the original analog v0.6.0. From the original: Live Spectrum by kalabayevaltair, and the panel following
  the camera's clock, which keeps the delay inside the goggles from growing during a flight.
- **Different on purpose:** noisy lines show the line from the frame before, as in 0.3.3, and only the four fold-out
  antennas are used, not the ones in the headband.

**Tested:** test builds were flown on 18 December. The delay inside the goggles stayed flat for the whole flight, about
1 to 5 ms less than 0.3.3 depending on how long you fly. This is an estimate from those flights.

**Not flown before the release:** the builds that were flown still used the headband antennas.

### Test builds 0.3.4

**18 December 2026. Not released.** Builds that ran only until the goggles were switched off, made to choose what went into
0.3.5: the new base alone, then with noisy lines held, then with the panel following the camera's clock, and last
with the headband antennas left unused. The first three were flown, the last was not.

## Firmware check

**On the installer since 17 December 2026.** The installer warns when the goggles report firmware `01.00.1600` but run
another build inside. A second check was added on 18 December. Tested on a computer only, not with goggles in that state.

## Goggles clock

**Released 16 December 2026.** The installer sets the goggles' clock to the computer's, and the goggles save the time about
once a minute so that it does not go back after a restart. Recordings no longer get dates older than earlier ones.
Tested on one pair of goggles, but not across a real power-off.

## Analog FPV 0.3.3

**Released 16 December 2026.** Our first change to how the analog picture is shown.

- **Measured first:** the goggles write their own delay to a log every 10 seconds.
- **Less delay inside the goggles:** a panel that starts late is started once more, and when it has to be set again it
  uses the rate that was measured.

**Tested:** one flight on 16 December. The part inside the goggles was about 0.5 ms shorter, an estimate from that
flight. We have not measured the delay from camera to eye.

## Website

- **English edition,** 16 December 2026, beside the Thai one.
- **Version history on the About page,** 16 December 2026.
- **Tester count,** 16 December 2026. Anonymous: it counts browsers, not people.

## First public version

**15 December 2026.** Based on tinkerglass 0.5.0 (in development) with Analog FPV 0.3.2. The analog reception was the
original's, unchanged.

- **Thai on the goggles.** A Thai font, the placing of vowels and tone marks, line breaks between Thai words, and the
  tinkerglass menus and Analog FPV pages in Thai. You can switch to English.
- **An installer in Thai,** at tangzlol-fpv.com, with a guide to the Windows driver.
- **For developers:** a recorder that saves the raw radio signal to the SD card, and a program that replays it through
  the same receive code on a PC. The first full recording was 60 seconds with no data lost.

**Tested:** the Thai menus and analog worked on real goggles on 15 December, with two flights that day. The pilot reported
on 16 December that a permanent install from the website worked.

---

## Thank you

The work above stands on tinkerglass by Zuim and contributors, and on Analog FPV by MacieGx, yi5, LAP87 and
contributors. Full credits are in the [README](../README.md#credits) and in the
[mod's own notes](../mods/analog/README.md#credits).

<a name="thai"></a>

## สรุปภาษาไทย

ประวัติงานของม็อดนี้ตั้งแต่วันแรก ใหม่สุดอยู่บน ทุกรุ่นที่ปล่อยยังเป็นรุ่นทดสอบ และทดสอบด้วยแว่นชุดเดียวกับกล้อง NTSC เท่านั้น

- **0.3.10** (29 ธ.ค. 2026, ปล่อยแล้ว): กรอบเล็งบอกทิศสำหรับหาโดรนตก ตัวหาโดรนเป็นม็อดของตัวเอง และฐานใหม่จาก tinkerglass ถึง 27 ธ.ค. พร้อมม็อดรุ่นใหม่ กับม็อดใหม่ Themes และ Quality of Life
- **0.3.10-b1 ถึง b6** (27 ถึง 28 ธ.ค., รุ่นทดสอบ): ทำกรอบเล็งทีละขั้น ตัวที่ลองในที่โล่งและบินคือ b4
- **0.3.9** (24 ธ.ค. 2026, ปล่อยแล้ว, บินแล้ว): เสียงเตือนสัญญาณ โหมดหาโดรนตก ปรับภาพ และแก้ปุ่มเมนูไม่ตอบสนองหลังเปิดแว่น
- **0.3.9-b1 ถึง b5** (22 ถึง 23 ธ.ค., รุ่นทดสอบ): ทำทีละส่วนจนเป็น 0.3.9 ตัวที่บินคือ b5
- **0.3.8** (21 ธ.ค., ปล่อยแล้ว, บินแล้ว 1 เที่ยว): ย้ายมาใช้ฐาน analog v0.7.0 ของต้นฉบับ และแก้วันที่ของแว่น
- **0.3.7** (20 ธ.ค., รุ่นทดสอบ, ไม่ได้บิน): ตั้งวันที่ของแว่นกลับหลังใช้ analog งานนี้ไปอยู่ใน 0.3.8
- **0.3.5** (18 ธ.ค., ปล่อยแล้ว, บินบางส่วน): ย้ายมาใช้ฐาน analog v0.6.0 ของต้นฉบับ ความหน่วงในแว่นไม่ไต่ขึ้นระหว่างบิน
- **0.3.4** (18 ธ.ค., รุ่นทดสอบ, บินแล้วยกเว้นตัวสุดท้าย): ลองหลายแบบเพื่อเลือกสิ่งที่จะใส่ใน 0.3.5
- **ตรวจเฟิร์มแวร์** (17 ธ.ค.): เว็บเตือนเมื่อแว่นรายงาน 01.00.1600 แต่ข้างในเป็นรุ่นอื่น
- **เวลาของแว่น** (16 ธ.ค.): เว็บตั้งเวลาให้ และแว่นจำเวลาไว้ คลิปจึงไม่ได้วันที่ย้อนหลัง
- **0.3.3** (16 ธ.ค., ปล่อยแล้ว, บินแล้ว 1 เที่ยว): ลดความหน่วงในแว่นราว 0.5 ms (ค่าประมาณ)
- **เว็บ** (16 ธ.ค.): เพิ่มฉบับอังกฤษ ประวัติเวอร์ชัน และตัวนับผู้ทดสอบแบบไม่ระบุตัวตน
- **รุ่นแรก** (15 ธ.ค., ปล่อยแล้ว, บินแล้ว): เมนูไทยบนแว่น เว็บติดตั้งภาษาไทย และตัวอัดสัญญาณวิทยุสำหรับนักพัฒนา
