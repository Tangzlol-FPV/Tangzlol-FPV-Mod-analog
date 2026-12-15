#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Turns th.txt (the Thai of the goggles' own screens) into ../lang_th.h, which draw.c includes.
Run: python3 device/lib/ui/lang/gen_lang.py     (--check: fail if lang_th.h is not what th.txt gives)"""
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
OUT = HERE.parent / "lang_th.h"
HOLE = re.compile(r"%[ds]")


def entries(text: str):
    out, seen = [], set()
    lines = [l for l in text.split("\n") if not l.startswith("#")]
    for block in "\n".join(lines).split("\n\n"):
        pair = [l for l in block.split("\n") if l.strip()]
        if not pair:
            continue
        if len(pair) != 2:
            raise SystemExit(f"th.txt: an entry is two lines, the English and the Thai: {pair!r}")
        en, th = pair
        if en in seen:
            raise SystemExit(f"th.txt: twice: {en!r}")
        if HOLE.findall(en) != HOLE.findall(th):
            raise SystemExit(f"th.txt: the Thai of {en!r} has other %d/%s than the English")
        if re.search(r"%[ds]%[ds]", en):
            raise SystemExit(f"th.txt: two holes with nothing between them: {en!r}")
        if len(HOLE.findall(en)) > 4:
            raise SystemExit(f"th.txt: more than four holes: {en!r}")
        seen.add(en)
        out.append((en, th.replace("|", "\u200b")))
    return out


def c_str(s: str) -> str:
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def header(pairs) -> str:
    whole = sorted((p for p in pairs if not HOLE.search(p[0])), key=lambda p: p[0].encode())
    holes = [p for p in pairs if HOLE.search(p[0])]
    row = lambda p: f"    {{ {c_str(p[0])}, {c_str(p[1])} }},\n"
    return ("/* Made by lang/gen_lang.py from lang/th.txt: change that file, not this one.\n"
            " * SPDX-License-Identifier: AGPL-3.0-or-later */\n"
            "typedef struct { const char *en, *th; } lang_pair;\n"
            "/* whole texts, in strcmp order */\n"
            "static const lang_pair LANG_TH[] = {\n" + "".join(row(p) for p in whole) + "};\n"
            "/* texts with %d (a number) and %s (any text) */\n"
            "static const lang_pair LANG_TH_HOLES[] = {\n" + "".join(row(p) for p in holes) + "};\n")


def main():
    want = header(entries((HERE / "th.txt").read_text(encoding="utf-8")))
    if "--check" in sys.argv:
        if not OUT.exists() or OUT.read_text(encoding="utf-8") != want:
            raise SystemExit("lang_th.h is not what th.txt gives: run gen_lang.py")
        return
    OUT.write_bytes(want.encode("utf-8"))
    print(f"{OUT.name}: {want.count(' },')} entries")


if __name__ == "__main__":
    main()
