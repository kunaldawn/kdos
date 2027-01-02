#!/usr/bin/env python3
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   testing/kconfigdiff.py — what a new kernel does to the options kdos.config
#   does not name
# ---------------------------------
#
#   python3 testing/kconfigdiff.py [--config FILE] OLD-TREE NEW-TREE
#   python3 testing/kconfigdiff.py --self-test
#
# The linux port's build.sh checks the lines kdos.config has. An option it does
# not have takes the kernel's default, and a release that splits, renames or
# re-defaults one turns a feature off with no error anywhere. This resolves the
# one file (ports/core/boot/linux/kdos.config unless --config names another) in
# both trees and prints what differs, grouped by what a reader has to do:
#
#   off or gone       on in the old kernel, off or absent in the new one.
#                     Symbols upstream folded into other code land here too.
#   new and off       a yes/no option the old kernel lacks, off. A feature that
#                     was part of a driver and now has a switch of its own is
#                     one of these.
#   other value       both have it, and it is neither on then off nor off then on
#   new drivers, off  a new option that can be a module, off
#
# A line kdos.config has and a kernel does not know is ignored here, so one file
# serves both trees; build.sh is what refuses it.
#
# Both trees are unpacked, unbuilt kernel sources (`make mrproper` cleans one),
# and the run needs the chroot's rustc, bindgen, clang and pahole: without one,
# CONFIG_RUST or BTF drops out of both sides and hides what depends on it, so
# the run stops. Nothing is written in either tree.
#
# Exit status 0 when nothing but new drivers differs, 1 when something does and
# wants reading, 2 when a tree could not be resolved.

import argparse
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
CONFIG = os.path.join(HERE, "../ports/core/boot/linux/kdos.config")
# What the compilers and tools of the machine set, and no one chooses.
TOOLCHAIN = re.compile(
    r"(CC|GCC|CLANG|LD|AS|RUSTC|BINDGEN|PAHOLE|RUST_BINDGEN)_.*(VERSION|TEXT)$|CC_HAS_|"
    r"AS_HAS_|LD_CAN_|TOOLS_SUPPORT_|RUSTC_HAS_|GCC\d*_NO_|HAVE_|ARCH_(HAS|WANTS?|SUPPORTS|"
    r"HAVE|USE|ENABLE)_")


def parse(text):
    """{symbol: value}, `n` for a `# CONFIG_X is not set` line."""
    out = {}
    for line in text.splitlines():
        m = re.match(r"CONFIG_(\w+)=(.*)$", line)
        if m:
            out[m[1]] = m[2]
        else:
            m = re.match(r"# CONFIG_(\w+) is not set$", line)
            if m:
                out[m[1]] = "n"
    return out


def tristates(tree):
    """The symbols some Kconfig file of `tree` declares as tristate."""
    found = set()
    for top, _, files in os.walk(tree):
        for name in files:
            if not name.startswith("Kconfig"):
                continue
            with open(os.path.join(top, name), errors="replace") as f:
                symbol = None
                for line in f:
                    m = re.match(r"\s*(?:menu)?config\s+(\w+)\s*$", line)
                    if m:
                        symbol = m[1]
                    elif symbol and re.match(r"\s+(def_)?tristate\b", line):
                        found.add(symbol)
    return found


def compare(old, new, modular):
    """(off, split, changed, drivers): lists of (symbol, old, new)."""
    off, split, changed, drivers = [], [], [], []
    for s in sorted(set(old) | set(new)):
        a, b = old.get(s), new.get(s)
        if a == b or TOOLCHAIN.match(s):
            continue
        if a in ("y", "m") and b in (None, "n"):
            off.append((s, a, b))
        elif a is None and b == "n":
            (drivers if s in modular else split).append((s, a, b))
        elif a is not None and b is not None and a != "n":
            changed.append((s, a, b))
    return off, split, changed, drivers


def resolve(tree, config, out):
    """The .config `tree` makes of `config`, as {symbol: value}."""
    with open(config) as f:
        text = f.read()
    with open(os.path.join(out, ".config"), "w") as f:
        f.write(text)
    run = subprocess.run(["make", "-s", "-C", tree, f"O={out}", "olddefconfig"],
                         stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if run.returncode != 0:
        raise RuntimeError(f"{tree}: olddefconfig failed\n{run.stdout}")
    with open(os.path.join(out, ".config")) as f:
        got = parse(f.read())
    want = parse(text)
    for s in ("RUST", "DEBUG_INFO_BTF"):
        if want.get(s) == "y" and got.get(s) != "y":
            raise RuntimeError(f"{tree}: CONFIG_{s} dropped out — run this where "
                               "rustc, bindgen, clang and pahole are, in the chroot")
    return got


def report(groups):
    titles = ("off or gone", "new and off", "other value", "new drivers, off")
    for title, rows in zip(titles, groups):
        if rows:
            print(f"{title} ({len(rows)}):")
            for s, a, b in rows:
                print(f"  {s}" + ("" if a is None else f"  {a} -> {b or 'gone'}"))
            print()
    return 1 if any(groups[:3]) else 0


def self_test():
    old = parse("CONFIG_FUSE_DAX=y\nCONFIG_BT=m\nCONFIG_PHY=m\nCONFIG_HZ=300\n"
                "CONFIG_CC_HAS_X=y\n# CONFIG_OLD is not set\nCONFIG_WIFI=m\n")
    new = parse("CONFIG_BT=m\n# CONFIG_BT_QCOM is not set\nCONFIG_PHY=y\nCONFIG_HZ=250\n"
                "# CONFIG_NEWNIC is not set\nCONFIG_PICKED=m\n# CONFIG_WIFI is not set\n")
    with tempfile.TemporaryDirectory() as tree:
        with open(os.path.join(tree, "Kconfig.x"), "w") as f:
            f.write('config NEWNIC\n\ttristate "a card"\nconfig BT_QCOM\n\tbool "a part"\n')
        got = compare(old, new, tristates(tree))
    want = ([("FUSE_DAX", "y", None), ("WIFI", "m", "n")], [("BT_QCOM", None, "n")],
            [("HZ", "300", "250"), ("PHY", "m", "y")], [("NEWNIC", None, "n")])
    if got != want:
        print(f"kconfigdiff: self-test: got {got}", file=sys.stderr)
        return 1
    if compare(old, old, set()) != ([], [], [], []):
        print("kconfigdiff: self-test: a file differs from itself", file=sys.stderr)
        return 1
    print("kconfigdiff: every group is told apart")
    return 0


def main():
    ap = argparse.ArgumentParser(description="options a new kernel changes without an error")
    ap.add_argument("--config", default=CONFIG)
    ap.add_argument("--self-test", action="store_true")
    ap.add_argument("trees", nargs="*", metavar="TREE")
    args = ap.parse_args()
    if args.self_test:
        return self_test()
    if len(args.trees) != 2:
        ap.error("name the old tree and the new one")
    sides = []
    try:
        for tree in args.trees:
            with tempfile.TemporaryDirectory() as out:
                sides.append(resolve(os.path.abspath(tree), args.config, out))
    except (OSError, RuntimeError) as e:
        print(f"kconfigdiff: {e}", file=sys.stderr)
        return 2
    return report(compare(sides[0], sides[1], tristates(args.trees[1])))


if __name__ == "__main__":
    sys.exit(main())
