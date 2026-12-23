# Nulling another transmitter with the four antennas (`mods/analog/view/null4.c`): how it was worked out, 2026-12-23

**Simulated. Nothing here ran on goggles, and nothing was flown.** The goggles were not connected; the one input is a recording made on them on 2026-12-15
(`good_R8_60s.iqp`, 60 s of an Air65's NTSC picture on R8 in a room with 5.8 GHz Wi-Fi; 1.8 GB, on the Owner's PC, not in the repository).

- `CRITERIA.md`: what "acceptable" had to mean, written before the runs it judges. It does not name absences (ours gone for a while and back); they were
  added on the way, see 7 below.
- `nullsim.c`: the simulation; its head says how to build and run it. `cases.py`: the kinds of flight, seeds, tables.
- `results_*.txt`: seeds from 7001 on, looked at for the first time for these tables, with the code as it is here.
  Development used seeds 1 to 816, 1001 to 1016, 2001 to 2016, 3001 to 3024, 5001 to 5016 and 6001 to 6024, and mostly the stretches at 5.0 s and 31.7 s; `results_places` has others.
- `lines.c`, `drift.py`, `results_drift.txt`: how evenly the recording's camera sends its lines, and what a line's start looks like.

## Against the criteria
| | Result |
|---|---|
| A. Nobody else: fields not fewer (0.2 points allowed), median at most 1 dB less, the worst tenth of weak signals at most 0.3 dB worse | met: 100 and 100 % against 100 and 100; median +0.1 dB; at 3, 0 and -3 dB an antenna 100, 98.2 and 94.8 % of the fields against 100, 98.1 and 76.9, the worst tenth +0.3, +0.5 and +1.3 dB |
| B. One other, +10 to -10 dB, K3 to 200 Hz, K10 to 500 Hz: 99 % of the fields | met: 99.9 to 100 % |
| C. No lasting take-over in 98 % of the runs | met: none; the worst run of B has 98 % |
| D. Coming and going, gain steps, bursts, a third one, echoes: not worse than by strength | met. With a third one it is far from solved: 65 % (8.6 % by strength) |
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

## Not known
How alike the goggles' four receivers are over the channel's width; how they bear a transmitter near by; whether 123 MB/s over USB, combining on the goggles and this
together keep up; PAL; other cameras (how steady their lines are, just after they were switched on above all); a flight. The breaks in (2) are put down to Wi-Fi from their interval alone.
Our drone switched on anew while another one is on stays the weakest point (`results_away`, "its camera on anew"): nothing but its place, and the other one's lines, says that it is ours.
