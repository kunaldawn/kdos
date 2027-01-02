#!/usr/bin/env python3
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   vendor.py — Alpine's security database and the kernel's own CVE records,
#   pruned into one table
#
# HOST-ONLY, run by hand with network. Nothing on the target and nothing in the
# build ever runs this; what ships is `secdb.txt` beside it, which is committed.
# Host-side vendoring with a committed artefact, because the prune is a KDOS
# decision and the artefact is diffable.
#
# WHY ALPINE. It is the closest distro to KDOS that publishes a machine-readable
# security database: musl, the same upstream tarballs, comparable pins. OSV's
# `Alpine/all.zip` carries the same facts in a heavier form, and NVD is retired
# feeds plus an API — neither answers a question this 354 KB file cannot.
#
# WHAT IT IS NOT. secdb is keyed to ALPINE package names and Alpine's own
# versioning, so a match is a strong hint and never a proof: a port whose name
# differs needs `secdb = <alpine-name>` in its recipe, and a CVE fixed upstream
# in a version Alpine never shipped is invisible here. There is no reliable
# mapping from a source tarball name to CVEs — cve-bin-tool's CPE lookups need a
# human to assert `zlib -> cpe:2.3:a:zlib:zlib` — so this tool reports what
# Alpine recorded and says so.
#
# THE KERNEL IS THE EXCEPTION. Alpine does not track the kernel's fixes, so its
# rows for it would make every recent version read as clean. The Linux project
# assigns the kernel's CVEs itself and publishes, per CVE, which version of each
# branch introduced it and which fixed it (KERNEL_REPO, one .dyad file each).
# kernel_rows() takes from that the CVEs still open in some release of the
# series the linux recipe pins, and no other series: a `# series linux X.Y`
# line in the table says which one that is, and `kdos cve` reports a kernel of
# any other as unknown. A bump to a new series therefore needs a run of this.
#
#   usage: vendor.py [branch ...]      (default: DEFAULT_BRANCHES, v3.19 to v3.25)
#          vendor.py --corrections     (re-apply corrections.txt to secdb.txt,
#                                       offline, keeping its generation date)
#          vendor.py --kernel DIR X.Y  (print the rows for one kernel series
#                                       from a checkout of KERNEL_REPO, offline)
#
# KDOS_KERNEL_VULNS names such a checkout for a full run, which otherwise clones
# one (over 600 MB) into $TMPDIR and deletes it.
#
# corrections.txt beside this script names rows Alpine recorded under a
# version upstream never released (aerc's `1.21.0` for 0.21.0): such a row is
# above every real version, so it flags every pin for good. Each is rewritten
# to the right version, or dropped, as the table is written. A correction
# that matches no row is reported, because Alpine has fixed the row or
# renamed it and the line should go.
#
# The output is one line per (package, fixed version):
#
#   <alpine-package> <fixed-version> <CVE>[,<CVE>...]
#
# and `kdos cve` reads it with no JSON parser at all.

import glob
import json
import os
import re
import subprocess
import sys
import tempfile
import urllib.request
from datetime import datetime, timezone

BASE = "https://secdb.alpinelinux.org"
DEFAULT_BRANCHES = ["v3.19", "v3.20", "v3.21", "v3.22", "v3.23", "v3.24", "v3.25"]
REPOS = ("main", "community")


KERNEL_REPO = "https://git.kernel.org/pub/scm/linux/security/vulns.git"

# The licence of the CVE records asks that every copy carry it.
CVE_LICENCE = """\
# The linux rows: CVE records of the Linux kernel CNA, %s
# CVE Usage: MITRE hereby grants you a perpetual, worldwide, non-exclusive,
# no-charge, royalty-free, irrevocable copyright license to reproduce, prepare
# derivative works of, publicly display, publicly perform, sublicense, and
# distribute Common Vulnerabilities and Exposures (CVE(R)). Any copy you make for
# such purposes is authorized provided that you reproduce MITRE's copyright
# designation and this license in any such copy.
# Copyright (C) 1999-2026, The MITRE Corporation. CVE is a registered trademark
# of The MITRE Corporation.
# ALL DOCUMENTS AND THE INFORMATION CONTAINED THEREIN PROVIDED BY MITRE ARE
# PROVIDED ON AN "AS IS" BASIS AND THE CONTRIBUTOR, THE ORGANIZATION HE/SHE
# REPRESENTS OR IS SPONSORED BY (IF ANY), THE MITRE CORPORATION, ITS BOARD OF
# TRUSTEES, OFFICERS, AGENTS, AND EMPLOYEES, DISCLAIM ALL WARRANTIES, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO ANY WARRANTY THAT THE USE OF THE
# INFORMATION THEREIN WILL NOT INFRINGE ANY RIGHTS OR ANY IMPLIED WARRANTIES OF
# MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
""" % KERNEL_REPO


