#!/usr/bin/env python3
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   bookbudget — the most words a page or a port's note may have
# ---------------------------------
#
#     bookbudget.py [PAGE]...   the pages of docs/kdos and docs/kfs, or those
#     bookbudget.py --lower     lower the limits to what is written
#     bookbudget.py --todo      the pages above their goal, longest way first
#
# Run from the repository root. testing/docscheck.sh runs the first form, and
# testing/kfscheck.py's `sidecars` check imports this file for the notes.
#
# testing/bookbudget.tsv holds one line per page, `path<TAB>limit<TAB>goal`.
# A page above its limit, a page with no line and a line with no page fail.
# The limit is a ratchet: --lower brings it down to the page's size, and never
# below the goal. Raising one is an edit of the table in the same change, so a
# reviewer sees it. --lower never raises a limit and never adds a line.
#
# A port's kfs.md needs no line. Its limit is 100 words, 250 where the port
# meets a criterion of script/book/kfsgen.py's assign_tiers, and 600 under
# src/. A kfs.md longer than that has a line, whose goal is the limit it is to
# come down to; --lower drops the line once the port's own limit holds.
#
# Generated text is not counted: a chapter footer, the contents booknav.py
# writes, and the tables of the ports catalogue, which has a row per port.

import glob
import os
import sys

TABLE = "testing/bookbudget.tsv"
CATALOGUE = "docs/kdos/06-reference/ports-catalogue.md"


def words(path, rel):
    """The words of PATH a limit counts."""
    with open(path, encoding="utf-8", errors="replace") as f:
        text = f.read()
    if rel.startswith("docs/"):
        text = text.split("<!-- book-nav -->")[0]
        a, b = text.find("<!-- book-contents -->"), text.find("<!-- /book-contents -->")
        if 0 <= a < b:
            text = text[:a] + text[b:]
        if rel == CATALOGUE:
            text = "\n".join(x for x in text.split("\n") if not x.startswith("|"))
    return len(text.split())


def read(root="."):
    """({path: (limit, goal)}, [problem]) of the table; no table is empty."""
    out, bad = {}, []
    path = os.path.join(root, TABLE)
    if not os.path.isfile(path):
        return out, bad
    with open(path, encoding="utf-8") as f:
        for n, line in enumerate(f, 1):
            if line.startswith("#") or not line.strip():
                continue
            part = line.rstrip("\n").split("\t")
            if len(part) != 3 or not part[1].isdigit() or not part[2].isdigit():
                bad.append("%s:%d: not path<TAB>limit<TAB>goal" % (TABLE, n))
            elif part[0] in out:
                bad.append("%s:%d: %s has a line already" % (TABLE, n, part[0]))
            else:
                out[part[0]] = (int(part[1]), int(part[2]))
                if not os.path.isfile(os.path.join(root, part[0])):
                    bad.append("%s:%d: %s does not exist; drop its line" % (TABLE, n, part[0]))
    return out, bad


def note_limit(p):
    """The limit of a port's kfs.md with no line in the table."""
    return 600 if p.area is not None else 250 if p.reasons else 100


def pages():
    return sorted(p for p in glob.glob("docs/k[df]*/**/*.md", recursive=True)
                  if p.split("/")[1] in ("kdos", "kfs") and not p.startswith("docs/kfs/data/"))


def lower(table):
    """Rewrite the table in place, its comments and order kept."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import kfscheck
    kg = kfscheck.load_kfsgen(os.getcwd())
    ports = kg.read_ports(os.getcwd())
    kg.assign_tiers(ports, kg.Data("docs/kfs/data"))
    own = {p.rel + "/kfs.md": note_limit(p) for p in ports.values()}
    out, moved = [], 0
    with open(TABLE, encoding="utf-8") as f:
        for line in f:
            path = line.split("\t")[0]
            if path in table and os.path.isfile(path):
                limit, goal = table[path]
                new = min(limit, max(goal, words(path, path)))
                moved += new != limit
                if path in own and new <= own[path]:
                    continue
                line = "%s\t%d\t%d\n" % (path, new, goal)
            elif path in table:
                continue
            out.append(line)
    with open(TABLE, "w", encoding="utf-8") as f:
        f.writelines(out)
    print("bookbudget: %d limits lowered" % moved)
    return 0


def main(argv):
    table, bad = read()
    if argv == ["--lower"]:
        return lower(table)
    if argv == ["--todo"]:
        over = [(words(p, p) - goal, p, goal) for p, (_, goal) in table.items() if os.path.isfile(p)]
        for d, p, goal in sorted(over, reverse=True):
            if d > 0:
                print("%7d words above its goal of %6d  %s" % (d, goal, p))
        return 0
    if not argv:
        argv = pages()
    else:
        argv, bad = [os.path.normpath(p) for p in argv], []
    for p in argv:
        if not p.startswith(("docs/kdos/", "docs/kfs/")) or not os.path.isfile(p):
            continue
        n = words(p, p)
        if p not in table:
            bad.append("%s: no line in %s; it has %d words" % (p, TABLE, n))
        elif n > table[p][0]:
            bad.append("%s: %d words, and its limit is %d: shorten it, or raise the limit in %s"
                       % (p, n, table[p][0], TABLE))
    for b in bad:
        print("BUDGET    " + b)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
