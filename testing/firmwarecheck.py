#!/usr/bin/env python3
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   firmwarecheck — the network drivers of a root, against its firmware
# ---------------------------------
#
#   python3 testing/firmwarecheck.py [--root /] [--allow FILE] [--list]
#   python3 testing/firmwarecheck.py --self-test
#
# Every firmware file a network, Bluetooth or WWAN module of ROOT may request
# is on ROOT when a firmware-* port ships it. A live session whose only link
# is a card without its firmware has no network to fetch it with, so nothing
# on that machine can repair the omission.
#
# What a module may request is its `firmware:` list (modinfo -F firmware),
# with the `request` lines of the allow file for the drivers that declare
# none. The modules are those under kernel/drivers/net, kernel/drivers/
# bluetooth, kernel/net and updates/ of each ROOT/lib/modules/<release>.
# Which port ships a file is ROOT/usr/share/kdos/firmware-map's word, the
# list `kdos firmware sync` reads. A name with a wildcard stands for every
# path of the map it matches. A file is on ROOT as itself, .zst or .xz,
# under lib/firmware or lib/firmware/updates, the kernel's own search.
#
#   FAIL missing   the map names a port for the file, the file is not on ROOT
#                  and no `absent` line of the allow file covers it: the port
#                  is off the medium (ports/base) or its rule moved the file
#                  to one that is (fw_vendor in the firmware ports' build.sh).
#   FAIL no map    ROOT has modules and no firmware-map, or no module of ROOT
#                  names a firmware file: nothing could be compared, which is
#                  a broken root or a modinfo that does not run, never a pass.
#   report         a file no port ships and no `unshipped` line covers: a
#                  file upstream does not publish, or publishes under another
#                  name. A driver names every firmware version it accepts, so
#                  this stops nothing. An allow line that covers nothing is
#                  reported too.
#
# The allow file, testing/firmware.allow, holds one line per exception:
#
#   absent <glob> <reason>       a shipped file the medium does without
#   unshipped <glob> <reason>    a file linux-firmware does not hold
#   request <module> <path>      a file a module requests and does not declare
#
# Exit status 1 on a FAIL line. 70_image's 087_gates.sh runs it on the image
# stage; testing/preflight.sh runs --self-test, which plants each fault in a
# fixture root, fails unless each is reported, and parses the allow file.

import argparse
import fnmatch
import os
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
NETWORK = ("kernel/drivers/net/", "kernel/drivers/bluetooth/", "kernel/net/",
           "updates/")
SUFFIXES = (".ko", ".ko.zst", ".ko.xz", ".ko.gz")


def modules(root):
    """(module name, path) of every network module of every release."""
    base = os.path.join(root, "lib/modules")
    found = []
    for release in sorted(os.listdir(base)) if os.path.isdir(base) else []:
        top = os.path.join(base, release)
        for d, _, files in os.walk(top):
            rel = os.path.relpath(d, top) + "/"
            if not rel.startswith(NETWORK):
                continue
            for f in sorted(files):
                if f.endswith(SUFFIXES):
                    name = f[:f.index(".ko")].replace("-", "_")
                    found.append((name, os.path.join(d, f)))
    return found


def declared(path):
    p = subprocess.run(["modinfo", "-F", "firmware", path],
                       capture_output=True, text=True)
    if p.returncode != 0:
        raise RuntimeError(f"modinfo failed on {path}: {p.stderr.strip()}")
    return [l for l in p.stdout.split("\n") if l]


def read_map(path):
    m = {}
    with open(path, encoding="utf-8") as f:
        for line in f:
            port, _, name = line.rstrip("\n").partition(" ")
            if name and not port.startswith("#"):
                m[name] = port
    return m


