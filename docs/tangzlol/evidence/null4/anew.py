# SPDX-License-Identifier: AGPL-3.0-or-later
# anew.py <file> ...: what `two one <seed>` prints, a file a flight. Of the stretches without our picture: was ours switched on anew at any time before in that flight, or never?
import glob, re, sys
tot = {True: [0, 0.0, 0.0], False: [0, 0.0, 0.0]}; flights = 0; judged = 0; long_ = []
for f in sorted(x for a in sys.argv[1:] for x in glob.glob(a)):
    t = open(f, encoding='utf-8', errors='replace').read().split('\n'); flights += 1
    anew = [float(m[1]) for l in t for m in [re.match(r'\s*([\d.]+) s  OURS is back after .*camera anew', l)] if m]
    for l in t:
        m = re.match(r'\s*([\d.]+) to\s+([\d.]+) s\s+NOT THERE for ([\d.]+) ms, (\d+) %', l)
        if m:
            a = float(m[1]); ms = float(m[3]); k = any(x <= a for x in anew); s = tot[k]; s[0] += 1; s[1] += ms; s[2] = max(s[2], ms)
            if not k and ms > 30: long_.append((ms, re.split(r'[\\/]', f)[-1].split('.')[0], a, l.split('after:')[-1].strip()))
    j = re.search(r'judged ([\d.]+) s', '\n'.join(t)); judged += float(j[1]) if j else 0
print(flights, 'flights, judged %.0f s' % judged)
for k in (True, False): print('ours was switched on anew before it' if k else 'ours was never switched on anew before it', ': %d stretches, %.2f s in all, longest %.1f ms' % (tot[k][0], tot[k][1] / 1000, tot[k][2]))
print('longest without:', sorted(long_, reverse=True)[:10])
