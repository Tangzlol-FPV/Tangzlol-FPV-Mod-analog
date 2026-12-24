#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# rules.sh <rules> <processes>: the situations of the README's table, some seeds each, as they are written in rules.c
{
for s in 1 2 3; do echo "show 0 $s"; echo "burst_alone 0 $s"; done
for s in 1 2 3; do for x in 0.2 1 5; do for m in "0 0" "0 1" "1 0" "1 1"; do echo "gone $x $s $m"; done; done; done
for s in 4 5 6 7 8 9 10 11 12 13 14 15 16; do echo "gone 0.2 $s 1 0"; done                     # both come on in the same moment
for s in 1 2; do echo "gone 30 $s 0 0"; echo "gone 30 $s 0 1"; echo "gone 38 $s 1 0"; echo "gone 45 $s 1 0"; done
for s in 1 2 3; do for x in 0.3 3 7 10; do echo "echo $x $s 0"; done; echo "echo 1 $s 1"; done
for s in 1 2 3; do for x in -3 -2 0 4; do echo "weak $x $s"; done; done
} | xargs -P "$2" -L 1 "$1" | sort -t: -k2 -k1,1V