def read_allow(path):
    absent, unshipped, request = [], [], []
    with open(path, encoding="utf-8") as f:
        for n, line in enumerate(f, 1):
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            w = line.split(None, 2)
            if w[0] in ("absent", "unshipped") and len(w) == 3:
                (absent if w[0] == "absent" else unshipped).append(w[1])
            elif w[0] == "request" and len(w) == 3:
                request.append((w[1], w[2]))
            else:
                raise ValueError(f"{path}:{n}: not `absent <glob> <reason>`, "
                                 "`unshipped <glob> <reason>` or "
                                 "`request <module> <path>`")
    return absent, unshipped, request


def present(root, name):
    return any(os.path.exists(os.path.join(root, d, name + s))
               for d in ("lib/firmware/updates", "lib/firmware")
               for s in ("", ".zst", ".xz"))


def check(root, allow, listing=False):
    absent, unshipped, request = read_allow(allow)
    mods = modules(root)
    with ThreadPoolExecutor(os.cpu_count() or 1) as pool:
        lists = list(pool.map(declared, (p for _, p in mods)))
    asked = {}
    for (mod, _), names in zip(mods, lists):
        for n in names:
            asked.setdefault(n, set()).add(mod)
    if not asked:
        return [f"no module under {root} names a firmware file"], [], 0
    have = {m for m, _ in mods}
    for mod, name in request:
        if mod in have:
            asked.setdefault(name, set()).add(mod)
    mapfile = os.path.join(root, "usr/share/kdos/firmware-map")
    if not os.path.exists(mapfile):
        return [f"no {mapfile}: which port ships a file is unknown"], [], 0
    fmap = read_map(mapfile)

    fails, notes, used, ok = [], [], set(), 0
    for name in sorted(asked):
        by = ", ".join(sorted(asked[name]))
        if any(c in name for c in "*?["):
            paths = [p for p in fmap if fnmatch.fnmatchcase(p, name)]
        else:
            paths = [name] if name in fmap else []
        if not paths:
            if present(root, name):
                ok += 1
                continue
            hit = [g for g in unshipped if fnmatch.fnmatchcase(name, g)]
            used.update(("unshipped", g) for g in hit)
            if not hit:
                notes.append(f"no port ships {name} ({by})")
            continue
        for p in sorted(paths):
            if present(root, p):
                ok += 1
                if listing:
                    print(f"{fmap[p]} {p} ({by})")
                continue
            hit = [g for g in absent if fnmatch.fnmatchcase(p, g)]
            used.update(("absent", g) for g in hit)
            if not hit:
                fails.append(f"missing {p}: {by} requests it, {fmap[p]} "
                             "ships it, the root does not hold it")
    for kind, globs in (("absent", absent), ("unshipped", unshipped)):
        for g in globs:
            if (kind, g) not in used:
                notes.append(f"the allow line `{kind} {g}` covers nothing")
    for mod, name in request:
        if mod not in have:
            notes.append(f"the allow line `request {mod} {name}` names no module")
    return sorted(set(fails)), notes, ok


