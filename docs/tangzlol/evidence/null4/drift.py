# SPDX-License-Identifier: AGPL-3.0-or-later
# How far off a camera's line syncs are, seconds after the fields they were told from (2026-12-23). Reads what lines.c prints.
import math, sys
v = [l.split() for l in open(sys.argv[1])]
pos, own, sync = [int(x[0]) for x in v], [float(x[1]) for x in v], sorted(float(x[2]) for x in v)
line = 976.19; n = [0]
for a, b in zip(pos, pos[1:]): n.append(n[-1] + round((b - a) / line))
print("%d fields; the decoder's own length of a line %.4f to %.4f, the sync's height %.4f to %.4f" % (len(pos), min(own[60:]), max(own[60:]), sync[0], sync[-1]))
def fit(i, N):          # a straight line through the last N fields
    xs, ys = [n[k] - n[i] for k in range(i - N + 1, i + 1)], [pos[k] - pos[i] for k in range(i - N + 1, i + 1)]
    mx, my = sum(xs) / N, sum(ys) / N
    b = sum((x - mx) * (y - my) for x, y in zip(xs, ys)) / sum((x - mx) ** 2 for x in xs)
    return pos[i] + my - b * mx, b
ahead = (0.1, 0.5, 1, 2.5, 5, 10)
print("samples off so many seconds later, rms and 99 %%:%s" % "".join("%14g s" % t for t in ahead))
for N in (6, 15, 30, 60, 120):
    row = []
    for t in ahead:
        k = round(t * 59.94); e = []
        for i in range(N + 60, len(pos) - k, 5):
            a, b = fit(i, N); e.append(abs(pos[i + k] - a - b * (n[i + k] - n[i])))
        e.sort(); row.append("%7.1f %7.1f" % (math.sqrt(sum(x * x for x in e) / len(e)), e[int(0.99 * len(e))]))
    print("told from the last %3d fields                    %s" % (N, " ".join(row)))
bs = [fit(i, 60)[1] for i in range(70, len(pos), 120)]; m = sum(bs) / len(bs)
print("a line's length over the minute, ppm from its mean: " + " ".join("%+.2f" % ((b / m - 1) * 1e6) for b in bs))
