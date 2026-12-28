# The direction finder: plan, facts and limits (Tangzlol-FPV Mod)

Status 2026-12-28: tried on goggles as a part of the quick bar (0.3.10-b1, b2 and b3, below), and in the open as a mod of its own,
[mods/tangzlol_finder](../../mods/tangzlol_finder) 0.1.0 with Analog FPV 0.3.10-b4, which gives it what it needs. 0.2.0 with 0.3.10-b6, which shows a frame much
sooner, was tried indoors that evening, **not yet in the open**. 0.2.1 differs only in its words on the screen: lift the goggles before you walk. Built on the released 0.3.9; 0.3.10 has it on tinkerglass of 2026-12-27. The program is [aim.c](../../mods/tangzlol_finder/aim.c); how it is used is in the
[mod's README](../../mods/tangzlol_finder/README.md), "The direction page".

## What was asked for

1. Turn the head, and a blinking frame shows about where the drone's signal comes from. Not a compass.
2. The frame blinks faster the closer the head points to it and the stronger the signal. Outside the screen: an arrow at the edge.
3. The last direction before the picture went is remembered and shown after it.
4. ELRS helps when the analog picture is gone, if that can be done at all.
5. After the first try on goggles: a truer and steadier frame, over the analog picture. The goggles' camera view is not needed.
6. After the second: finding the direction must not be so hard. Turning the whole body round is too much.

## What the tries showed

0.3.10-b1 on 2026-12-27, indoors, one craft, one set of goggles:

- The frame stood beside the drone although that was straight ahead. The simulation says the same of that method: 1.5 m in front of the
  drone the level alone is off by more than 26 to 32° in half of the cases. So near, reflections count more than the head in the way.
- Each double tap for DJI's camera view ended the goggles' recording and began a new clip: DJI's own reaction. The picture's program starting
  again did not.
- The picture's latency was that of 0.3.9 (below).

0.3.10-b2 later that evening, indoors, some 3 m from the craft:

- To have the phases between the antennas, the page had the picture's program take the raw stream of all four, which the goggles then have to combine
  themselves. That was too much for them beside the page: only one look in ten had the head's direction with it, and the antennas never gave a
  direction. After more than a minute a frame came from the level alone, some 30° beside the drone.
- The few good looks say what they should: the phases fit a drone ahead, not one behind. Left and right are not exchanged.
- The picture went away for a moment when the page opened and closed, and came later while it was open (below).

0.3.10-b3 on 2026-12-28, indoors, the direction page open for 34 s:

- The phases came along 0.2 s after the page had opened, and the picture stayed. A first direction was shown after 13 s, and it stayed within a
  few degrees for 14 s, with the head on it. Then the level rose by some 14 dB, and the shown direction went some 13° further while the head was turned
  away from it by more than that. Which of the two was right is not known: nobody measured where the drone was.
- The pilot found it good enough to go on with.

0.3.10-b4 with the finder as a mod of its own (0.1.0) on 2026-12-28, in the open, two searches for a drone on the ground, heard with some -70 and -80 dB at first:

- The pilot walked up to the drone both times. The picture stayed, and its latency was that of 0.3.9 (below).
- The frame came only after 48 and 52 s. The direction had been steady long before that, but how well the looks were foretold stayed just under
  what was asked for (0.27 to 0.41, and 0.42 was needed): with so many reflections a clear answer is rare. In the end the walking brought it.
- Beside the drone the arrow pointed to the side for seconds: there every step changes the direction.
- The head's samples lie some 30 ms behind the phases. Put together without that, the looks fitted a little worse.

0.3.10-b6 with 0.2.0 that evening, indoors, two searches for a drone some metres away:

- The frame came after 7.4 and 9.5 s, and the pilot was beside the drone after 43 and 26 s.
- Both frames came from the level: the pilot turned by some 270° at once, which is what the level needs. In the first search the frame stood 10 to
  24° beside the way they looked, in the second one 1 to 2°. The phases gave no direction in either, so what 0.2.0 changed is not proven.

## How it finds the direction now

The headset's two fold-out antennas, A2 on the left and A3 on the right, are some 17 cm apart, about three waves of 5.8 GHz. Straight ahead
both hear the drone at the same moment; turned away, one hears it earlier. The phase between them is
`size * sin(angle to the drone) + first`: `size` is 2π times the antennas' distance in waves, about 21 rad, `first` what receivers and cables
add. It goes round about once for every 17° of turning, so one look fits many directions, but over some 90° of turning only one direction explains
all looks. That much the head does without the body. [aim_wave.h](../../mods/tangzlol_finder/aim_wave.h) keeps for each direction, together with `size` and `first`, how likely it is, multiplies that with
what each look says, and lets it blur with time, as the pilot walks. It shows a direction only when most of it lies within 10° to
both sides, and when the looks are foretold clearly better than by chance.

Since 0.2.0 that goes in two steps. After four good seconds, what was not good taken off, the frame stands about there: as wide as it gets (13° to
both sides), and when the head is on it, the card says "Probably this way: lift the goggles, walk, look again". Within the limits that 0.1.0 had for any
direction, for 0.6 s, it is clear, and the frame as narrow as it is sure. Seconds count, not answers: on the goggles the page asked for a direction
only some 3.6 times a second, not five times. Without a look the time stands still, and after three seconds without any all begins anew. A step
that was lost for a moment is back in half the time: until then the page shows the old direction, for 10 s at most, and by then the looks may know
better.

The radio's second core combines the antennas, as in 0.3.9, and what comes from there has no phases left. But the eight weights that it combines
with hold them: an antenna's weight is how its signal lies against the sum, turned back ([cp_mrc4.h](../../mods/analog/hook/cp_mrc4.h)). So the
radio sends them along, one of the eight numbers with each frame, in a byte of the header that was zero before
([iq_pack.h](../../mods/analog/view/iq_pack.h)). Eight frames, 1 ms, make a set; a lost one begins a new set ([waves.h](../../mods/analog/waves.h)).
They are whole numbers and rather small. Against what the samples themselves say that is 0.3 to 2.8° of phase (three recordings), at most 0.2° of
direction. The goggles have nothing more to combine, and the picture goes on as it is. The format has a number of its own (`IQP_PROTO`), so that a
radio that still has another build's program in it is loaded anew.

The level of the signal, 0.3.10-b1's way, stays for a rough direction where the phases give none. It takes a whole turn.

Were left and right exchanged, the answer would be exactly behind the pilot. Beside what 0.3.10-b2 heard, two facts say that they are not: A3 is
the right one of the fold-out antennas, found by covering them by hand (README.md), and the samples' spectrum is not mirrored: in a recording
(2026-12-24) the sync pulses are the lowest frequency, as they are on the air ([a drone camera recorded with an ordinary
receiver](https://batchdrake.github.io/ntsc-i)). A draft of 0.3.10-b2 also had the level turn the answer round when it said the opposite for three
seconds. That is gone: after a walk past the drone, or beside a wall, the level can be wrong for minutes, and it would have turned a right
answer round.

## Simulations

Made-up signals (the mod's `test/aim_wave_test.c` has a small part of it): a direct wave and 24 reflections, uneven antennas, the head in the way, a pilot who
sways, turns once in 12 to 20 s and then walks to the frame. The dB in both tables hold at 10 m: closer by the direct wave is stronger, at 3 m by
some 9 dB. 40 searches for each line; 9 of 10 shown directions were off by less than this at the end of the turn / walking / 1.5 m in front of the drone:

| The direct wave against all reflections | left against right antenna (0.3.10-b2) | the level alone (0.3.10-b1) |
|---|---|---|
| +10 dB, 10 m away | 7° / 8° / 9° | 15° / 21° / 49° |
| +3 dB, 10 m away | 9° / 8° / 10° | 18° / 26° / 60° |
| -3 dB, 3 m away (a room) | 8° / 9° / 9° | 15° / 12° / 18° |
| 0 dB, 10 m away | 18° / 14° / 10°; no direction in 8 of 40, the first one wrong by over 30° in 4 of 32 | not simulated |
| reflections only | no direction from the antennas; a rough one from the level in 8 of 40 | the same |

With the head alone, 45° to each side and back in 5 s, for 24 s at most, and the finder 0.2.0's two steps. The field of `test/aim_wave_test.c`, 400
searches for each line, the drone 7 to 13 m away (the room: 2 to 4 m); how far off the first shown direction was. "A clear one" is what 0.1.0 waited for:

| The direct wave against all reflections, and where the drone is | a direction | a clear one | half of the first ones after / 9 of 10 after | 9 of 10 off by less than | off by over 25° |
|---|---|---|---|---|---|
| +10 dB, within 60° of the middle of the turning | in all 400 | in all 400 | 7.4 s / 7.8 s | 9.3° | none |
| +3 dB, within 60° | in all 400 | in 376 | 8.6 s / 10.0 s | 10.3° | none |
| 0 dB, within 60° | in 385 | in 178 | 9.4 s / 16.0 s | 11.5° | 2 |
| -3 dB, within 60° | in 235 | in 34 | 12.8 s / 20.0 s | 13.8° | 7 |
| -3 dB, 3 m away (a room), within 60° | in all 400 | in all 400 | 7.6 s / 8.8 s | 10.1° | none |
| +10 dB, anywhere, also behind | in all 400 | in 377 | 7.4 s / 9.0 s | 9.2° | 1 |
| +3 dB, anywhere | in 325 | in 205 | 9.0 s / 15.2 s | 10.0° | 6 |
| reflections only, anywhere | in 45 | in 1 | 18.6 s / 22.0 s | | 24 of the 45 |

With 60° to each side there is a direction in 392 (0 dB) and 249 (-3 dB) of 400, within 60°; with 30° in 340 (+10 dB) and 284 (+3 dB). With nothing but
reflections 60° give one in 31 of 400, a whole turn in 18, 30° in 33; a clear one in 1, 8 and 2. So a drone behind the pilot, or a place with many
reflections, still takes a turn with the body, or some steps.

The two searches in the open, worked out again on a PC from their `aim.log` with 0.2.0: the first frame after 11 and 21 s instead of 48 and 52, 27° and 15° beside the
way that was walked in the end. In the first one it stood 25 to 32° beside that way until 23 s, within 16° from 24 s on, and was clear from 48 s on; in the
second one never more than 17° beside it, and clear from 38 s on. The search indoors (0.3.10-b3): after 10.0 s instead of 13.4, 5° off.

Two numbers are little, so the same searches once more, as if the page had been opened at any of their first 45 seconds:

| | the first frame with 0.1.0, half of the times / 9 of 10 within | with 0.2.0 | off the way walked, half / 9 of 10 / most |
|---|---|---|---|
| the first search | 26 s / 46 s, in 3 of 45 none before the drone | 12 s / 21 s | 7° / 27° / 31° |
| the second | 33 s / 50 s, in 3 of 45 none | 19 s / 26 s | 12° / 17° / 18° |

These openings share most of their seconds: they are two searches, not ninety. And the pilot had no frame to look at in most of that time; with one they
would have turned and walked another way.

What the real antennas, a real head and real walls do to the phases is **not measured**.

## Decisions

- No frame rather than a guess.
- But a wide one early rather than a narrow one late: who sees about where to go starts to walk, and that brings what turning does not. The price is more
  false frames where only reflections are left (the table). With the head on the frame the card therefore says "probably" as long as it is not clear.
- Very near the drone, from -36 dB on, no arrow, and the card says to look round. With a strong transmitter that begins further away: the frame
  is still there for who looks at it.
- The frame is as wide as twice the error that is reckoned with, on both sides: the less is known, the wider.
- The blinking goes from one flash in 1.2 s to two and a half in a second: faster flashing can harm people with photosensitive epilepsy.
- The remembered direction is where the pilot looked in the last 20 s with a picture, the strong moments counting most. In flight
  nobody turns all the way round, so it is not a measured direction. It is blue, with its age, and gone after 30 minutes. It holds as
  long as the pilot stays about where they stood; walking away from there, or a drift of the motion sensor, makes it wrong.
- The page never takes the picture away, not even for a second. All the same: never in flight.
- Until there is a direction a bar shows how far it is to one: how much has been turned, how sure it is and how well the looks fit, the
  least of the three, and in its last part for how long that has been good. After 15 s without one, the card says to turn again or to walk a little.
- Without the phases (fewer than four antennas received) the page still works, by the level alone and with a whole turn.
- `aim.log` keeps what was heard, so that a try on goggles shows where the way is wrong, and others can be tried on it on a PC. A thread of its
  own writes it, as flash can keep a writer waiting for seconds.
- A mod of its own, not a part of Analog FPV: the maintainer of upstream's Analog FPV asked for that ([PR 66](https://github.com/tinkerglass-org/tinkerglass-mod-analog/pull/66)),
  and it can then be installed or left out by itself. Analog FPV keeps what only it can do: measuring, the head's direction in flight, the beeps. The price is about
  half a second when it is opened from the quick bar, as the bar has to be off the screen first.

## ELRS: what is possible

| Question | Answer |
|---|---|
| Where is its level measured? | The uplink's at the drone's receiver, the downlink's at the module in the remote. The goggles have no ELRS radio |
| Does the drone send when the link is lost? | No: the receiver's program sends telemetry only while it is connected ([rx_main.cpp](https://github.com/ExpressLRS/ExpressLRS/blob/master/src/src/rx_main.cpp), `HandleSendDataDl`). As long as it hears the remote, the values come, also with the video transmitter dead |
| Can the values reach the goggles? | In principle: the remote's TX backpack can pass the telemetry on, if its telemetry mode is set to that, over Wi-Fi (UDP broadcast, to the port set for MAVLink, 14550 unless changed; [Tx_main.cpp](https://github.com/ExpressLRS/Backpack/blob/master/src/Tx_main.cpp)) or ESP-NOW ([ELRS](https://www.expresslrs.org/software/antenna-trackers/), [a guide](https://xnuclearsquirrel.github.io/SquirrelCast-Public/manuals/receiving-telemetry-from-elrs-backpack-over-wifi.html)). The goggles could take the first one with the Network mod. It needs a remote with such a backpack, set up for it. Wi-Fi beside analog on the goggles is **not tried** |
| Near or far, or which way? | Near or far. A direction only if the remote is held to the chest and the whole body turns, as its level is the remote's, not the head's: the same sums as aim.h, **not tried** |

So it can help, but not by itself and not for everybody. Today without any work of ours: the remote's own tools, EdgeTX's Model
Locator or the ELRS Finder script, beep by that level while the goggles show the remembered direction. A receiver for the backpack's telemetry
is a second step, after a goggles test of the frame has shown that a direction can be had at all.

## Latency

With the finder closed the picture's path is not changed: the head's direction is read five times a second by the thread that draws the
reception HUD, the last in line of the viewer's threads, and it never waits for the program that has it. New against 0.3.9, also with the finder
never opened: the goggles' motion sensor sends its 100 values a second while analog is on (core.hub, one small helper program), and the
radio's service holds a second subscription, so that the heading's zero stays the same from one picture to the next. With 0.3.10-b1 that cost
nothing that shows: `radio.log`'s `panel` figure was 1.2 to 1.4 ms with a clean picture, 0.3.9's 1.3 ms (only the part in the goggles, from a
row's end on the air to the panel; the whole way from the camera to the eye is about 27 ms by tinkerglass's measurement). 0.3.10-b2 had 1.2 ms with
the direction page closed and 2.45 ms with it open, where the goggles combined the antennas themselves: too much, that way is given up.
In 0.3.10-b3 the radio's second core puts down eight bytes for each piece of 0.13 ms, its first core puts one of them into the header, and the goggles add up a few
numbers for every eighth piece. It had 1.3 ms with the page closed and open, in one minute of picture (2026-12-28), and so had 0.3.10-b4 with the finder as a mod
of its own, in a quarter of an hour of picture, closed, open and in flight. 0.3.10-b6, in which Analog FPV is b4's but for its number, had 1.2 to 1.3 ms with
the page open. Every build is measured. Over 1.8 ms, with the page closed or open: no release.

## Before a release, on goggles

0. The finder as a mod of its own: opened from the quick bar and from the console's Mods, closed again, both ten times; the tile says "Off" without it.
1. On the bench, analog alone: `panel`, `missed`, the lost counters and the viewer's CPU as in 0.3.9, with the finder closed and with the direction page open.
2. The page: the picture stays when it opens and closes; the head alone gives a direction, and how soon; keys, card, blinking, the arrow's side right for left and right turns.
3. The antennas: the frame on the drone and not exactly behind the pilot; `aim.log` read for how alike the two are, their distance, and that A3 is the right one.
4. In the open, a drone at 20, 50 and 100 m, props off: three turns each, the shown direction against the real one, `aim.log` kept.
5. The same indoors at 3 to 5 m, and walking to it.
6. The motion sensor's drift: the frame on a mark, 10 minutes, how far it went.
7. Picture lost with the drone carried away: the blue frame's direction.
