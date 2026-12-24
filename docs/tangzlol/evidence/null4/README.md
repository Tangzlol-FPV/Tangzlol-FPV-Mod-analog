# Nulling another transmitter with the four antennas (`mods/analog/view/null4.c`): how it was worked out, 2026-12-23 and 24

**Simulated. Nothing here ran on goggles, and nothing was flown.** The one input is a recording made on them on 2026-12-15
(`good_R8_60s.iqp`, 60 s of an Air65's NTSC picture on R8 in a room with 5.8 GHz Wi-Fi; 1.8 GB, on the Owner's PC, not in the repository).
**0.4.0-b3's code was not reviewed from outside** (the Owner's decision for this round); 0.4.0-b1 and b2 were (`../antigravity_phase22/`).

- `CRITERIA.md`: what "acceptable" had to mean, written before the runs it judges. It does not name absences (ours gone for a while and back); they were
  added on the way, see 7 below.
- `nullsim.c`: the simulation; its head says how to build and run it. `cases.py`: the kinds of flight, seeds, tables.
- `results_*.txt`: seeds from 98001 on, not used in development, with the code of 0.4.0-b3 (commit 91a952b2).
  Development used seeds 1 to 9712, 10001 to 10016, 20001 to 20016, 30001 to 30016 (0.4.0-b1's tables), 40001 to 40016, 50001 to 50016 (b2's), 61001 to 61016, 81001 to 81008, 90001 to 90016,
  92001 to 92016, 93001 to 93016, 94001 to 94016, 96001 to 96016 and 97001 to 97016 (six earlier runs of all these tables, each of which was to be the last one, see 13 to 15 below), and mostly the stretches at
  5.0 s and 31.7 s; `results_places` has others. 0.4.0-b2's tables are in the history of these files.
- `results_alone.txt`: the same with nobody else on the air: echoes much stronger than in `results_wild`, receivers unlike each other, clipping, bursts while ours is gone.
- `results_blocked.txt`: something stands in the direct path for 0.8 s, and only an echo is left. New.
- `results_past.txt`: the other one's lines and fields run past ours at once, and are for some tenths of a second where an echo's would be. New.
- `results_battery.txt`: the drone gone for twelve seconds and switched on anew, while another one stays on.
- `rules.c`, `rules.sh`, `results_rules.txt`: the situations of the table in the mod's README: who is ours when, and how soon; both cameras NTSC, both PAL, and one of each. New.
- `two.c`, `solo.c`, `echo.c`, `results_two.txt`, `results_solo.txt`, `results_echo.txt`: flights made up of random events, see below. New.
- `anew.py`: which of `two.c`'s losses need our drone to have been switched off and on. New.
- `guard.c`, `fuzz.c`: whether the code stays in its memory, whatever comes from the antennas. New.
- `lines.c`, `drift.py`, `results_drift.txt`: how evenly the recording's camera sends its lines, and what a line's start looks like.

## Against the criteria
| | Result |
|---|---|
| A. Nobody else: fields not fewer (0.2 points allowed), median at most 1 dB less, the worst tenth of weak signals at most 0.3 dB worse | met: 100 and 100 % against 100 and 100; median +0.1 dB; at 3, 0 and -3 dB an antenna 100, 98.1 and 94.5 % of the fields against 99.8, 98.1 and 73, the worst tenth +0.3, +0.6 and +1.4 dB |
| B. One other, +10 to -10 dB, K3 to 200 Hz, K10 to 500 Hz: 99 % of the fields | met: 100 to 100 % |
| C. No lasting take-over in 98 % of the runs | met: none; the worst run of B has 100 % |
| D. Coming and going, gain steps, bursts, a third one, echoes: not worse than by strength | met. With a third one: 98.6 % (6.5 % by strength) |
| E. Under 5 % of the four cores | **estimated**, not measured on the goggles: about 2 % of the four cores alone and 4 to 5 % with another one or with bursts, if they run at 1.8 GHz, which is a guess |

## Random flights
`cases.py` asks the questions that were thought of. The three generators ask others: each seed is a flight of 3 to 30 s in which something happens every second or so, at random. They use only what the
viewer uses (`null4_reset`, `null4_gap`, `null4_iq`) and compare what goes out with the best that four weights could have done at that moment, so what nobody could have shown is not counted.

