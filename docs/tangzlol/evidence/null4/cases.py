# SPDX-License-Identifier: AGPL-3.0-or-later
# Runs nullsim over kinds of flight and seeds, by strength and nulled, and prints a table (2026-12-23).
#   python cases.py <nullsim> <recording.iqp> <first seed> <seeds> [set]
import re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
exe, rec, first, seeds = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4]); which = sys.argv[5] if len(sys.argv) > 5 else "main"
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
 "battery": [("gone for 12 s, its camera on anew", "-sir 0 -secs 13.4 -away 0.4 -until 12.4 -anew 100300"), ("the same, with bursts", "-sir 0 -burst 0 -secs 13.4 -away 0.4 -until 12.4 -anew 100300"), ("gone for 12 s, K3", "-sir 0 -k 3 -secs 13.4 -away 0.4 -until 12.4")],
 "places": [("from %d s and %d s, equal, K3" % (a, b), "-sir 0 -k 3 -secs 3 -from %d -from2 %d" % (a, b)) for a, b in ((1, 20), (9, 52), (14, 36), (20, 3), (26, 47), (33, 10), (39, 23), (45, 16), (50, 28), (55, 41))],
}
def one(a):
    o = subprocess.run([exe, "-rec", rec] + a.split(), capture_output=True, text=True).stdout
    m = re.search(r"sinr 1% (\S+) 10% (\S+) med (\S+) bad (\S+) taken (\S+) flips \d+ fields (\d+) ours (\d+)", o)
    return [float(x) for x in m.groups()] if m else None
cases, S = SETS[which], range(first, first + seeds)
if which == "alone": cases = [(n, "-sir 200 " + o) for n, o in cases]
with ThreadPoolExecutor(5 if which == "battery" else 24) as ex:        # 3 GB each
    res = list(ex.map(one, ["-secs 1.2 -on 0.3 -lag 1 %s -mode %d -seed %d" % (c[1], m, s) for c in cases for m in (0, 1) for s in S]))
print("%-32s | %-46s | %s" % ("seeds %d to %d" % (S[0], S[-1]), "by strength: median, worst 10 %, on the other one, fields ours", "nulled; worst run")); k = 0
for c in cases:
    row = []
    for m in (0, 1):
        r = [x for x in res[k:k + seeds] if x]; k += seeds
        row.append("%6.1f dB %6.1f dB %6.1f %% %6.1f %%" % (sum(x[2] for x in r) / len(r), sum(x[1] for x in r) / len(r), sum(x[4] for x in r) / len(r), 100 * sum(x[6] for x in r) / max(sum(x[5] for x in r), 1)))
    print("%-32s | %-46s | %s; %3.0f %%" % (c[0], row[0], row[1], min(100 * x[6] / max(x[5], 1) for x in r))); sys.stdout.flush()
