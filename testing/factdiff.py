#!/usr/bin/env python3
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   factdiff — the facts an edited page does not state any more
# ---------------------------------
#
#     factdiff.py [--base REF | --old PATH] [--section ID] [--corpus DIR]... PAGE
#     factdiff.py --sections [--base REF | --old PATH] PAGE
#
# Run from the repository root. PAGE is a page of either book or a port's
# kfs.md, as it stands in the working tree; a page that is gone is read as
# empty. The old text is `git show REF:PAGE` (REF is HEAD without --base), or
# --old: a file, or a directory holding a copy of the tree, in which PAGE is
# looked up. --section narrows the OLD text to one heading, named by its
# #fragment, and its subsections, and the new text is still the whole page, so
# a fact moved to another section of it is not reported. --sections lists the
# old page's fragments with their words, which is where a long page starts.
#
# WHAT IS COMPARED: commands (the lines of a code block and the command spans),
# options, paths, keys and variables, numbers with a unit, heading ids, link
# targets, and every sentence that warns or limits (never, must, cannot,
# refuses, only if, unless, erases, lost). One line per loss:
#
#   GONE       no page has it
#   ELSEWHERE  this page lacks it and the pages named still have it
#   REVIEW     a warning with no sentence sharing half its longer words
#
# The pages searched for ELSEWHERE are docs/, every kfs.md and --corpus DIR.
# An id stays when the new text has the heading or an <a id="…">.
#
# A REVIEW AID, NOT A GATE: dropping text is the job of a rewrite, so the exit
# status is 0 whatever is lost and 2 when the old text cannot be read. It finds
# tokens, not meaning: a limit reworded into its opposite passes, so a second
# reader compares the two texts as well.

import argparse
import glob
import os
import re
import subprocess
import sys

KINDS = ("cmd", "opt", "path", "key", "num", "id", "link")
FENCE = re.compile(r"^\s*(```|~~~)")
HEAD = re.compile(r"^(#{1,6})\s+(.*?)\s*$")
CMD = re.compile(r"^(sudo |doas |kdos\b|kpkg|ksvc|service |make |testing/|script/|ports/|python3 |bash |sh |su |"
                 r"kinstall|podman |docker |git |rc-|swap|rfkill|bluetoothctl|nmcli |dmesg|ls |cat |tail |mount |"
                 r"umount |chroot |cryptsetup |rm |cp |tar |dd )")
UNIT = (r"(?:[KMGT]i?B|[KMGT]bit/s|bytes?|%|(?:milli)?seconds?|minutes?|hours?|days?|weeks?|months?|years?|MHz|GHz|Hz|ms|"
        r"px|pixels?|columns?|rows?|lines?|boots?|attempts?|megapixels?|words?|ports?|files?|characters?|times)")
NUM = re.compile(r"(?<![\w.,])(\d[\d,.]*\d|\d)\s*" + UNIT + r"(?!\w)")
WARN = re.compile(r"\b(never|must not|must|do not|does not|cannot|can't|refuses?|refused|only when|only if|only after|"
                  r"unless|erases?|erased|overwrites?|lost|loses|unbootable|warning|before you|no way back)\b", re.I)
PATH = re.compile(r"(?<![\w.$/])((?:~|\$[A-Z_]+)?/[\w.$<>*{}~+-]+(?:/[\w.$<>*{}~+-]*)*"
                  r"|(?:fs|src|script|ports|testing|docs|build)/[\w./+-]+)")
OPT = re.compile(r"(?<![\w-])(--?[A-Za-z][\w-]*)")
# -DNAME and NAME are one fact, so the D of a define is not part of the key.
KEY = re.compile(r"(?:(?<![\w-])-D|(?<![\w$-]))(\$?[A-Z_][A-Z0-9_]{3,}=?|[a-z][\w.-]+ ?=)(?!\w)")


# A code span ends in its own paragraph, so one stray backquote cannot swap
# code and prose down the rest of a page.
SPAN = re.compile(r"(?<!`)(`+)(?!`)((?:(?!\n[ \t]*\n).)+?)(?<!`)\1(?!`)", re.S)


def anchor(text):
    """A heading's id, as testing/anchorcheck.py and GitHub write it."""
    text = re.sub(r"!?\[([^\]]*)\]\([^)]*\)", r"\1", text)
    text = text.replace("`", "").replace("*", "").strip().lower()
    return re.sub(r"[^\w\- ]", "", text).replace(" ", "-")


def headings(text):
    """(line, level, id) of every heading outside a code block."""
    out, fence, seen = [], False, {}
    for i, line in enumerate(text.split("\n")):
        if FENCE.match(line):
            fence = not fence
        m = None if fence else HEAD.match(line)
        if m:
            a = anchor(m.group(2))
            n = seen.get(a, 0)
            seen[a] = n + 1
            out.append((i, len(m.group(1)), "%s-%d" % (a, n) if n else a))
    return out


def section(text, frag):
    """The heading FRAG and everything under it, or None."""
    heads, lines = headings(text), text.split("\n")
    for n, (i, level, a) in enumerate(heads):
        if a == frag:
            end = next((j for j, lv, _ in heads[n + 1:] if lv <= level), len(lines))
            return "\n".join(lines[i:end])
    return None


def squash(s):
    return re.sub(r"\s+", " ", s).strip()


def split_code(s, out):
    """The options, paths and keys one command or code span names."""
    for m in OPT.finditer(s):
        out["opt"][m.group(1)] = 1
    for m in PATH.finditer(s):
        out["path"][m.group(1).rstrip("/.")] = 1
    for m in KEY.finditer(s):
        out["key"][m.group(1).replace(" ", "")] = 1


