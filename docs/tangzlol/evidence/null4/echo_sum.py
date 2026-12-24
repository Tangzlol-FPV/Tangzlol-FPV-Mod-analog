# SPDX-License-Identifier: AGPL-3.0-or-later
# sum.py <name> <files of `echo run`>: the table, the ten worst scenarios and a line of JSON
import sys, json
name, files = sys.argv[1], sys.argv[2:]
F = "seed secs judged lost wrong longest at n100 n1000 other judged_alone lost_alone ne blocked with_other his late".split()
R = []
for f in files:
    for l in open(f, encoding='utf-8'):
        w = l.split()
        if len(w) == len(F) + 1 and w[0] == 'S': R.append(dict(zip(F, map(float, w[1:]))))
if not R: print("no scenario was finished"); print(json.dumps(dict(tree=name, scenarios=0))); sys.exit(1)
R.sort(key=lambda r: r['seed'])
def row(title, q):
    if not q: return {}
    s = sum(r['judged'] for r in q); lost = sum(r['lost'] for r in q); d = dict(scenarios=len(q), signal_s=round(sum(r['secs'] for r in q), 1), judged_s=round(s, 1), lost_permille=round(1000 * lost / max(s, 1e-9), 3), wrong_permille=round(1000 * sum(r['wrong'] for r in q) / max(s, 1e-9), 3),
        dark_100ms=int(sum(r['n100'] for r in q)), dark_1s=int(sum(r['n1000'] for r in q)), hit_100ms_percent=round(100 * sum(r['longest'] > .1 for r in q) / len(q), 2), hit_1s_percent=round(100 * sum(r['longest'] > 1 for r in q) / len(q), 2), longest_ms=round(1000 * max(r['longest'] for r in q), 1))
    print("%-34s %6d %9.1f %9.1f %9.2f %9.2f %8d %7d %8.1f %8.1f %10.1f" % (title, d['scenarios'], d['signal_s'], d['judged_s'], d['lost_permille'], d['wrong_permille'], d['dark_100ms'], d['dark_1s'], d['hit_100ms_percent'], d['hit_1s_percent'], d['longest_ms'])); return d
print("%-34s %6s %9s %9s %9s %9s %8s %7s %8s %8s %10s" % (name, "runs", "signal s", "could s", "lost o/oo", "his o/oo", "0.1-1 s", "> 1 s", "%>0.1 s", "%>1 s", "longest ms"))
A = [r for r in R if not r['other']]; B = [r for r in R if r['other']]
a = row("nobody else", A); row("  echoes under 0.3 us", [r for r in A if r['late'] < 4.6]); row("  the latest 0.3 to 1 us", [r for r in A if 4.6 <= r['late'] < 15.4]); row("  the latest over 1 us", [r for r in A if r['late'] >= 15.4])
b = row("another pilot", B); c = row("all", R)
print("the ten worst: seed, longest stretch, where, all that was lost, of it the other's picture"); W = sorted(R, key=lambda r: (-r['longest'], -r['lost']))[:10]
for r in W: print("  %6d  %8.1f ms at %7.1f ms  lost %8.1f ms  his %8.1f ms  %s%s" % (r['seed'], 1000 * r['longest'], r['at'], 1000 * r['lost'], 1000 * r['wrong'], "another pilot" if r['other'] else "nobody else", ", the direct path blocked" if r['blocked'] else ", the direct path free"))
print(json.dumps(dict(tree=name, seeds=[int(R[0]['seed']), int(R[-1]['seed'])], alone=a, other=b, all=c, worst=[[int(r['seed']), round(1000 * r['longest'], 1)] for r in W])))
