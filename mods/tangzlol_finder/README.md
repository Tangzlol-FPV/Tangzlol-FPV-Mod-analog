# Lost drone finder

A mod for [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) on DJI Goggles 3: find a drone that is down by the signal of its
analog video transmitter. It needs the [Analog FPV](https://github.com/tinkerglass-org/tinkerglass-mod-analog) mod, which receives that
signal with the goggles' own radio, and it only listens: the drone's battery has to be connected and its transmitter on.

**For now it needs the Analog FPV 0.3.10 of [Tangzlol-FPV Mod analog](https://github.com/Tangzlol-FPV/Tangzlol-FPV-Mod-analog)**, a fork: tinkerglass's
own Analog FPV does not send the levels yet.

## Use

1. Turn analog on and tune it to the drone's channel, or stay on it after a crash.
2. Open the tinkerglass console, Mods, Lost drone finder, **Find my drone**. The picture goes on behind the card.
3. Turn slowly, then lift the goggles and walk where it beeps faster. Or push the joystick up for the direction page, which shows about which way it is.

The card shows the level of the tuned channel (smoothed over about half a second), the strongest so far, whether it is stronger or weaker
than 2.4 s ago, and which side of the headset hears it best. A beep comes every 1.5 s at -88 dB and every 0.13 s at -28; weaker than about
-76 dB only with a picture. OK switches the sound, Left starts the strongest anew, Up goes on to the direction, Back closes. Without analog
the card says so and closes after 15 s.

### The direction page

Look slowly far to the left, then to the right, about 45 degrees to each side, until the bar is full: a blinking frame then stays about
where the signal comes from. Turn until it is at the mark in the middle of the screen, then lift the goggles and walk that way. **With the
goggles on you do not see where you step: never walk with them before your eyes, or have somebody beside you.** With many
reflections the first frame is a wide one and may be 30 degrees off: stop after some steps, look left and right again, and it gets narrower. When
there is no frame after a while, turn round once with the whole body, or try from another spot. It blinks faster the closer the head points to it and the
stronger the signal, under three times a second; outside the screen an arrow at the edge shows which way to turn. From about -36 dB, a few metres
from the drone, there is no arrow any more and the card says "Very near": look round you, as every step changes the direction there. Left starts
anew, OK switches the sound, Back closes.

It is no compass: between walls it may be wrong or find no direction, and then shows none. In blue, with its age, it shows the last direction
when nothing is heard any more: its own, or the one in which you looked in the last 20 seconds before the picture went. It is kept for 30
minutes, and gone when analog is turned off.

## What it cannot do

- It hears the channel, not the drone: another transmitter on it, or a strong one beside it, sounds the same. Without lines on time the beep
  is lower and the card says "A signal without a picture"; that needs -76 dB, as Wi-Fi and others came up to -60 dB without a picture in our
  logs. An empty channel measures -83 to -92 dB there.
- Many flight controllers can lower the transmitter's power when disarmed: then it is heard from less far.
- How much the sides tell about the direction is not measured. A body between the goggles and the drone takes more.
- The direction page has been tried by one pilot: indoors for half a minute, when it was still a part of Analog FPV, and in the open with 0.1.0,
  two searches for a drone on the ground (2026-12-28). They walked up to it both times, but the frame came only after 48 and 52 seconds. With 0.2.0
  they looked twice indoors that evening: the frame came after 7 and 9 seconds and they walked up to the drone both times. But it came from the
  level alone, as they had turned by some 270 degrees at once: the direction from the antennas, which 0.2.0 gives sooner, is **not proven on goggles
  yet**. Worked out from what was recorded in the two searches in the open, its wide frame comes after 11 and 21 seconds, at first 27 and
  15 degrees beside the way that was walked in the end. Had the page been opened at any other of their first 45 seconds, it would come within 12
  and 19 seconds half of the times (0.1.0: 26 and 33), up to 31 degrees beside that way. How far off a frame is has not been measured in any
  other way. 0.2.1 finds in the same way; only its words on the screen are new: lift the goggles before you walk.
- Behind a wall or a hill only reflections may be left. Simulated, with nothing but those, 5 to 11 of 100 searches show a frame, by how far the head
  is turned, and it may point anywhere.
- "Very near" goes by the level: with a strong transmitter it comes from further away, with a weak one only beside the drone.
- It has not been used for a drone that was really lost.

## How it works with Analog FPV

They are programs of two mods and talk through datagram sockets in Analog FPV's run directory ([analog.h](analog.h)):

| Socket | From, to | What |
|---|---|---|
| `run/analog/finder.sock` | Analog FPV's picture program to this mod | five times a second, while either page is open: the strongest antenna's level, the lines on time, each antenna's level, the channel |
| `run/analog/wave.sock` | Analog FPV's picture program to this mod | five times a second, while the direction page is open: how alike the left antenna and each of the other three hear the signal and the phase between them, in cells of 20 ms |
| `run/analog/beep.sock` | this mod to Analog FPV's library in DJI's UI | one short pattern for the goggles' buzzer; Analog FPV plays it with DJI's own player |

and a file, `run/analog/aim.dir`: the last direction, written by Analog FPV when the picture goes, and by this mod when its direction page
closes after it found one, with an Analog FPV that sends the phases. Analog FPV removes it when analog is turned on and when it is turned off.

While this mod listens on `finder.sock`, Analog FPV's signal alarm is silent. An Analog FPV without `wave.sock` leaves the direction page the level
alone: it then takes a whole turn, and the answer is a rough one. Which versions this one is made for is in `requires` in [mod.json](mod.json).

The direction comes from the two fold-out antennas. They are some 17 cm apart, three waves of 5.8 GHz: turned away from the drone, one hears it
earlier than the other, and the phase between them goes round about once for every 17 degrees of turning. One look fits many directions, looks
over 90 degrees only one ([aim_wave.h](aim_wave.h)). It takes the picture with all four antennas ("Antennas" in Analog FPV's settings). The
head's direction comes from the goggles' motion sensor through core.hub. It has no north and drifts.

`aim.log` in the mod's data directory (with `aim.log.1` a little over 4 MB at most) has what the direction page heard and what it made of it, to
try other ways on it afterwards. `C` lines, 50 a second: time in ms, the head's yaw, pitch and roll (yaw 999: not known), gain, the levels of
R0, R1, A2 and A3 in tenths of a dB, and how A3, R0 and R1 lie against A2 (real and imaginary part, 992: fully alike). `R` lines, some
four a second: what was shown and why (`fine` 1: about this way, 2: clear; `close` 1: very near), and the program's processor time in ms.

Another program can open the card with tinkerglass's launch request for `tangzlol_finder` (`device/sdk/tg_request.h`), once its own popup is closed: there
is one popup at a time.

## Tests

The tests use tinkerglass's helpers, so they run in a checkout of it that has this repository at `mods/tangzlol_finder`:

```sh
npx tsx --test "mods/tangzlol_finder/test/*.test.ts"
pnpm tg dev pack --dir=mods/tangzlol_finder
```

The logic, the level page's timing and what is drawn run on any PC with a C compiler, the program itself on Linux.

## Licence and credits

AGPL-3.0-or-later ([LICENSE](LICENSE), [NOTICE](NOTICE)). By Tangzlol_FPV, for tinkerglass by Zuim and contributors and the Analog FPV mod by
MacieGx, yi5, LAP87 and contributors: `dgram.h`, `later.h` and the message formats are Analog FPV's.