| | flights | setting off | 0.4.0-b2 | 0.4.0-b3 | longest stretch without our picture, b2 and b3 |
|---|---|---|---|---|---|
| `two.c`: another pilot comes and goes; either camera on anew, bursts, fades, samples missing, gain steps | 192 | 44.7 % | 18.7 % | 3.2 % | 4.9 s, 4.7 s |
| `solo.c`: nobody else; bursts of every length, ours gone and on anew, samples missing, gain steps | 160 | 8.5 % | 0.91 % | 0.07 % | 1.6 s, 100 ms |
| `echo.c`: nobody else; up to three echoes, the direct path blocked and free again | 198 | 5.6 % | 2.43 % | 0.14 % | 1.3 s, 28 ms |
| `echo.c`: the same with another pilot | 202 | 22.6 % | 5.88 % | 1.06 % | 2.6 s, 1.5 s |

Seeds from 95001 on, not used in development, the same flights in all three columns (development: 61000 to 68106 and 91001 to 91600). 90 % of what is left of the first row is of one kind: the other one had come on while ours was off, see "Left".
**All that was lost for longer than 0.07 s in the first row came after ours had been switched off and on anew** at some time before in the same flight (`anew.py`; 76.0 s of the 76.8 s in stretches; the rest of them all together 0.8 s, 68 ms at the
longest). With echoes, another pilot and the direct path blocked it can be longer: over 0.1 s in 6 stretches of 202 flights, 1.5 s at the most (setting off: 176, 5.0 s).

"Setting off" is `mrc4.c`, by strength, on the same flights (`echo.c` with `-strength`, `solo.c`'s own column, `two.c` with mrc4_iq() in null4_iq()'s place); its longest stretches with echoes were 1.7 s alone and 5.0 s with another pilot.

**It stays in its memory and in its time**: the parts of the unit test and 128 000 frames of 1 to 8192 samples with anything in them (noise, the ends of the scale, jumps, gaps) were played with the samples, the results and the
state right at the edge of memory that may not be touched, and with undefined behaviour trapped: nothing was touched, and
no number was lost (`guard.c`, `fuzz.c`). On a PC no frame took more than about twice as long as the average one.

## What the simulation showed on the way
1. Following one transmitter only is not enough: whoever is there while ours fades is taken for it. Two are followed.
2. The recording has breaks of 0.6 ms every 102.4 ms, a Wi-Fi beacon's interval, and shorter ones. Made-up signals would not have had them; the first versions lost ours there.
3. Making the two found waves independent of each other within a piece left them half mixed. Each is now fitted by itself.
4. A line's place counted through the fields was half a line off in every second field. Found with other stretches of the recording.
5. The check by the camera's lines was itself wrong while two cameras' syncs fall together: ours was lost for four fifths of the time. Lines that fit both count for nobody
   (`results_syncs`).
6. `nullsim` prints the best that four weights could do. Against one other the median is 0.2 dB (weak), 0.5 (standing still), 1 (10 m/s, equal) and 1.6 dB (10 m/s, 10 dB weaker) under it,
   and 2.7 to 3.7 dB at 26 m/s, where pieces shorter than 0.13 ms would gain and cost more (0.4.0-b1).
7. **Ours gone for a while and back**: the first versions, which met A to E, then showed the other one's picture for good in up to all runs (0 to 90 % of the fields after 1.5 to 2.5 s).
   The decoder's own length of a line is good to 4 ppm, 150 samples after 2.5 s. A camera's lines are far steadier (`results_drift`): a filter over the fields tells them
   to 1.7 samples after 2.5 s. With that the lines say who is ours as soon as it is back.
8. A dark bar in the other one's picture can look like a sync for some lines, and two cameras' lines run past each other once every second or so (`results_clocks`, clocks up to 200 ppm
   apart). So lines count in a row only.