HERE = os.path.dirname(os.path.abspath(__file__))


def load_corrections():
    fixes = {}
    with open(os.path.join(HERE, "corrections.txt")) as f:
        for line in f:
            line = line.split("#", 1)[0].split()
            if len(line) == 3:
                fixes[(line[0], line[1])] = None if line[2] == "drop" else line[2]
    return fixes


def apply_corrections(rows):
    """rows: [(name, version, cves)] -> the same, corrected, re-merged."""
    fixes = load_corrections()
    used = set()
    merged = {}
    for name, version, cves in rows:
        key = (name, version)
        if key in fixes:
            used.add(key)
            if fixes[key] is None:
                continue
            version = fixes[key]
        merged.setdefault(name, {}).setdefault(version, set()).update(cves)
    for name, version in sorted(set(fixes) - used):
        print(f"  corrections.txt: no row '{name} {version}' — remove the line",
              file=sys.stderr)
    return merged


def kernel_series():
    """The X.Y series the linux recipe pins."""
    root = os.path.join(HERE, "..", "..", "..", "..")
    for path in glob.glob(os.path.join(root, "ports/core/*/linux/kpkgbuild")):
        with open(path) as f:
            m = re.search(r"^version\s*=\s*(\d+\.\d+)", f.read(), re.M)
        if m:
            return m[1]
    return None


def kernel_version(v):
    """`7.3.10` -> (7, 3, 10), `7.4` and `7.4-rc2` -> (7, 4, 0), `0` -> (0, 0, 0)."""
    m = re.fullmatch(r"(\d+)(?:\.(\d+))?(?:\.(\d+))?(?:\.\d+)?(?:-rc\d+)?", v)
    return tuple(int(x or 0) for x in m.groups()) if m else None


def mainline_release(v):
    """Whether `v` names one of Linus's releases, and not a stable branch's:
    X.Y, its candidates, 2.6.N, or the 0 that stands for "always there"."""
    return bool(re.fullmatch(r"(?:0|2\.6\.\d+|\d+\.\d+)(?:-rc\d+)?", v))


def other_arch_only(record):
    """Whether every file a CVE names belongs to an architecture KDOS lacks."""
    try:
        with open(record) as f:
            affected = json.load(f)["containers"]["cna"]["affected"]
    except (OSError, ValueError, KeyError):
        return False
    files = [p for a in affected for p in a.get("programFiles", [])]
    return bool(files) and all(
        p.startswith("arch/") and not p.startswith("arch/x86/") for p in files)


def kernel_rows(repo, series):
    """{fixed version: {CVE}} for the CVEs some release of `series` is open to.

    Each .dyad line is `introduced:commit:fixed:commit`, one per branch, with
    fixed 0 on a branch no fix reached. A CVE fixed in X.Y itself or before was
    never open in the series. One fixed on the series' own branch gets that
    version, the last of them when the branch has several pairs. One the branch
    has no fix for gets the next release that has it.
    """
    branch = kernel_version(series)[:2]
    base = branch + (0,)
    rows = {}
    files = glob.glob(os.path.join(repo, "cve/published/*/*.dyad"))
    if not files:
        raise ValueError(f"{repo} holds no cve/published/*/*.dyad")
    for path in files:
        on_branch, later, is_open = [], [], False
        with open(path) as f:
            for line in f:
                pair = line.strip().split(":")
                if line.startswith("#") or len(pair) != 4:
                    continue
                intro, fixed = kernel_version(pair[0]), kernel_version(pair[2])
                if intro is None or fixed is None:
                    raise ValueError(f"{path}: cannot read '{line.strip()}'")
                unfixed = fixed == (0, 0, 0)
                if not unfixed and fixed > base:
                    (on_branch if fixed[:2] == branch else later).append(fixed)
                # An older branch's own point release says nothing of this one.
                if intro[:2] == branch or (intro <= base and mainline_release(pair[0])):
                    is_open |= unfixed or fixed > base
        if not is_open:
            continue
        cve = os.path.basename(path)[:-len(".dyad")]
        if not on_branch and not later:
            print(f"  {cve}: open in {series} with no fix anywhere — not in the table",
                  file=sys.stderr)
            continue
        if other_arch_only(path[:-len(".dyad")] + ".json"):
            continue
        v = max(on_branch) if on_branch else min(later)
        name = f"{v[0]}.{v[1]}" + (f".{v[2]}" if v[2] else "")
        rows.setdefault(name, set()).add(cve)
    return rows


def fetch_kernel_rows(series):
    repo = os.environ.get("KDOS_KERNEL_VULNS")
    if repo:
        return kernel_rows(repo, series)
    with tempfile.TemporaryDirectory() as tmp:
        repo = os.path.join(tmp, "vulns")
        subprocess.run(["git", "clone", "-q", "--depth", "1", KERNEL_REPO, repo],
                       check=True)
        return kernel_rows(repo, series)