def atoms(text):
    """{kind: {fact: 1}} of a text, in reading order."""
    out = {k: {} for k in KINDS + ("warn",)}
    fence, prose = False, []
    for _, _, a in headings(text):
        out["id"][a] = 1
    for m in re.finditer(r'<a id="([^"]+)"', text):
        out["id"][m.group(1)] = 1
    for line in text.split("\n"):
        if FENCE.match(line):
            fence = not fence
        elif fence:
            s = squash(re.sub(r"\s+#\s.*$", "", line))
            if s and not s.startswith("#"):
                out["cmd"][s] = 1
                split_code(s, out)
        elif not HEAD.match(line):
            prose.append(line)
    body = "\n".join(prose)
    for m in SPAN.finditer(body):
        s = squash(m.group(2))
        if CMD.match(s):
            out["cmd"][s] = 1
        split_code(s, out)
    for m in re.finditer(r"\]\(([^)\s]+)\)", body):
        out["link"][m.group(1)] = 1
    # A link's target and a dot inside a code span end no sentence.
    flat = re.sub(r"\]\([^)]*\)", "]", body)
    flat = SPAN.sub(lambda m: m.group(0).replace(".", "\0"), flat)
    # Every row, item and paragraph is its own sentence.
    flat = re.sub(r"\n\s*(?=\n|[-*|]\s|\d+\. )", "\x01", flat)
    flat = re.sub(r"[ \t\n]+", " ", flat)
    for m in NUM.finditer(flat.replace("\x01", " ")):
        out["num"][squash(m.group(0))] = 1
    for s in re.split(r"(?<=[.:;])\s+|\s\|\s|\x01", flat):
        if WARN.search(s) and len(s.split()) > 4:
            out["warn"][squash(s.replace("\0", ".")).strip("|-* ")] = 1
    return out


def has(text, fact):
    """FACT as a whole word of TEXT: 1 GB is not in 11 GB, --no not in
    --no-net. A define's name counts with and without its -D."""
    return re.search(r"(?:(?<![\w-])|(?<=-D))" + re.escape(fact) + r"(?![\w-])", text) is not None


def words_of(s):
    return set(re.findall(r"[a-z]{4,}", s.lower()))


def old_text(a, page):
    if a.old:
        path = os.path.join(a.old, page) if os.path.isdir(a.old) else a.old
        try:
            with open(path, encoding="utf-8", errors="replace") as f:
                return f.read()
        except OSError:
            return None
    r = subprocess.run(["git", "show", "%s:%s" % (a.base, page)], capture_output=True)
    return r.stdout.decode("utf-8", "replace") if r.returncode == 0 else None


def corpus_of(extra, page):
    paths = set(glob.glob("ports/core/*/*/kfs.md")) | set(glob.glob("src/*/*/kfs.md"))
    for top in ["docs"] + extra:
        for dp, _, fn in os.walk(top):
            paths |= {os.path.join(dp, f) for f in fn if f.endswith(".md")}
    out = {}
    for p in sorted(paths):
        if os.path.realpath(p) != os.path.realpath(page):
            with open(p, encoding="utf-8", errors="replace") as f:
                out[p] = squash(f.read())
    return out


def main():
    ap = argparse.ArgumentParser(description="list the facts an edited page lost")
    ap.add_argument("--base", default="HEAD", metavar="REF")
    ap.add_argument("--old", metavar="PATH", help="the old text: a file, or a copy of the tree")
    ap.add_argument("--section", metavar="ID")
    ap.add_argument("--sections", action="store_true", help="list the old page's sections")
    ap.add_argument("--corpus", action="append", default=[], metavar="DIR")
    ap.add_argument("page")
    a = ap.parse_args()
    page = os.path.normpath(a.page)
    text = old_text(a, page)
    if text is None:
        print("factdiff: no old text for %s at %s" % (page, a.old or a.base), file=sys.stderr)
        return 2
    if a.sections:
        for i, level, frag in headings(text):
            print("%7d  %s#%s" % (len(section(text, frag).split()), "  " * (level - 1), frag))
        return 0
    if a.section:
        text = section(text, a.section.lstrip("#"))
        if text is None:
            print("factdiff: %s had no section #%s" % (page, a.section.lstrip("#")), file=sys.stderr)
            return 2
    new = ""
    if os.path.isfile(page):
        with open(page, encoding="utf-8", errors="replace") as f:
            new = f.read()
    before, after, flat = atoms(text), atoms(new), squash(new)
    lost = [(k, x) for k in KINDS for x in before[k]
            if x not in after[k] and (k in ("id", "link") or not has(flat, x))]
    others = corpus_of(a.corpus, page) if lost else {}
    gone = elsewhere = 0
    for k, x in lost:
        at = [] if k == "id" else [p for p, t in others.items() if x in t and has(t, x)]
        if at:
            elsewhere += 1
            print("ELSEWHERE %-5s %s  (%s%s)" % (k, x, ", ".join(at[:2]),
                                                 ", and %d more" % (len(at) - 2) if len(at) > 2 else ""))
        else:
            gone += 1
            print("GONE      %-5s %s" % (k, x))
    kept = [words_of(s) for s in re.split(r"(?<=[.:;])\s+|\s\|\s", flat)]
    review = 0
    for s in before["warn"]:
        w = words_of(s)
        if w and max((len(w & b) / len(w) for b in kept), default=0) < .5:
            review += 1
            print("REVIEW    warn  %s" % s)
    print("factdiff: %s: %d gone, %d elsewhere, %d to review; %d words, %d now"
          % (page + ("#" + a.section.lstrip("#") if a.section else ""), gone, elsewhere, review,
             len(text.split()), len(new.split())))
    return 0


if __name__ == "__main__":
    sys.exit(main())