9. An echo of ours that has a place of its own was taken for another transmitter and cost fields with nobody else there.
10. The first review (Antigravity, phase 22) found the worst one: a pilot alone, with bursts like Wi-Fi in the air, whose drone was gone for four seconds. A burst had ours' name when it came
    back, and ours was nulled for a second and more. Rounds 2 to 4 went on with the same: states in which a pilot who is alone has the other one's name, and bursts cut the picture as long as they go on.
    Every answer until then had been a length of time: what stays longer than a burst is somebody. 0.4.0-b2 looked for lines instead.
11. **0.4.0-b3 goes on from there.** Round 5 passed b2 with four things to do before a flight (R5-1 to R5-4), and the generators above, written then, showed that they were of a kind: b2 knew ours by what the *decoder*
    said of its lines, a field later and only while the picture was good, and between that and the next sample it had to wait, doubt, try and take back, each a state of its own. Taken one by one the four could be
    mended, and the next thousand flights had others. So null4.c now follows the lines of *both* cameras itself, in the samples, piece by piece. The decoder is not asked, and ten of those states are gone. What is left are four rules:
    - Whoever has a camera is ours, at once, as long as there is no proof of two. A pilot alone cannot lose the picture for longer than some 10 ms by a wrong name.
    - The proof is two cameras in the same pieces, for 5 ms all in all, whose line syncs are more than 100 samples apart (no echo is so late, or it came 2 km further) or whose field syncs are in other lines.
    - Lines exchange the two names in the piece in which they say so (two lines in a row), also while both waves have one place, and in a field sync.
    - A camera that is gone is remembered for 40 s, with what it was. When its lines and fields go on from where they were, it is that again.
12. What it took to make them hold, all found by the generators:
    - Lines that fit by chance: at the edge of hearing, one line of noise in some hundred does. Four in a row say something, sixteen are a camera.
    - A long pulse of the field sync can be missed in a fade, and the field seems to begin a line or two too late. A camera that nobody was found for is asked for again after some fields.
    - Two remembered cameras can both be "perhaps this one" while the new one's line length is not known well enough yet. Then it is asked again, and the first good answer is not taken.
    - Two waves of one camera, a strong one that is not wholly nulled or an echo, are one pilot, not two.
    - Weak cameras: with ours 3 dB under the noise at each antenna and another one 10 dB stronger, b2 showed ours in none of the fields and b3 in 76 % of them (seeds 81001 to 81008).
13. Three more that the generators had not shown, as their pictures are made up, their clocks far apart, and nothing in them happens in the same millisecond. All three were found after what was to be the last run
    of the tables (parts 18 to 20 of `null4_test.c`):
    - Where the line syncs of the two fall together, a line that fits both says nothing. But when ours broke off for half a millisecond, two of its lines that did not fit ours any more counted as "the names are
      exchanged", and the other one's picture went out for a millisecond or two: with ours 20 dB stronger that was 22 % of the fields, for as long as the syncs were together. Now only the field sync of one of
      the two says who is who there.
    - Two cameras whose lines and fields run past each other at once were taken for one camera and its echo: up to 33 % of the fields lost in the tenths of a second that this takes. b2 did not have that
      (0 to 0.2 % in the same cases). Now whoever was once seen further from ours than any echo comes is another camera, until somebody else has that name (`results_past`).
    - Ours gone for some tenths of a second with nobody else there, and back in the very moment in which another one came on: for the first millisecond neither has shown sixteen lines. Who had them first got ours' name, and when
      one of ours' long pulses had come just before, ours was not remembered either: in 14 of 24 such returns the other one's picture stayed for good. Now nobody new gets that name while lines of ours are seen, and what is
      remembered of ours stays until its fields have gone on (`results_rules`: 16 of 16 back within 3 ms).