def write(merged, stamp, sources, series):
    lines = []
    for name in sorted(merged):
        for version in sorted(merged[name]):
            cves = ",".join(sorted(merged[name][version]))
            lines.append(f"{name} {version} {cves}")
    header = (
        "# KDOS security database — GENERATED by vendor.py; do not edit.\n"
        f"# generated {stamp} from Alpine secdb: {sources}\n"
        "# source https://secdb.alpinelinux.org/ (CC-BY-SA-4.0), with corrections.txt applied\n"
        + CVE_LICENCE +
        f"# series linux {series}\n"
        "# <alpine-package> <version-that-fixed-it> <CVE>[,<CVE>...]\n"
    )
    out = header + "\n".join(lines) + "\n"
    with open(os.path.join(HERE, "secdb.txt"), "w") as f:
        f.write(out)
    print(f"secdb.txt: {len(merged)} packages, {len(lines)} rows, {len(out)} bytes")


def recorrect():
    # Line by line, so every row no correction names stays byte for byte: an
    # identifier list is joined with ',' and some identifiers contain one.
    fixes = load_corrections()
    applied = {(n, v): (n, old) for (n, old), v in fixes.items() if v}
    used = set()
    head, rows = [], []
    with open(os.path.join(HERE, "secdb.txt")) as f:
        for line in f:
            if line.startswith("#"):
                head.append(line.replace(
                    "(CC-BY-SA-4.0)\n", "(CC-BY-SA-4.0), with corrections.txt applied\n"))
                continue
            name, version, cves = line.rstrip("\n").split(" ", 2)
            if (name, version) in fixes:
                used.add((name, version))
                if fixes[(name, version)] is None:
                    continue
                version = fixes[(name, version)]
            elif (name, version) in applied:
                used.add(applied[(name, version)])
            rows.append((name, version, cves))
    if not any(h.startswith("# generated ") for h in head):
        print("secdb.txt has no '# generated' line — refusing", file=sys.stderr)
        return 1
    for name, version in sorted(set(fixes) - used):
        print(f"  corrections.txt: no row '{name} {version}' — remove the line",
              file=sys.stderr)
    rows.sort(key=lambda r: (r[0], r[1]))
    out = "".join(head) + "".join(f"{n} {v} {c}\n" for n, v, c in rows)
    with open(os.path.join(HERE, "secdb.txt"), "w") as f:
        f.write(out)
    print(f"secdb.txt: {len(rows)} rows, {len(out)} bytes")
    return 0


def fetch(url):
    with urllib.request.urlopen(url, timeout=60) as r:
        return r.read()


def main(argv):
    if argv[1:] == ["--corrections"]:
        return recorrect()
    if argv[1:2] == ["--kernel"]:
        if len(argv) != 4:
            print("usage: vendor.py --kernel DIR X.Y", file=sys.stderr)
            return 2
        rows = kernel_rows(argv[2], argv[3])
        print(f"# series linux {argv[3]}")
        for version in sorted(rows, key=kernel_version):
            print(f"linux {version} {','.join(sorted(rows[version]))}")
        return 0
    branches = argv[1:] or DEFAULT_BRANCHES
    merged = {}
    got = []

    for branch in branches:
        for repo in REPOS:
            url = f"{BASE}/{branch}/{repo}.json"
            try:
                data = json.loads(fetch(url))
            except Exception as e:               # noqa: BLE001 — report and go on
                print(f"  {branch}/{repo}: {e}", file=sys.stderr)
                continue
            got.append(f"{branch}/{repo}")
            for entry in data.get("packages", []):
                pkg = entry.get("pkg") or {}
                name = pkg.get("name")
                if not name:
                    continue
                fixes = merged.setdefault(name, {})
                for version, cves in (pkg.get("secfixes") or {}).items():
                    fixes.setdefault(version, set()).update(cves)

    if not merged:
        print("nothing fetched — refusing to overwrite secdb.txt", file=sys.stderr)
        return 1

    series = kernel_series()
    if not series:
        print("no linux recipe names a version — refusing to overwrite secdb.txt",
              file=sys.stderr)
        return 1
    try:
        merged["linux"] = fetch_kernel_rows(series)
    except (OSError, ValueError, subprocess.CalledProcessError) as e:
        print(f"kernel CVE records: {e} — refusing to overwrite secdb.txt",
              file=sys.stderr)
        return 1

    # Every branch is merged rather than kept separate: a CVE fixed in v3.19 is
    # still a CVE, and a KDOS pin older than that fix is still exposed. The union
    # is what makes an old pin visible at all.
    rows = [(name, version, cves)
            for name in merged for version, cves in merged[name].items()]
    stamp = datetime.now(timezone.utc).strftime("%Y-%m-%d")
    write(apply_corrections(rows), stamp,
          " ".join(got) + ", and the kernel's CVE records", series)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
