# SPDX-License-Identifier: AGPL-3.0-or-later
# Runs nullsim over kinds of flight and seeds, by strength and nulled, and prints a table (2026-12-23).
#   python cases.py <nullsim> <recording.iqp> <first seed> <seeds> [set ...]        (all of them if none is named)
import re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
exe, rec, first, seeds = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
L = 976.190     # samples a line of the camera in the recording
SETS = {
 "main": [("nobody else", "-sir 200"), ("nobody else, K3", "-sir 200 -k 3"), ("ours +20 dB", "-sir 20"), ("ours +10 dB", "-sir 10"), ("equal, still", "-sir 0 -k 60 -fd 0"),
          ("equal, K10 200 Hz", "-sir 0"), ("equal, K10 500 Hz", "-sir 0 -fd 500"), ("equal, K3 200 Hz", "-sir 0 -k 3"), ("equal, K0 200 Hz", "-sir 0 -k 0"), ("equal, K3 500 Hz", "-sir 0 -k 3 -fd 500"),
          ("ours -10 dB, K3 200 Hz", "-sir -10 -k 3"), ("ours -20 dB", "-sir -20"), ("a third one, -6 dB", "-sir 0 -sir2 6")],
 "wild": [("bursts +0 dB", "-sir 200 -burst 0"), ("bursts +10 dB", "-sir 200 -burst -10"), ("bursts +0 and an equal one", "-sir 0 -burst 0"), ("echo -6 dB 150 ns", "-sir 200 -echo 6"), ("echo and an equal one", "-sir 0 -echo 6"),
          ("gain steps of 6 dB, equal", "-sir 0 -gstep 6"), ("on and off", "-sir 0 -offt 0.7"), ("weak: 3 dB an antenna", "-sir 200 -snr 3"), ("weak: 0 dB", "-sir 200 -snr 0"), ("weak: -3 dB", "-sir 200 -snr -3"),
          ("6 dB an antenna, equal", "-sir 0 -snr 6"), ("both at the start, ours +6 dB", "-sir 6 -on 0"), ("10 degrees apart", "-sir 0 -k 12 -deg 10")],
 "alone": [("echo as strong, 100 ns", "-echo 0 -etau 100"), ("echo as strong, 300 ns", "-echo 0 -etau 300"), ("echo -3 dB 60 ns, K0 200 Hz", "-echo 3 -etau 60 -k 0"), ("echo -3 dB 200 ns, K0 500 Hz", "-echo 3 -etau 200 -k 0 -fd 500"),
           ("echo -6 dB 600 ns", "-echo 6 -etau 600"), ("echo -3 dB 200 ns, 3 dB an ant.", "-echo 3 -etau 200 -snr 3"), ("K0 500 Hz", "-k 0 -fd 500"), ("K0 500 Hz, 3 dB an antenna", "-k 0 -fd 500 -snr 3"), ("gain steps of 6 dB", "-gstep 6"),
           ("receivers 20 ns apart", "-ns 20"), ("receivers 40 ns apart, K3", "-ns 40 -k 3"), ("clipped", "-top 200"), ("very quiet", "-top 6"), ("gone for 1.5 s", "-secs 2.8 -away 0.4 -until 1.9"),
           ("bursts +0 dB, gone 3.8 s, anew", "-burst 0 -secs 5.5 -away 0.4 -until 4.2 -anew 100300"), ("bursts +10 dB, gone 3.8 s, anew", "-burst -10 -secs 5.5 -away 0.4 -until 4.2 -anew 100300"),
           ("half bursts, gone 3.8 s, anew", "-burst 0 -duty 0.5 -secs 5.5 -away 0.4 -until 4.2 -anew 100300"), ("bursts +0 dB, gone 0.5 s, anew", "-burst 0 -secs 1.8 -away 0.4 -until 0.9 -anew 100300")],
 "syncs": [("line syncs 14 samples apart, equal", "-sir 0 -from 5 -from2 %.7f" % (5 + 15735 * L / 15.36e6)), ("the same, K3 200 Hz", "-sir 0 -k 3 -from 5 -from2 %.7f" % (5 + 15735 * L / 15.36e6)), ("the same, ours -10 dB", "-sir -10 -from 5 -from2 %.7f" % (5 + 15735 * L / 15.36e6)),
           ("exactly together, K3 200 Hz", "-sir 0 -k 3 -from 5 -from2 %.7f" % (5 + (15735 * L + 13.9) / 15.36e6)), ("the same, ours -10 dB", "-sir -10 -k 3 -from 5 -from2 %.7f" % (5 + (15735 * L + 13.9) / 15.36e6)),
           ("half a line apart", "-sir 0 -from 5 -from2 %.7f" % (5 + 15735.5 * L / 15.36e6))],
 "away": [("ours gone for 5 ms, equal", "-sir 0 -away 0.4 -until 0.405"), ("for 0.1 s", "-sir 0 -away 0.4 -until 0.5"), ("for 0.5 s", "-sir 0 -secs 1.8 -away 0.4 -until 0.9"), ("for 0.5 s, ours -10 dB, K3", "-sir -10 -k 3 -secs 1.8 -away 0.4 -until 0.9"),
          ("for 1.5 s", "-sir 0 -secs 2.8 -away 0.4 -until 1.9"), ("for 2.5 s", "-sir 0 -secs 3.8 -away 0.4 -until 2.9"), ("for 2.5 s, K3 200 Hz", "-sir 0 -k 3 -secs 3.8 -away 0.4 -until 2.9"), ("for 5 s, K3 200 Hz", "-sir 0 -k 3 -secs 6.8 -away 0.4 -until 5.4"),
          ("for 1.5 s, syncs together", "-sir 0 -secs 2.8 -away 0.4 -until 1.9 -from 5 -from2 %.7f" % (5 + 15735 * L / 15.36e6)),
          ("0.5 s, its camera on anew, K3", "-sir 0 -k 3 -secs 1.8 -away 0.4 -until 0.9 -anew 100300"), ("2.5 s, its camera on anew, K3", "-sir 0 -k 3 -secs 3.8 -away 0.4 -until 2.9 -anew 100300"), ("5 s, its camera on anew, K3", "-sir 0 -k 3 -secs 6.8 -away 0.4 -until 5.4 -anew 100300"),
          ("2.5 s, on anew, bursts", "-sir 0 -burst 0 -secs 3.8 -away 0.4 -until 2.9 -anew 100300"), ("5 s, on anew, bursts", "-sir 0 -burst 0 -secs 6.8 -away 0.4 -until 5.4 -anew 100300")],
 "clocks": [("equal, K3, +50 ppm, 3 s", "-sir 0 -k 3 -secs 3.3 -ppm 50"), ("equal, K3, -50 ppm, 3 s", "-sir 0 -k 3 -secs 3.3 -ppm -50"), ("ours -10 dB, K3, +200 ppm, 2 s", "-sir -10 -k 3 -secs 2.3 -ppm 200"), ("ours +20 dB, -200 ppm, 2 s", "-sir 20 -secs 2.3 -ppm -200"),
            ("gone for 0.5 s, +200 ppm", "-sir 0 -secs 1.8 -away 0.4 -until 0.9 -ppm 200"), ("gone for 2.5 s, K3, +50 ppm", "-sir 0 -k 3 -secs 3.8 -away 0.4 -until 2.9 -ppm 50"), ("gone for 2.5 s, K3, -50 ppm", "-sir 0 -k 3 -secs 3.8 -away 0.4 -until 2.9 -ppm -50"),
            ("gone for 5 s, K3, +50 ppm", "-sir 0 -k 3 -secs 6.8 -away 0.4 -until 5.4 -ppm 50")],
 "past": [("%s, %d ppm" % (n, ppm), "-sir %d -k 3 -secs 2 -from 5 -from2 %.7f -ppm %d" % (sir, 5 + (15750 * L + d) / 15.36e6, ppm))             # its lines and fields run past ours
          for n, sir, d, ppm in (("ours +10 dB, K3", 10, 600, 50), ("equal, K3", 0, 600, 50), ("ours -10 dB, K3", -10, 600, 50), ("ours -10 dB, K3", -10, -600, -50), ("equal, K3", 0, 800, 10))],
 "blocked": [("echo -3 dB 300 ns, still", "-sir 200 -echo 3 -etau 300 -k 60 -fd 0 -secs 1.8 -block 0.5 -unblock 1.3"), ("echo -3 dB 600 ns", "-sir 200 -echo 3 -etau 600 -fd 20 -secs 1.8 -block 0.5 -unblock 1.3"),
             ("echo -6 dB 1 us", "-sir 200 -echo 6 -etau 1000 -fd 20 -secs 1.8 -block 0.5 -unblock 1.3"), ("echo -6 dB 3 us, 200 Hz", "-sir 200 -echo 6 -etau 3000 -secs 1.8 -block 0.5 -unblock 1.3"),
             ("echo -3 dB 100 ns, 200 Hz", "-sir 200 -echo 3 -etau 100 -secs 1.8 -block 0.5 -unblock 1.3"), ("echo -3 dB 600 ns, and an equal one", "-sir 0 -echo 3 -etau 600 -fd 20 -secs 1.8 -block 0.6 -unblock 1.3")],
 "battery": [("gone for 12 s, its camera on anew", "-sir 0 -secs 13.4 -away 0.4 -until 12.4 -anew 100300"), ("the same, with bursts", "-sir 0 -burst 0 -secs 13.4 -away 0.4 -until 12.4 -anew 100300"), ("gone for 12 s, K3", "-sir 0 -k 3 -secs 13.4 -away 0.4 -until 12.4")],
 "places": [("from %d s and %d s, equal, K3" % (a, b), "-sir 0 -k 3 -secs 3 -from %d -from2 %d" % (a, b)) for a, b in ((1, 20), (9, 52), (14, 36), (20, 3), (26, 47), (33, 10), (39, 23), (45, 16), (50, 28), (55, 41))],
}
def seconds(options): return float((re.findall(r"-secs (\S+)", options) or [1.2])[-1])
def one(job):           # some seeds of one case, by strength and nulled
    name, k, options, s, many = job
    o = subprocess.run([exe, "-rec", rec, "-on", "0.3", "-mode", "2", "-seed", str(s), "-seeds", str(many)] + options.split(), capture_output=True, text=True).stdout
    return [(name, k, int(m[1]), int(m[0]), [float(x) for x in m[2:]]) for m in re.findall(
        r"seed (\d+) mode (\d): sinr 1% (\S+) 10% (\S+) med (\S+) bad (\S+) taken (\S+) flips \d+ fields (\d+) ours (\d+)", o)]