def self_test():
    bad = 0

    def expect(what, cond, got):
        nonlocal bad
        if not cond:
            bad += 1
            print(f"  FAIL  self-test: {what}; got {got}")

    with tempfile.TemporaryDirectory() as t:
        root = os.path.join(t, "root")
        bindir = os.path.join(t, "bin")

        def put(rel, text=""):
            p = os.path.join(root, rel)
            os.makedirs(os.path.dirname(p), exist_ok=True)
            with open(p, "w", encoding="utf-8") as f:
                f.write(text)
            return p

        # The stand-in reads the list out of the fixture module itself.
        os.makedirs(bindir)
        with open(os.path.join(bindir, "modinfo"), "w", encoding="utf-8") as f:
            f.write('#!/bin/sh\nexec cat "$3"\n')
        os.chmod(os.path.join(bindir, "modinfo"), 0o755)
        path = os.environ.get("PATH", "")
        os.environ["PATH"] = bindir + os.pathsep + path

        k = "lib/modules/9.9.9/kernel/"
        put(k + "drivers/net/wireless/wifi-a.ko.zst", "a/one.bin\na/two.bin\n")
        put(k + "drivers/bluetooth/bt_b.ko", "b/*.hcd\nb/new-99.bin\n")
        put(k + "drivers/net/phy/quiet.ko.zst", "")
        put(k + "drivers/net/server.ko.zst", "srv/big.bin\n")
        put(k + "drivers/gpu/drm/gpu.ko.zst", "gpu/x.bin\n")
        put("usr/share/kdos/firmware-map",
            "firmware-a a/one.bin\nfirmware-a a/two.bin\n"
            "firmware-b b/x 1.hcd\nfirmware-b b/y.hcd\n"
            "firmware-misc srv/big.bin\nfirmware-misc gpu/x.bin\n"
            "firmware-misc q/quiet.bin\n")
        one = put("lib/firmware/a/one.bin.zst")
        put("lib/firmware/updates/a/two.bin")
        put("lib/firmware/b/x 1.hcd.zst")
        y = put("lib/firmware/b/y.hcd.xz")
        q = put("lib/firmware/q/quiet.bin.zst")
        allow = os.path.join(t, "allow")
        with open(allow, "w", encoding="utf-8") as f:
            f.write("# a comment\n\nabsent srv/* a server card\n"
                    "unshipped b/new-* a version not published yet\n"
                    "request quiet q/quiet.bin\n")

        f, n, ok = check(root, allow)
        expect("a complete root passes", (f, n, ok) == ([], [], 5), (f, n, ok))
        for gone, mod in ((one, "wifi_a"), (y, "bt_b"), (q, "quiet")):
            os.rename(gone, gone + ".away")
            f, n, _ = check(root, allow)
            expect(f"{os.path.basename(gone)} removed is one FAIL naming {mod}",
                   len(f) == 1 and mod in f[0], f)
            os.rename(gone + ".away", gone)
        with open(allow, "w", encoding="utf-8") as f:
            f.write("unshipped never/* covers nothing\n")
        f, n, _ = check(root, allow)
        expect("a server file with no absent line fails",
               len(f) == 1 and "srv/big.bin" in f[0], f)
        expect("an unpublished file and a stale line are reported",
               len(n) == 2 and "b/new-99.bin" in n[0] and "never/*" in n[1], n)
        os.remove(os.path.join(root, "usr/share/kdos/firmware-map"))
        f, _, _ = check(root, allow)
        expect("no map fails", len(f) == 1 and "firmware-map" in f[0], f)
        f, _, _ = check(os.path.join(t, "empty"), allow)
        expect("a root with no modules fails", len(f) == 1, f)
        with open(allow, "w", encoding="utf-8") as f:
            f.write("absent srv/big.bin\n")
        try:
            read_allow(allow)
            expect("a line with no reason is refused", False, "accepted")
        except ValueError:
            pass
        os.environ["PATH"] = path
    return bad


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default="/")
    ap.add_argument("--allow", default=os.path.join(HERE, "firmware.allow"))
    ap.add_argument("--list", action="store_true",
                    help="print each file found, with its port and drivers")
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args()
    if a.self_test:
        bad = self_test()
        try:
            read_allow(a.allow)
        except (OSError, ValueError) as e:
            print(f"  FAIL  self-test: {e}")
            bad += 1
        if not bad:
            print("firmwarecheck: self-test: each planted fault reported")
        return 1 if bad else 0
    try:
        fails, notes, ok = check(a.root, a.allow, a.list)
    except (OSError, ValueError, RuntimeError) as e:
        print(f"  FAIL  firmwarecheck: {e}")
        return 1
    for n in notes:
        print(f"  --    {n}")
    for f in fails:
        print(f"  FAIL  {f}")
    print(f"firmwarecheck: {ok} files of the network drivers present, "
          f"{len(fails)} missing")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