14. Then the code was gone through twice more with timelines instead of random flights: up to three cameras that come, go and are switched on anew at given moments, short returns, gaps, late echoes, PAL, transmitters
    of another deviation. (Internal checks by the same AI model that wrote the code. They do not replace a review from outside.) They found thirteen more, most of them about what is remembered of a camera: it was written down a
    field too late, or written over by somebody who knew less, or not aged, or not known again. b2 had most of them as well. A third look, at what mended the last six of these, found that one of them had brought two
    faults of its own, and that a third had been there all along: the last three rows of the table. Parts 21 to 27 of `null4_test.c` play thirteen of these sixteen; in how many of many runs each ours was lost for
    longer than it should be, some of them for good, with the code as it was before each was mended and now:

    | | runs | before | 0.4.0-b3 |
    |---|---|---|---|
    | ours back for 25 ms only, before another one comes on for the first time | 300 | 172 | 0 |
    | ours back for 45 ms only beside the other one, after five seconds | 300 | 118 | 1 |
    | the other one was alone for a while before it was beside ours; then ours is switched on anew | 300 | 167 | 1 |
    | a third one comes and goes in between | 300 | 300 | 1 |
    | nobody for eight seconds, ours anew beside the other one: 80 ms late | 300 | 294 | 2 |
    | one camera PAL, the other one NTSC, our direct path blocked, an echo of 0.5 or 1 us left | 400 | 84 | 0 |
    | the same with an echo of 4 us, NTSC and NTSC or NTSC and PAL | 300 | 1 | 2 |
    | nobody for five seconds, then both back at once, ours anew; both were another pilot's then | 300 | 7 | 0 |
    | the other one's fields begin 3 to 8 lines from ours, as an echo's may seem to, and ours is back beside it: 0.1 s late | 300 | 300 | 0 |
    | only an echo 8 to 16 samples (0.5 to 1 us) late is left, then nothing; somebody new comes on, and then ours is back by the direct way | 300 | 218 | 3 |
    | ours comes by two ways in turn, 14 or 15 samples (0.3 km) apart, with another pilot there | 300 | 285 | 3 |
    | nobody else; ours has a weak echo, is gone itself for 31 ms and comes back from elsewhere: the echo stays the picture | 300 | 111 | 0 |
    | ours with an echo is back after 0.25 s, somebody new comes on, and its lines run past ours' within some 10 to 90 ms, their fields some lines apart | 300 | 142 | 2 |

    (`null4_test 22 <n>` with n = 0, 3 ... 297: more than 2.6 ms lost later than 50 ms after its return; `null4_test 21 <n>` with n = 0 ... 99: more than 8 ms lost; parts 23 and 24 with n = 0, 6 ... 294: more than 50 and 67 ms;
    part 25 with n = 0, 20 ... 980: more than 8 ms of a second; part 26 with n = 0, 40 ... 2960 and part 27 with n = 0, 500 ... 24500: more than 67 ms.)
    The other three: a camera whose lines were by chance where another one's had been, and whose transmitter has another deviation, kept that one's height of the sync, so that none of its lines fitted (part 6);
    ours 15 dB weaker than the other one was not looked for in some places when it came back (4 of 104 such returns, now 1); and the other pilot's lines, seen in ours' wave for a moment, got ours' name (one of 400 flights of `echo.c`).
15. Two of the last three rows (ours by two ways in turn, and the other one's lines that run past ours') were first mended by keeping a camera's place where it was while its lines came by a longer way, and moving it at once
    when they came by a shorter one. The sixth run of the tables showed what that cost elsewhere: moving at 10 m/s among many reflections, with the line syncs of the two together, 85.5 % of the fields were ours, where it
    had been 99. Now a camera's place follows its lines as it always did, but lines that lately come more than five samples later or sooner than they had to, on the average, say nothing of its clock. That mends these rows
    as well and has the 99 % again.