jobs = []
for name in sys.argv[5:] or SETS:
    for k, (_, o) in enumerate(SETS[name]):
        o = ("-sir 200 " if name == "alone" else "") + o; at_once = max(1, min(8, round(6 / seconds(o))))
        jobs += [(name, k, o, s, min(at_once, first + seeds - s)) for s in range(first, first + seeds, at_once)]
jobs.sort(key=lambda j: -(j[4] + 1) * seconds(j[2]))                      # the long ones first
res = {}
with ThreadPoolExecutor(24) as ex:                                        # up to 3 GB each
    for rows in ex.map(one, jobs):
        for name, k, mode, seed, x in rows: res.setdefault((name, k, mode), []).append(x)
for name in sys.argv[5:] or SETS:
    print("%-32s | %-46s | %s" % ("%s, seeds %d to %d" % (name, first, first + seeds - 1), "by strength: median, worst 10 %, on the other one, fields ours", "nulled; worst run"))
    for k, (n, _) in enumerate(SETS[name]):
        row = []
        for mode in (0, 1):
            r = res.get((name, k, mode), [])
            if len(r) != seeds: sys.exit("%s, %s: %d of %d runs" % (name, n, len(r), seeds))
            row.append("%6.1f dB %6.1f dB %6.1f %% %6.1f %%" % (sum(x[2] for x in r) / len(r), sum(x[1] for x in r) / len(r), sum(x[4] for x in r) / len(r), 100 * sum(x[6] for x in r) / max(sum(x[5] for x in r), 1)))
        print("%-32s | %-46s | %s; %3.0f %%" % (n, row[0], row[1], min(100 * x[6] / max(x[5], 1) for x in r)))
