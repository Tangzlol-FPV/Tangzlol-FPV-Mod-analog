# Nulling another transmitter with the four antennas (`mods/analog/view/null4.c`): how it was worked out, 2026-12-23

**Simulated. Nothing here ran on goggles, and nothing was flown.** The goggles were not connected; the one input is a recording made on them on 2026-12-15
(`good_R8_60s.iqp`, 60 s of an Air65's NTSC picture on R8 in a room with 5.8 GHz Wi-Fi; 1.8 GB, on the Owner's PC, not in the repository).

- `CRITERIA.md`: what "acceptable" had to mean, written before the runs it judges. It does not name absences (ours gone for a while and back); they were
  added on the way, see 7 below.
- `nullsim.c`: the simulation; its head says how to build and run it. `cases.py`: the kinds of flight, seeds, tables.
- `results_*.txt`: seeds from 50001 on, not used in development, with the code of 0.4.0-b2 (commit 7b462c28).
  Development used seeds 1 to 9712, 10001 to 10016, 20001 to 20016, 30001 to 30016 (0.4.0-b1's tables) and 40001 to 40016, and mostly the stretches at 5.0 s and 31.7 s;
  `results_places` has others.
- `results_alone.txt`: the same with nobody else on the air: echoes much stronger than in `results_wild`, receivers unlike each other, clipping, bursts while ours is gone.
- `results_battery.txt`: the drone gone for twelve seconds and switched on anew, while another one stays on.
- `lines.c`, `drift.py`, `results_drift.txt`: how evenly the recording's camera sends its lines, and what a line's start looks like.

## Against the criteria
| | Result |
|---|---|
| A. Nobody else: fields not fewer (0.2 points allowed), median at most 1 dB less, the worst tenth of weak signals at most 0.3 dB worse | met: 100 and 100 % against 100 and 100; median +0.0 dB; at 3, 0 and -3 dB an antenna 100, 98.2 and 94.1 % of the fields against 100, 98.1 and 73.1, the worst tenth +0.2, +0.6 and +1.4 dB |
| B. One other, +10 to -10 dB, K3 to 200 Hz, K10 to 500 Hz: 99 % of the fields | met: 99.9 to 100 % |
| C. No lasting take-over in 98 % of the runs | met: none; the worst run of B has 98 % |
| D. Coming and going, gain steps, bursts, a third one, echoes: not worse than by strength | met. With a third one it is far from solved: 70.3 % (8.7 % by strength) |
| E. Under 5 % of the four cores | **estimated** from the arm64 machine code (loops counted, not measured): about 2 % alone, 3 to 4 % with another one at 1.8 GHz, which is a guess at the clock |

## What the simulation showed on the way
1. Following one transmitter only is not enough: whoever is there while ours fades is taken for it. Two are followed.
2. The recording has breaks of 0.6 ms every 102.4 ms, a Wi-Fi beacon's interval, and shorter ones. Made-up signals would not have had them; the first versions lost ours there.
3. Making the two found waves independent of each other within a piece left them half mixed. Each is now fitted by itself.
4. A line's place counted through the fields was half a line off in every second field. Found with other stretches of the recording.
5. The check by the camera's lines was itself wrong while two cameras' syncs fall together: ours was lost for four fifths of the time. Lines that fit both now count for nobody
   (`results_syncs`).
6. `nullsim` prints the best that four weights could do. Against one other the median is 0.2 dB (weak), 0.5 (standing still), 1 (10 m/s, equal) and 1.6 dB (10 m/s, 10 dB weaker) under it,
   and 2.7 to 3.7 dB at 26 m/s, where pieces shorter than 0.13 ms would gain and cost more.
7. **Ours gone for a while and back**: the first versions, which met A to E, then showed the other one's picture for good in up to all runs (0 to 90 % of the fields after 1.5 to 2.5 s).
   The decoder's own length of a line is good to 4 ppm, 150 samples after 2.5 s. A camera's lines are far steadier (`results_drift`): a filter over the fields tells them
   to 1.7 samples after 2.5 s. With that the lines say who is ours as soon as it is back, and also in the field sync, where they did not count before: that alone took the
   other hard cases from 97 to 99 % up to 100.
8. A dark bar in the other one's picture can look like a sync for some lines, and two cameras' lines run past each other once every second or so (`results_clocks`, clocks up to 200 ppm
   apart). So lines count in a row only, and the other one alone never becomes ours by a few of them.
9. Away for longer than some three seconds, ours cannot be told by its lines at once. The other one can: its picture was shown meanwhile, and its lines are known. When it took
   ours' name, whoever comes is tried for some fields.
10. An echo of ours that has a place of its own was taken for another transmitter and cost fields with nobody else there. It fits our lines through a whole field, which no other camera does.

11. The first review (Antigravity, phase 22) found the worst one: a pilot alone, with bursts like Wi-Fi in the air, whose drone was gone for four seconds. A burst had ours' name when it came
    back, and ours was nulled for a second and more. Now ours counts as there only while its lines are seen, what comes without it has to stay longer than a burst, and who
    stays for 20 ms and is not known to be another one is ours (`results_alone`).
12. Rounds 2 to 4 (`../antigravity_phase22/`) went on with the same: states in which a pilot who is alone has the other one's name, and bursts cut the picture as long as they go on. Two were
    left in 0.4.0-b1 (R4-1, R4-2). Every answer until then had been a length of time: what stays longer than a burst is somebody. 0.4.0-b2 looks for lines instead. The lowest level of a
    line is the tip of its sync, and the next one comes a line later; 24 that do, less two for each that does not, are a camera. In the simulation that takes 2 ms, and holds for 96 % of the
    time at 4.6 dB over the noise and 58 % at 3.1 dB, where there is no picture to speak of; noise never gets there. In the reviewer's cases nothing is lost any more, but for one second in the one
    that exchanges the two names by hand.
13. The first version of that knew another pilot within two milliseconds, and took echoes of ours for one more often than b1 (one row of `results_alone` had 1.4 dB for 13.9 in the worst tenth).
    Now somebody is another pilot after eight lines that are not ours, or after 8 ms with a sync where ours is; and who is heard alone, with our lines eight times in a row, is ours at once.
14. **Left**:
    - Our drone switched on anew while another one is on, both moving at 10 m/s among reflections: one or two of 16 runs stay with the other one. With the same 16 seeds, fields that are ours in b1 and b2:
      away for 0.5 s 93.5 and 87.3 %, for 2.5 s 81.4 and 90.9, for 5 s 87.3 and 94.1, with bursts 78.9 and 87.7 (2.5 s), 98.8 and 100 (5 s). For the first 50 ms nothing but its place says
      that it is ours, and when the two cross in that time they can be exchanged. Standing still for twelve seconds, as when a battery is changed, it goes well (`results_battery`).
    - A pilot alone, switched on anew, with bursts ten times as strong: 94.8 % of the fields (b1 92.8 with the same seeds), but 40 % in one run of 16. A burst takes our name for the time being, and as the
      old camera's lines are still remembered, the new one's need a whole field to take it back: some 20 ms are lost each time, until the old ones are forgotten, ten seconds after they were last seen.
    - A strong echo of ours, 0.3 us late or more, counts as another pilot (round 5, R5-2): when something blocks the direct path, it is nulled for up to a second before it is shown.
    - Round 5 was a PASS with no MAJOR; these and its R5-1, R5-3 and R5-4 are to be done before this is flown with.

## Where the simulation is kinder than the goggles
- Receivers alike in everything but, in some cases, a delay; no uneven passband, no difference between I and Q, no overload near a strong transmitter. The gain comes down at once.
- Bursts are made-up noise from one direction, about as wide as the picture's signal, not real Wi-Fi. One echo, not many. The second transmitter's camera is the first one's at another
  time, with a clock of its own only in `results_clocks`.
- No missing samples, no load, no threads, no PAL. The viewer's correction of the carrier's offset (`offset_remove`) is left out, by strength and nulled alike.
- "10 degrees apart" and even 0 degrees still leave the drones apart by the random phase of two of the antennas: the goggles' antennas have not been measured.

## Not known
How alike the goggles' four receivers are over the channel's width; how they bear a transmitter near by; whether 123 MB/s over USB, combining on the goggles and this
together keep up; PAL; other cameras (how steady their lines are, just after they were switched on above all); a flight. The breaks in (2) are put down to Wi-Fi from their interval alone.
Our drone switched on anew while another one is on stays the weakest point (`results_away`, "its camera on anew"): nothing but its place, and the other one's lines, says that it is ours.