16. While another pilot's picture is shown, the reception HUD now says NO SIG and the signal alarm sounds: until b2 a clear picture of somebody else counted as ours.
17. **Left**:
    - **The other one came on only while ours was off, and ours was switched on anew.** The one that is on alone counts as ours, and nothing in the signal says otherwise. It keeps the name, and ours, when it is back, is "another pilot".
      The pilot has to choose again: the setting off for two seconds and on, with the drone near the goggles. When ours ran on (behind something for up to 40 s) it is known again within some 60 ms.
    - Of the same kind: the other one was alone for a while and counted as ours, went, and ours was switched on anew. When the other one comes back within 40 s it is "who was ours first", and its picture is shown.
      Asking who was ours for longer mends this one and lost more in the random flights (5.2 % for 4.2), so it was left.
    - Somebody new comes on while ours is away, and by chance its lines begin within some 32 samples and its fields within some two lines of where ours' would: it is taken for ours, and ours, when it is back, is "another
      pilot" until the pilot chooses again. By the size of that window it is about one new camera in a thousand.
    - A camera that is remembered and a new one can agree by chance, in the place of the lines and fields and in their length: two of 192 flights had it, 20 s after the old one was last seen.
    - An echo that comes 2 km further than the direct path (over 100 samples, 6.5 us) counts as another camera: up to a quarter of a second of snow when the direct path is blocked, and NO SIG over the own picture when the echo was
      there first. Two strong echoes close together can make a field seem to begin elsewhere; in 7 of 30 made-up cases that counted as a second pilot for a while, with some 3 % of the time lost.
    - **Another pilot comes on, and within some 15 ms something blocks our direct path, while an echo about as strong is left.** Neither camera was seen beside the other one for long enough, and the other one can get ours'
      name: then its picture is shown until the direct path is free again. With the direct path gone 3 to 15 ms after the other one had come on, for a third of a second, that was so in 49 of 120 made-up cases with an echo 30 to 60
      samples (0.6 to 1.2 km) late; with one of 3 to 23 samples, 0.1 to 0.2 s were lost in 14 of 120. It was the same before the last changes. A rule that mended nine tenths of the first lost more in other cases (one of
      them for good), so it was left.
    - When the direct path is blocked and an echo is left, some ms are lost at the changeover, now and then up to 0.1 s. With another pilot on the channel and ours coming by two ways in turn, every change to a way that is some 20
      samples (0.4 km) longer or more costs some ms: 12 % of the time with a change every 15 ms, 4 % with one every 50 ms (20 and 30 samples), 0.5 % with 17 samples, and up to 15 nothing.
    - Ours 15 dB weaker than the other one or more, back in a place in which hardly anything of it stands out beside that one: not found as long as the other one is on the air (1 of 104 returns at 15 dB, 3 of 60 at 17 dB,
      10 of 60 at 20 dB).
    - A camera that was there for less than a tenth of a second is not remembered.
    - A third one: 98.6 % (6.5 % by strength) of the fields. Four antennas could null three others at best; two are followed.
    - Where the line syncs of the two fall together, nothing but their places tells them apart between two field syncs. With ours 10 dB weaker, both among fast reflections, and the recording's own bursts in both of
      them, the two were exchanged now and then for up to a field: 6.6 % of the fields in the worst 2.3 s that were found (b2 3.6 %; seeds 90001 to 90016), 0.7 % in `results_syncs`.
    - Both weak and among reflections, ours lost for some hundredths of a second now and then. In the reviewers' cases of round 4, repeated with this version, nothing is longer than 10 ms (b2 0.97 s); a few changes earlier one was 0.22 s, so it is luck as well.
    - It costs more than b2: see E, and the README of the mod.

## Where the simulation is kinder than the goggles
- Receivers alike in everything but, in some cases, a delay; no uneven passband, no difference between I and Q, no overload near a strong transmitter. The gain comes down at once.
- Bursts are made-up noise from one direction, about as wide as the picture's signal, not real Wi-Fi. In `nullsim` one echo, not many. The second transmitter's camera is the first one's at another
  time, with a clock of its own only in `results_clocks` and in the generators, whose pictures are made up.
- No load, no threads. PAL only in signals that are made up altogether (`results_rules`, parts 13 and 21 of the unit test), never with the decoder. Missing samples only in the generators. The viewer's correction of the carrier's offset (`offset_remove`) is left out, by strength and nulled alike.
- "10 degrees apart" and even 0 degrees still leave the drones apart by the random phase of two of the antennas: the goggles' antennas have not been measured.

## Not known
How alike the goggles' four receivers are over the channel's width; how they bear a transmitter near by; whether 123 MB/s over USB, combining on the goggles and this
together keep up; a real PAL camera; other cameras (how steady their lines are, just after they were switched on above all; b3 leans on that more than b2 did); a flight. The breaks in (2) are put down to Wi-Fi from their interval alone.
