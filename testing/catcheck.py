#!/usr/bin/env python3
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   testing/catcheck.py — every catalogue row, checked against the archive
# ---------------------------------
#
#     catcheck.py [--catalogue FILE] [--rows ID,...] [--no-vendor] [-v]
#     catcheck.py --offline         the file's own structure, no network
#     catcheck.py --self-test       prove each check but vendor fails, on a
#                                   fixture
#
# A catalogue row is built on the user's machine, months after it was
# written, from an archive and from vendors this tree does not control. What
# breaks there breaks one install at a time, in front of a person. This reads
# the same sources the store's build reads and says, for every row, what such
# a build would hit, with no container, no VM and nothing built:
#
#   structure  every row's first word is a kind the catalogue knows, every
#              keyword row names a pack row, every app and data row has a
#              `meta` row standing after it, every chain closes in 16 rows,
#              every group member and `needs` row exists, every app row has
#              a source of packages and no `bin` row beside a `deb` or
#              `repo` one, every `repo` row pins https keys by full
#              fingerprint, and no data row has more `graft` or `boxgraft`
#              rows than a pack's metadata keeps (kpack.h, KPK_GRAFT_MAX,
#              read from there);
#   chain      the row's packages, layer by layer up its chain, resolve at
#              the catalogue's `snapshot` the way `apt-get install
#              --no-install-recommends` does: each name and every Depends and
#              Pre-Depends alternative has a candidate whose version fits,
#              i386 where a row names `:i386`, the `release` suite as `-t`
#              for the row that names it and every row above it, a `repo`
#              row's packages from the vendor's own index, a `deb` row's
#              control file read out of the vendor's .deb; a Multi-Arch:
#              same package picked at two versions is reported, as dpkg
#              refuses it, and so is a Conflicts or Breaks a package the
#              layer installs declares and apt would leave standing;
#   recommends a row that names a package NEEDED lists names, or pulls,
#              each package it lists: what the program only recommends, or
#              runs without declaring, and cannot work without, which a
#              store build does not install;
#   ships      every `cmd` names a file under a bin directory of a package in
#              the row's closure, every `args` program likewise, every
#              `graft` and `boxgraft` source is a file or a directory the
#              data row's packages ship, and an app row with neither `cmd`
#              nor `entry` rows ships a desktop entry in a package its own
#              layer adds, or names in its own list a package whose entry
#              the launcher generator writes (launchers.c's ENTRIES, read
#              from there);
#   vendor     every `deb github` release redirect and its asset, every `deb
#              url` and `bin` download, every `repo` key holding its pinned
#              fingerprints and its InRelease signed by one of them, every
#              `sig` key, every `entry` icon URL and every `image` tag on its
#              registry answers;
#   toolkit    what the row's own packages pull over the base, by the rule
#              the store applies to a Debian-lane package (store.c,
#              deb_runtime_of()): Frameworks 6 needs rt-kde in the chain,
#              Frameworks 5 or Qt widgets rt-qt (and, on rt-kde, the row's own
#              `env QT_QPA_PLATFORMTHEME=gtk3`, since trixie's
#              plasma-integration is Qt 6 only), each a FAIL because the
#              program otherwise takes no platform theme, and a
#              WARN for a row reached only through `cmd`, which draws only
#              what a command opens. The finding names the row's packages
#              that pull the toolkit. GTK 3 or 4 in a row's own layer off
#              rt-gtk is a WARN (none when a runtime of its chain carries
#              GTK), made once against the runtime when three or more of its
#              rows do it; so is a row on rt-gtk, rt-qt or rt-kde that pulls
#              none of their toolkits.
#
# What it cannot see: a desktop entry that is NoDisplay, whatever a vendor's
# .deb or a `bin` archive ships (its files are not in Debian's Contents
# index), and anything a maintainer script does. Those are the sweep's
# (testing/appsweep.sh's store lane).
#
# The archive indexes of a pinned snapshot never change, so they are cached
# under ~/.cache/kdos-portwork/catcheck; vendor answers are asked every run.
# Exit status 1 on any FAIL, 0 otherwise, and 2 when an archive index
# answers with an error that does not mean an absent file; WARN lines do
# not fail.

import argparse
import concurrent.futures
import gzip
import hashlib
import http.client
import io
import lzma
import os
import pickle
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import time
import urllib.error
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
DEFAULT_CAT = os.path.join(ROOT, "src", "system", "kdos-appbox", "catalogue")
FIXTURE = os.path.join(HERE, "fixtures", "catcheck")
CACHE = os.path.expanduser("~/.cache/kdos-portwork/catcheck")
MIRROR = "http://snapshot.debian.org/archive"
LIVE = "http://deb.debian.org"
CODENAME = "trixie"
UA = {"User-Agent": "curl/8.14"}

PACK_KINDS = ("base", "runtime", "app", "data")
KEYWORDS = ("meta", "env", "cmd", "deb", "repo", "bin", "sha256", "sig",
            "entry", "release", "grant", "args", "about", "needs", "graft",
            "boxgraft", "image")
BIN_DIRS = ("usr/bin/", "usr/games/", "usr/sbin/", "bin/", "sbin/",
            "usr/local/bin/")
# store.c, deb_runtime_of(): the order a package that pulls several is read in.
TOOLKITS = (("kf5", ("libkf5",)), ("kf6", ("libkf6",)),
            ("qt", ("libqt5widgets5", "libqt6widgets6")),
            ("gtk", ("libgtk-3-0", "libgtk-4-1")))
# What a Debian package only recommends, or runs without declaring at all,
# and its program cannot work without. A store build installs no recommends
# and apt knows nothing of an undeclared tool, so the row that names the
# package must name these too, or the application opens and fails at its
# first real use, or never opens. Scilab's /usr/bin/scilab asks
# dpkg-architecture for its library directory, and without it Java finds no
# JNI library and Scilab exits before its window.
NEEDED = {
    "vorta": ("borgbackup", "openssh-client"),
    "maxima": ("maxima-share", "gnuplot-x11"),
    "scilab": ("dpkg-dev",),
}
LAUNCHERS = os.path.join(ROOT, "src", "system", "kdos-appbox", "launchers.c")
KPACK_H = os.path.join(ROOT, "src", "libs", "libkpack", "kpack.h")


def graft_max(path=KPACK_H):
    """KPK_GRAFT_MAX: the `graft` lines, and the `boxgraft` lines, a pack's
    metadata keeps. The parser drops every line past it without a word, so a
    row past it exports a pack that never lands the rest. Read from the
    source; an unreadable header answers 0, and every graft row then fails
    `structure` rather than passing unchecked."""
    try:
        src = open(path, encoding="utf-8").read()
    except OSError:
        return 0
    m = re.search(r"#define\s+KPK_GRAFT_MAX\s+(\d+)", src)
    return int(m.group(1)) if m else 0


def written_entries(path=LAUNCHERS):
    """The packages whose launcher genlaunchers writes itself (launchers.c,
    ENTRIES): a store row naming one in its own list gets that entry, though
    the package ships none. Read from the source, so a package the table
    gains is known here with no second list; an unreadable table is empty,
    and such a row then fails `ships` rather than passing unseen."""
    try:
        src = open(path, encoding="utf-8").read()
    except OSError:
        return set()
    m = re.search(r"\}\s*ENTRIES\[\]\s*=\s*\{(.*?)\n\};", src, re.S)
    if not m:
        return set()
    return {pkg for _, pkg in
            re.findall(r'\{\s*"([^"]+)",\s*"([^"]+)"', m.group(1))}


# ── the catalogue ─────────────────────────────────────────────────────────

class Catalogue:
    def __init__(self, path):
        self.path = path
        self.rows = {}          # id -> (kind, parent, [packages], line)
        self.order = []
        self.kw = {k: [] for k in KEYWORDS}   # keyword -> [(id, words, line)]
        self.groups = {}        # id -> [members]
        self.group_line = {}
        self.snapshot = "auto"
        self.misplaced_meta = []
        self.unknown = []
        for n, raw in enumerate(open(path, encoding="utf-8"), 1):
            line = raw.strip()
            if not line or line.startswith("#"):
                continue
            w = line.split()
            if w[0] == "snapshot" and len(w) >= 3:
                self.snapshot = w[2]
            elif w[0] in PACK_KINDS and len(w) >= 3:
                pk = [] if w[3:] == ["-"] else w[3:]
                self.rows[w[1]] = (w[0], "" if w[2] == "-" else w[2], pk, n)
                self.order.append(w[1])
            elif w[0] == "group" and len(w) >= 3:
                self.group_line.setdefault(w[1], n)
                g = self.groups.setdefault(w[1], [])
                if w[2].startswith(("app.", "data.")):
                    g += w[2:]
            elif w[0] in KEYWORDS and len(w) >= 3:
                if w[0] == "meta" and w[1] not in self.rows:
                    self.misplaced_meta.append((w[1], n))
                rest = line.split(None, 2)[2]
                self.kw[w[0]].append((w[1], w[2:], n, rest))
            else:
                self.unknown.append((w[0], n))

    def of(self, key, row):
        return [e for e in self.kw[key] if e[0] == row]

    def chain(self, row):
        """Base first; None when it does not close in 16 rows."""
        out = []
        while row:
            if row not in self.rows or len(out) >= 16:
                return None
            out.insert(0, row)
            row = self.rows[row][1]
        return out

    def release(self, chain):
        for r in reversed(chain):
            for e in self.of("release", r):
                return e[1][0]
        return ""


# ── Debian versions and relations ─────────────────────────────────────────

def _order(c):
    if c == "~":
        return -1
    if c.isdigit():
        return 0
    if c.isalpha():
        return ord(c)
    return ord(c) + 256


def _verrevcmp(a, b):
    i = j = 0
    while i < len(a) or j < len(b):
        diff = 0
        while (i < len(a) and not a[i].isdigit()) or \
                (j < len(b) and not b[j].isdigit()):
            ac = _order(a[i]) if i < len(a) else 0
            bc = _order(b[j]) if j < len(b) else 0
            if ac != bc:
                return ac - bc
            i += 1
            j += 1
        while i < len(a) and a[i] == "0":
            i += 1
        while j < len(b) and b[j] == "0":
            j += 1
        while i < len(a) and a[i].isdigit() and j < len(b) and b[j].isdigit():
            if not diff:
                diff = ord(a[i]) - ord(b[j])
            i += 1
            j += 1
        if i < len(a) and a[i].isdigit():
            return 1
        if j < len(b) and b[j].isdigit():
            return -1
        if diff:
            return diff
    return 0


def _split(v):
    e, _, rest = v.partition(":") if ":" in v else ("0", "", v)
    u, _, r = rest.rpartition("-") if "-" in rest else (rest, "", "0")
    return int(e or 0), u, r


def vercmp(a, b):
    ea, ua, ra = _split(a)
    eb, ub, rb = _split(b)
    if ea != eb:
        return ea - eb
    return _verrevcmp(ua, ub) or _verrevcmp(ra, rb)


def fits(version, op, want):
    if not op:
        return True
    if version is None:
        return False
    c = vercmp(version, want)
    return {"<<": c < 0, "<=": c <= 0, "=": c == 0, ">=": c >= 0,
            ">>": c > 0, "<": c <= 0, ">": c >= 0}[op]


REL = re.compile(r"^([a-z0-9][a-z0-9+.\-]*)(?::([a-z0-9\-]+))?\s*"
                 r"(?:\(\s*(<<|<=|=|>=|>>|<|>)\s*([^)\s]+)\s*\))?")


def rels(s, field):
    """relations() of one stanza's field, parsed once."""
    k = "_" + field
    if k not in s:
        s[k] = relations(s.get(field))
    return s[k]


def relations(field):
    """`a (>= 1) | b, c` -> [[(a, None, '>=', '1'), (b, ...)], [...]]"""
    out = []
    for group in (field or "").split(","):
        alts = []
        for alt in group.split("|"):
            alt = re.sub(r"\[.*?\]|<.*?>", "", alt).strip()
            m = REL.match(alt)
            if m:
                alts.append(m.groups())
        if alts:
            out.append(alts)
    return out


# ── fetching ──────────────────────────────────────────────────────────────

class Unreadable(OSError):
    """An index that exists and could not be read. Never taken for an
    absent one: a suite read as empty reports every package in it missing,
    and a missing trixie-security moves every candidate back silently."""


def fetch(url, cache=False, limit=None, headers=None):
    """The body, or raises. A pinned snapshot's file is cached by URL."""
    key = os.path.join(CACHE, hashlib.sha256(url.encode()).hexdigest())
    if cache and os.path.exists(key):
        with open(key, "rb") as f:
            return f.read()
    h = dict(UA)
    h.update(headers or {})
    req = urllib.request.Request(url, headers=h)
    # Three tries, as the store's apt is given: snapshot.debian.org is one
    # archive with no mirror, drops a busy client mid-file and answers a
    # busy moment with a 5xx or 429. Any other HTTP status is the answer.
    for attempt in range(3):
        try:
            with urllib.request.urlopen(req, timeout=60) as r:
                data = r.read(limit) if limit else r.read()
            break
        except urllib.error.HTTPError as e:
            if e.code != 429 and e.code < 500 or attempt == 2:
                raise
            time.sleep(5 * (attempt + 1))
        except (urllib.error.URLError, OSError):
            if url.startswith("file:") or attempt == 2:
                raise
            time.sleep(5 * (attempt + 1))
        except http.client.HTTPException as e:
            if attempt == 2:
                raise urllib.error.URLError(e)
            time.sleep(5 * (attempt + 1))
    if cache:
        os.makedirs(CACHE, exist_ok=True)
        with open(key + ".part", "wb") as f:
            f.write(data)
        os.rename(key + ".part", key)
    return data


def fetch_index(base, cache):
    """`<base>.xz`, `.gz` or plain, whichever the archive has; None when it
    has none of them. Anything but an absent file (HTTP 403, 404 or 410,
    or no file under file:) raises Unreadable."""
    for ext, unpack in ((".xz", lzma.decompress), (".gz", gzip.decompress),
                        ("", lambda b: b)):
        url = base + ext
        try:
            return unpack(fetch(url, cache)).decode("utf-8", "replace")
        except urllib.error.HTTPError as e:
            if e.code in (403, 404, 410):
                continue
            raise Unreadable("%s: HTTP %d" % (url, e.code))
        except urllib.error.URLError as e:
            if url.startswith("file:") and \
                    isinstance(e.reason, FileNotFoundError):
                continue
            raise Unreadable("%s: %s" % (url, e.reason))
        except (OSError, lzma.LZMAError, EOFError) as e:
            raise Unreadable("%s: %s" % (url, e))
    return None


def probe(url, ranged=True):
    """(ok, final URL, first bytes, why). A GET, never a HEAD: several
    vendors refuse HEAD on the very URL a GET downloads."""
    h = {"Range": "bytes=0-262143"} if ranged else {}
    try:
        req = urllib.request.Request(url, headers=dict(UA, **h))
        with urllib.request.urlopen(req, timeout=60) as r:
            return True, r.geturl(), r.read(262144), ""
    except urllib.error.HTTPError as e:
        return False, url, b"", "HTTP %d" % e.code
    except (urllib.error.URLError, OSError) as e:
        return False, url, b"", str(getattr(e, "reason", e))


# ── package indexes ───────────────────────────────────────────────────────

KEEP = ("Package", "Version", "Architecture", "Depends", "Pre-Depends",
        "Provides", "Multi-Arch", "Breaks", "Conflicts")


def parse_packages(text, origin):
    out = []
    for st in text.split("\n\n"):
        f = {}
        last = None
        for l in st.split("\n"):
            if l[:1] in (" ", "\t"):
                if last in KEEP:
                    f[last] += " " + l.strip()
                continue
            k, _, v = l.partition(":")
            last = k
            if k in KEEP:
                f[k] = v.strip()
        if "Package" in f and "Version" in f:
            f["origin"] = origin
            out.append(f)
    return out


class Index:
    """name -> [stanzas] for one (suite or vendor, arch)."""

    def __init__(self, stanzas):
        self.pkgs = {}
        self.prov = {}
        for s in stanzas:
            self.pkgs.setdefault(s["Package"], []).append(s)
            for alts in rels(s, "Provides"):
                n, _, _, v = alts[0]
                self.prov.setdefault(n, []).append((s, v))


class Archive:
    def __init__(self, snapshot, mirror, verbose):
        self.verbose = verbose
        self.pinned = snapshot not in ("auto", "off")
        if self.pinned:
            self.debian = "%s/debian/%s" % (mirror, snapshot)
            self.security = "%s/debian-security/%s" % (mirror, snapshot)
        else:
            self.debian = "%s/debian" % LIVE
            self.security = "%s/debian-security" % LIVE
        self.cache = self.pinned and not mirror.startswith("file:")
        self.indexes = {}
        self.contents = {}

    def say(self, msg):
        if self.verbose:
            print("  .. " + msg, file=sys.stderr)

    def _cached(self, url, build):
        key = os.path.join(CACHE, "parsed-%s.pickle"
                           % hashlib.sha256(url.encode()).hexdigest())
        if self.cache and os.path.exists(key):
            with open(key, "rb") as f:
                return pickle.load(f)
        val = build()
        if self.cache and val is not None:
            os.makedirs(CACHE, exist_ok=True)
            with open(key + ".part", "wb") as f:
                pickle.dump(val, f)
            os.rename(key + ".part", key)
        return val

    def index(self, suite, arch):
        """The suite's main component for one architecture; None when the
        archive has no such index."""
        k = (suite, arch)
        if k not in self.indexes:
            root = self.security if suite.endswith("-security") else self.debian
            url = "%s/dists/%s/main/binary-%s/Packages" % (root, suite, arch)
            self.say("index %s" % url)

            def build():
                text = fetch_index(url, self.cache)
                if text is None:
                    return None
                st = [s for s in parse_packages(text, suite)
                      if not (arch != "amd64" and s.get("Architecture") == "all")]
                for s in st:
                    if s.get("Architecture") != "all":
                        s["Architecture"] = arch
                return st
            st = self._cached(url, build)
            self.indexes[k] = Index(st) if st is not None else None
        return self.indexes[k]

    def files(self, suite, prefixes):
        """path -> {package} for the suite's Contents, kept to the paths
        under `prefixes`."""
        k = (suite, prefixes)
        if k in self.contents:
            return self.contents[k]
        out = {}
        for arch in ("amd64", "all"):
            url = "%s/dists/%s/main/Contents-%s" % (self.debian, suite, arch)
            self.say("contents %s" % url)

            def build():
                text = fetch_index(url, self.cache)
                if text is None:
                    return None
                got = {}
                for l in text.split("\n"):
                    if not l.startswith(prefixes):
                        continue
                    path, _, owners = l.rpartition(" ")
                    path = path.strip()
                    got[path] = {o.rpartition("/")[2]
                                 for o in owners.split(",")}
                return got
            got = self._cached(url + "#" + ",".join(prefixes), build) or {}
            for p, o in got.items():
                out.setdefault(p, set()).update(o)
        self.contents[k] = out
        return out


# ── resolution ────────────────────────────────────────────────────────────

class Ctx:
    """Where one layer's packages come from: the suites, the `-t` target,
    the architectures and the vendor indexes."""

    def __init__(self, archive, release, i386, vendor):
        self.archive = archive
        self.suites = [CODENAME, CODENAME + "-updates", CODENAME + "-security"]
        if release:
            self.suites.append(release)
        self.release = release
        self.archs = ["amd64"] + (["i386"] if i386 else [])
        self.vendor = vendor            # [Index], amd64
        self._cand = {}

    def indexes(self, arch):
        out = []
        for s in self.suites:
            i = self.archive.index(s, arch)
            if i:
                out.append(i)
        if arch == "amd64":
            out += self.vendor
        return out

    def candidate(self, name, arch):
        """apt's candidate: the `-t` suite's version where it has one, else
        the highest; arch:all packages answer for any architecture."""
        k = (name, arch)
        if k in self._cand:
            return self._cand[k]
        best = None
        for a in ([arch, "amd64"] if arch != "amd64" else ["amd64"]):
            for idx in self.indexes(a):
                for s in idx.pkgs.get(name, ()):
                    if a != arch and s.get("Architecture") != "all":
                        continue
                    if best is None:
                        best = s
                        continue
                    bt = best["origin"] == self.release
                    st = s["origin"] == self.release
                    if (st and not bt) or (st == bt and
                                           vercmp(s["Version"],
                                                  best["Version"]) > 0):
                        best = s
            if best:
                break
        self._cand[k] = best
        return best

    def providers(self, name, arch):
        out = []
        for idx in self.indexes(arch):
            out += idx.prov.get(name, [])
        return out


def arch_of(s):
    a = s.get("Architecture", "amd64")
    return "amd64" if a == "all" else a


def foreign(s):
    return s.get("Multi-Arch") == "foreign" or s.get("Architecture") == "all"


class State:
    """What a layer's image holds: (name, arch) -> stanza."""

    def __init__(self, parent=None):
        self.have = dict(parent.have) if parent else {}
        self.prov = {k: list(v) for k, v in parent.prov.items()} \
            if parent else {}

    def add(self, s):
        k = (s["Package"], arch_of(s))
        old = self.have.get(k)
        if old is not None:
            for alts in rels(old, "Provides"):
                self.prov[(alts[0][0], k[1])] = [
                    p for p in self.prov.get((alts[0][0], k[1]), [])
                    if p[0] is not old]
        self.have[k] = s
        for alts in rels(s, "Provides"):
            self.prov.setdefault((alts[0][0], k[1]), []).append(
                (s, alts[0][3]))

    def satisfied(self, name, qual, op, ver, owner_arch):
        archs = [qual] if qual in ("amd64", "i386") else \
            ["amd64", "i386"] if qual == "any" else [owner_arch, "amd64"]
        for a in archs:
            s = self.have.get((name, a))
            if s and (a == owner_arch or qual or foreign(s)) and \
                    fits(s["Version"], op, ver):
                return True
        for a in archs:
            for s, pv in self.prov.get((name, a), ()):
                if (a == owner_arch or qual or foreign(s)) and \
                        (not op or (pv and fits(pv, op, ver))):
                    return True
        return False


def pick(ctx, name, qual, op, ver, owner_arch):
    """The stanza apt would install for one alternative, or None."""
    if qual in ("amd64", "i386"):
        archs = [qual]
    elif qual == "native":
        archs = ["amd64"]
    elif qual == "any" or owner_arch == "amd64":
        archs = ["amd64"]
    else:
        archs = ["amd64", owner_arch]
    for a in archs:
        if a not in ctx.archs:
            continue
        s = ctx.candidate(name, a)
        if s and a != owner_arch and not qual and not foreign(s):
            continue
        if s and fits(s["Version"], op, ver):
            return s
    for a in archs:
        if a not in ctx.archs:
            continue
        for pn in sorted({p[0]["Package"] for p in ctx.providers(name, a)}):
            c = ctx.candidate(pn, a)
            if c is None or (a != owner_arch and not qual and
                             not foreign(c)):
                continue
            for alts in rels(c, "Provides"):
                n, _, _, v = alts[0]
                if n == name and (not op or (v and fits(v, op, ver))):
                    return c
    return None


def resolve(ctx, parent, roots, errors):
    """Install `roots` over `parent` as `apt-get install
    --no-install-recommends` does; every unmet relation is an error."""
    st = State(parent)
    todo = []
    for r in roots:
        if isinstance(r, dict):
            todo.append(r)
            continue
        name, _, arch = r.partition(":")
        arch = arch or "amd64"
        if arch not in ctx.archs:
            errors.append("%s: architecture %s is not enabled" % (r, arch))
            continue
        s = ctx.candidate(name, arch)
        have = st.have.get((name, arch))
        if have is not None and (s is None or
                                 vercmp(s["Version"], have["Version"]) <= 0):
            continue
        if s is None:
            pv = ctx.providers(name, arch)
            names = sorted({p[0]["Package"] for p in pv})
            if len(names) == 1:
                s = pv[0][0]
            elif names:
                errors.append("%s is a virtual package provided by %s; a "
                              "row names one of them" % (r, ", ".join(names)))
                continue
            else:
                errors.append("%s: no such package at the snapshot" % r)
                continue
        todo.append(s)
    while todo:
        s = todo.pop()
        key = (s["Package"], arch_of(s))
        if st.have.get(key) is s:
            continue
        st.add(s)
        own = arch_of(s)
        # dpkg keeps a Multi-Arch: same package at one version in every
        # architecture, so apt moves the other copy to the same candidate.
        if s.get("Multi-Arch") == "same":
            for a in ctx.archs:
                o = st.have.get((s["Package"], a))
                if a == own or o is None or o["Version"] == s["Version"]:
                    continue
                c = ctx.candidate(s["Package"], a)
                if c is not None and c["Version"] == s["Version"]:
                    todo.append(c)
        # A package this one Breaks is upgraded when its candidate is clear
        # of the relation, as apt's resolver does; what stays is reported
        # below.
        for field in ("Conflicts", "Breaks"):
            for alts in rels(s, field):
                cn, cq, co, cv = alts[0]
                o = st.have.get((cn, own))
                if o is None or o is s or cn == s["Package"] or \
                        not fits(o["Version"], co, cv):
                    continue
                c = ctx.candidate(cn, own)
                if c is not None and c is not o and \
                        not fits(c["Version"], co, cv):
                    todo.append(c)
        for field in ("Pre-Depends", "Depends"):
            for alts in rels(s, field):
                if any(st.satisfied(n, q, o, v, own) for n, q, o, v in alts):
                    continue
                got = None
                for n, q, o, v in alts:
                    got = pick(ctx, n, q, o, v, own)
                    if got:
                        break
                if got is None:
                    errors.append("%s %s needs %s, which nothing at the "
                                  "snapshot satisfies"
                                  % (s["Package"], s["Version"],
                                     " | ".join(_rel(a) for a in alts)))
                    continue
                todo.append(got)
    same = {}
    for (n, a), s in st.have.items():
        if s.get("Multi-Arch") == "same":
            same.setdefault(n, set()).add(s["Version"])
    for n, vs in sorted(same.items()):
        if len(vs) > 1:
            errors.append("%s is Multi-Arch: same at %s; dpkg installs one "
                          "version for every architecture"
                          % (n, " and ".join(sorted(vs))))
    for (n, a), s in st.have.items():
        if parent and parent.have.get((n, a)) is s:
            continue
        for field in ("Conflicts", "Breaks"):
            for alts in rels(s, field):
                cn, cq, co, cv = alts[0]
                o = st.have.get((cn, a))
                if o is not None and o is not s and cn != n and \
                        fits(o["Version"], co, cv):
                    errors.append("%s %s: %s %s %s"
                                  % (n, s["Version"], field, cn, o["Version"]))
    return st


def _rel(a):
    n, q, o, v = a
    return n + (":" + q if q else "") + (" (%s %s)" % (o, v) if o else "")


# ── vendor sources ────────────────────────────────────────────────────────

def github_tag(repo, prefix):
    ok, final, _, why = probe("https://github.com/%s/releases/latest" % repo,
                              ranged=False)
    tag = final.split("/releases/tag/", 1)[1] if "/releases/tag/" in final \
        else ""
    if tag and tag.startswith(prefix):
        return tag, ""
    try:
        feed = fetch("https://github.com/%s/releases.atom" % repo).decode(
            "utf-8", "replace")
    except (urllib.error.URLError, OSError) as e:
        return "", "the release feed: %s" % getattr(e, "reason", e)
    for t in re.findall(r'releases/tag/([^"<]*)', feed):
        if t.startswith(prefix):
            return t, ""
    return "", "no release tagged %r (latest: %s)" % (prefix, tag or why or "-")


def deb_control(url):
    """The control file of a .deb, read from its first bytes: the ar member
    control.tar.* comes before the data. None and a reason on failure."""
    try:
        head = fetch(url, limit=1 << 20, headers={"Range": "bytes=0-1048575"})
    except (urllib.error.URLError, OSError) as e:
        return None, str(getattr(e, "reason", e))
    if not head.startswith(b"!<arch>\n"):
        return None, "not a Debian package (no ar header)"
    off = 8
    while off + 60 <= len(head):
        name = head[off:off + 16].decode().strip().rstrip("/")
        size = int(head[off + 48:off + 58].decode().strip())
        body = head[off + 60:off + 60 + size]
        if name.startswith("control.tar"):
            if len(body) < size:
                return None, "control member past the first MiB"
            if name.endswith(".zst"):
                try:
                    body = subprocess.run(["zstd", "-dc"], input=body,
                                          capture_output=True,
                                          check=True).stdout
                except (OSError, subprocess.CalledProcessError):
                    return None, "control.tar.zst and no zstd to read it"
            try:
                with tarfile.open(fileobj=io.BytesIO(body)) as t:
                    for m in t.getmembers():
                        if m.name.lstrip("./") == "control":
                            txt = t.extractfile(m).read().decode()
                            st = parse_packages(txt, "vendor")
                            if st:
                                return st[0], ""
            except (tarfile.TarError, EOFError, lzma.LZMAError) as e:
                return None, "control.tar: %s" % e
            return None, "no control file"
        off += 60 + size + (size & 1)
    return None, "no control member"


def gpg_fprs(keydata):
    with tempfile.TemporaryDirectory() as home:
        r = subprocess.run(["gpg", "--homedir", home, "--batch",
                            "--with-colons", "--show-keys"],
                           input=keydata, capture_output=True)
    return {l.split(":")[9].upper() for l in r.stdout.decode().splitlines()
            if l.startswith("fpr:")}


def gpg_verify(keydata, fprs, signed):
    """Whether `signed` (an InRelease) carries a good signature by one of
    the pinned keys, through a keyring of those keys alone, as apt is
    given."""
    with tempfile.TemporaryDirectory() as home:
        g = ["gpg", "--homedir", home, "--batch", "--quiet"]
        subprocess.run(g + ["--import"], input=keydata, capture_output=True)
        ring = os.path.join(home, "pinned.gpg")
        with open(ring, "wb") as f:
            f.write(subprocess.run(g + ["--export"] + fprs,
                                   capture_output=True).stdout)
        r = subprocess.run(["gpgv", "--keyring", ring, "-"], input=signed,
                           capture_output=True)
    return r.returncode == 0


def check_repo(row, w):
    """(Index or None, [findings]) for `repo <row> <uri> <suite> <comp|->
    <key-url> <fprs>`."""
    bad = []
    if len(w) < 5:
        return None, ["the row has %d fields, not 5" % len(w)]
    uri, suite, comp, key, fprs = w[:5]
    pinned = [f.upper() for f in fprs.split(",")]
    try:
        keydata = fetch(key)
    except (urllib.error.URLError, OSError) as e:
        return None, ["key %s: %s" % (key, getattr(e, "reason", e))]
    have = gpg_fprs(keydata)
    missing = [f for f in pinned if f not in have]
    if missing:
        bad.append("the key at %s does not hold the pinned %s (it holds %s)"
                   % (key, ", ".join(missing), ", ".join(sorted(have)) or
                      "nothing gpg reads"))
    base = uri.rstrip("/") + "/"
    rel = base + suite.lstrip("/") if comp == "-" else \
        base + "dists/%s/" % suite
    try:
        inrel = fetch(rel + "InRelease")
    except (urllib.error.URLError, OSError) as e:
        return None, bad + ["%sInRelease: %s" % (rel, getattr(e, "reason", e))]
    if not missing and not gpg_verify(keydata, pinned, inrel):
        bad.append("%sInRelease is signed by none of the pinned keys; apt "
                   "refuses the repository" % rel)
    text = inrel.decode("utf-8", "replace")
    want = "Packages" if comp == "-" else "%s/binary-amd64/Packages" % comp
    paths = set(re.findall(r"^ [0-9a-f]{64}\s+\d+\s+(\S+)$", text, re.M))
    pk = None
    for ext in (".xz", ".gz", ""):
        if want + ext in paths:
            pk = fetch_index(rel + want, False)
            break
    if pk is None:
        return None, bad + ["%s lists no %s" % (rel + "InRelease", want)]
    st = [s for s in parse_packages(pk, "vendor:" + row)
          if s.get("Architecture") in ("amd64", "all")]
    return Index(st), bad


def check_download(row, w):
    """`bin` and `deb` sources: (url or None, [findings], tag)."""
    if w[0] == "github" or (len(w) > 1 and w[1] == "github"):
        g = w[w.index("github") + 1:]
        if len(g) < 2:
            return None, ["a github source needs <owner>/<repo> <asset>"], ""
        prefix = g[2] if len(g) > 2 else ""
        tag, why = github_tag(g[0], prefix)
        if not tag:
            return None, ["%s: %s" % (g[0], why)], ""
        asset = g[1].replace("{tag}", tag).replace("{version}",
                                                    tag[len(prefix):])
        url = "https://github.com/%s/releases/download/%s/%s" % (g[0], tag,
                                                                 asset)
        ok, _, _, why = probe(url)
        return (url, [], tag) if ok else \
            (None, ["%s %s: %s is not there (%s)" % (g[0], tag, asset, why)],
             tag)
    url = w[1] if w[0] in ("url", "tar", "zip", "appimage") else w[0]
    if w[0] in ("tar", "zip", "appimage") and len(w) > 2 and w[2] != "github":
        tail = w[2]
        ok, final, body, why = probe(url, ranged=False)
        if not ok:
            return None, ["%s: %s" % (url, why)], ""
        m = re.search(r'"(https://[^"]*%s)"' % re.escape(tail),
                      body.decode("utf-8", "replace"))
        if not m:
            return None, ["no download in %s's answer ends in %s"
                          % (url, tail)], ""
        url = m.group(1)
    ok, final, _, why = probe(url)
    return (final, [], "") if ok else (None, ["%s: %s" % (url, why)], "")


def check_image(ref):
    name, _, tag = ref.partition(":")
    repo = name if "/" in name else "library/" + name
    try:
        import json
        tok = json.loads(fetch("https://auth.docker.io/token?service="
                               "registry.docker.io&scope=repository:%s:pull"
                               % repo))["token"]
        acc = ", ".join(("application/vnd.oci.image.index.v1+json",
                         "application/vnd.docker.distribution.manifest.list.v2+json",
                         "application/vnd.docker.distribution.manifest.v2+json"))
        fetch("https://registry-1.docker.io/v2/%s/manifests/%s"
              % (repo, tag or "latest"),
              headers={"Authorization": "Bearer " + tok, "Accept": acc})
        return ""
    except (urllib.error.URLError, OSError, KeyError, ValueError) as e:
        return "%s: %s" % (ref, getattr(e, "reason", e))


# ── the checks ────────────────────────────────────────────────────────────

class Report:
    def __init__(self):
        self.lines = []

    def add(self, level, row, check, msg):
        self.lines.append((level, row, check, msg))

    def fail(self, row, check, msg):
        self.add("FAIL", row, check, msg)

    def warn(self, row, check, msg):
        self.add("WARN", row, check, msg)


def check_structure(cat, rep):
    for word, n in cat.unknown:
        rep.fail("line %d" % n, "structure", "unknown row kind %r" % word)
    for row, n in cat.misplaced_meta:
        rep.fail(row, "structure", "the meta row on line %d stands above its "
                 "pack row, and is dropped" % n)
    for key, entries in cat.kw.items():
        for row, w, n, _ in entries:
            if row not in cat.rows:
                rep.fail(row, "structure", "%s row on line %d names no pack "
                         "row" % (key, n))
    for row in cat.order:
        kind, parent, pk, n = cat.rows[row]
        if cat.chain(row) is None:
            rep.fail(row, "structure", "the chain does not close: parent %r "
                     "is missing, or it runs past 16 rows" % parent)
        if kind in ("app", "data") and not cat.of("meta", row):
            rep.fail(row, "structure", "no meta row: it presents as its id")
        src = cat.of("deb", row) + cat.of("repo", row) + cat.of("bin", row)
        if kind == "app" and not pk and not src:
            rep.fail(row, "structure", "no packages and no deb, repo or bin "
                     "source: the image is its parent's")
        if cat.of("bin", row) and (cat.of("deb", row) or cat.of("repo", row)):
            rep.fail(row, "structure", "a bin row beside a deb or repo row "
                     "makes no Containerfile")
        for _, w, n, _ in cat.of("repo", row):
            if len(w) < 5 or not w[3].startswith("https://") or not all(
                    re.fullmatch(r"[0-9A-Fa-f]{40}", f)
                    for f in w[4].split(",")):
                rep.fail(row, "structure", "repo row on line %d: key URL is "
                         "https and each fingerprint 40 hex digits" % n)
    for g, members in cat.groups.items():
        for m in members:
            if m not in cat.rows:
                rep.fail("group " + g, "structure", "member %s is not a row"
                         % m)
    for row, w, n, _ in cat.kw["needs"]:
        for d in w:
            if d not in cat.rows:
                rep.fail(row, "structure", "needs %s, which is not a row" % d)
    most = graft_max()
    for key in ("graft", "boxgraft"):
        for row in cat.order:
            got = len(cat.of(key, row))
            if got > most:
                rep.fail(row, "structure", "%d %s rows, and a pack's metadata "
                         "keeps %d (KPK_GRAFT_MAX): the rest never land"
                         % (got, key, most))


def toolkits(names):
    names = list(names)
    got = set()
    for tk, prefixes in TOOLKITS:
        if any(n.startswith(prefixes) for n in names):
            got.add(tk)
    return got


def check_archive(cat, rep, want, vendor, verbose, mirror):
    archive = Archive(cat.snapshot, mirror, verbose)
    if not archive.pinned:
        rep.warn("snapshot", "chain", "snapshot = %s: checked against the "
                 "live archive, which a build next month will not see"
                 % cat.snapshot)
    vend_idx, vend_deb = {}, {}
    if vendor:
        jobs = {}
        with concurrent.futures.ThreadPoolExecutor(8) as ex:
            for row, w, n, _ in cat.kw["repo"]:
                jobs[ex.submit(check_repo, row, w)] = ("repo", row, w)
            for row, w, n, _ in cat.kw["deb"]:
                jobs[ex.submit(check_download, row, w)] = ("deb", row, w)
            for row, w, n, _ in cat.kw["bin"]:
                jobs[ex.submit(check_download, row, w)] = ("bin", row, w)
            for row, w, n, _ in cat.kw["image"]:
                jobs[ex.submit(check_image, w[0])] = ("image", row, w)
            for row, w, n, rest in cat.kw["sig"]:
                if len(w) >= 2:
                    jobs[ex.submit(lambda u: gpg_fprs(fetch(u)), w[1])] = \
                        ("sig", row, w)
            for row, w, n, rest in cat.kw["entry"]:
                f = rest.split("|")
                if len(f) > 3 and f[3].startswith("https://"):
                    jobs[ex.submit(probe, f[3])] = ("icon", row, f[3])
            for fut in concurrent.futures.as_completed(jobs):
                kind, row, w = jobs[fut]
                try:
                    res = fut.result()
                except (urllib.error.URLError, OSError) as e:
                    rep.fail(row, "vendor", "%s: %s"
                             % (kind, getattr(e, "reason", e)))
                    continue
                if kind == "repo":
                    idx, bad = res
                    for b in bad:
                        rep.fail(row, "vendor", b)
                    if idx:
                        vend_idx[row] = idx
                elif kind in ("deb", "bin"):
                    url, bad, tag = res
                    for b in bad:
                        rep.fail(row, "vendor", b)
                    if url and kind == "bin" and cat.of("sig", row):
                        ok, _, _, why = probe(url + ".asc")
                        if not ok:
                            rep.fail(row, "vendor", "%s.asc: %s" % (url, why))
                    if url and verbose:
                        print("  .. %s: %s" % (row, url), file=sys.stderr)
                    if url and kind == "deb":
                        vend_deb[row] = url
                elif kind == "image" and res:
                    rep.fail(row, "vendor", "image %s" % res)
                elif kind == "sig" and w[0].upper() not in res:
                    rep.fail(row, "vendor", "the key at %s does not hold %s"
                             % (w[1], w[0]))
                elif kind == "icon" and not res[0]:
                    rep.fail(row, "vendor", "icon %s: %s" % (w, res[3]))
        for row, url in sorted(vend_deb.items()):
            st, why = deb_control(url)
            if st is None:
                rep.fail(row, "vendor", "%s: %s" % (url, why))
            else:
                st["Architecture"] = st.get("Architecture", "amd64")
                vend_deb[row] = st

    # A row whose packages are a vendor's that could not be read is not
    # resolved: every one of them would read as missing from the archive.
    unresolved = {r for r in cat.order if cat.chain(r) and any(
        cat.of("repo", c) and c not in vend_idx for c in cat.chain(r))}
    states = {}

    def layer(row):
        """(State, Ctx, own state over the base, errors) for one row."""
        if row in states:
            return states[row]
        c = cat.chain(row)
        kind, parent, pk, _ = cat.rows[row]
        pstate = layer(parent)[0] if parent else State()
        i386 = any(":i386" in p for r in c for p in cat.rows[r][2])
        vend = [vend_idx[r] for r in c if r in vend_idx]
        ctx = Ctx(archive, cat.release(c), i386, vend)
        roots = [] if row in unresolved else list(pk)
        if isinstance(vend_deb.get(row), dict):
            roots.append(vend_deb[row])
        errors = []
        st = resolve(ctx, pstate, roots, errors) if roots else State(pstate)
        states[row] = (st, ctx, errors)
        return states[row]

    want_rows = [r for r in cat.order if cat.chain(r) and
                 (not want or r in want)]
    for row in want_rows:
        if cat.rows[row][0] == "base" and not cat.rows[row][2]:
            continue
        st, ctx, errors = layer(row)
        for e in errors:
            rep.fail(row, "chain", e)

    # recommends
    for row in want_rows:
        kind, parent, pk, _ = cat.rows[row]
        if kind != "app" or row in unresolved:
            continue
        have = {n for n, a in layer(row)[0].have}
        for p in pk:
            for need in NEEDED.get(p.split(":")[0], ()):
                if need not in have:
                    rep.fail(row, "recommends", "%s needs %s, which it only "
                             "recommends or does not declare, and a store "
                             "build does not install: name it in the row"
                             % (p, need))

    # ships
    prefixes = list(BIN_DIRS) + ["usr/share/applications/"]
    for key in ("graft", "boxgraft"):
        for _, w, _, _ in cat.kw[key]:
            prefixes.append(w[0].strip("/"))
    prefixes = tuple(sorted(set(prefixes)))
    files = {}
    drawn = set()
    written = written_entries()

    def contents(release):
        if release not in files:
            f = dict(archive.files(CODENAME, prefixes))
            if release:
                for p, o in archive.files(release, prefixes).items():
                    f.setdefault(p, set()).update(o)
            files[release] = f
        return files[release]

    for row in want_rows:
        kind, parent, pk, _ = cat.rows[row]
        if kind not in ("app", "data") or row in unresolved:
            continue
        st, ctx, errors = layer(row)
        pst = layer(parent)[0] if parent else State()
        added = {n for (n, a), s in st.have.items()
                 if pst.have.get((n, a)) is not s}
        every = {n for n, a in st.have}
        vendored = bool(cat.of("deb", row) or cat.of("repo", row) or
                        cat.of("bin", row))
        if not pk and not vendored:
            continue
        fl = contents(ctx.release)
        entries = {e[3].split("|")[0] for e in cat.of("entry", row)}
        for _, w, n, _ in cat.of("cmd", row):
            name = w[0]
            if name in entries:
                continue
            owners = set()
            for d in BIN_DIRS:
                owners |= fl.get(d + name, set())
            if not owners & every:
                if vendored:
                    continue
                where = (" (shipped by %s, not in the chain)"
                         % ", ".join(sorted(owners))) if owners else ""
                rep.fail(row, "ships", "cmd %s: no package in the chain ships "
                         "it under a bin directory%s" % (name, where))
        for _, w, n, _ in cat.of("args", row):
            prog = w[0]
            if vendored or prog in entries:
                continue
            if not any(fl.get(d + prog, set()) & every for d in BIN_DIRS):
                rep.fail(row, "ships", "args names %s, which no package in "
                         "the chain ships" % prog)
        for key in ("graft", "boxgraft"):
            for _, w, n, _ in cat.of(key, row):
                one = w[0].strip("/")
                pre = one + "/"
                if not any((p == one or p.startswith(pre)) and o & added
                           for p, o in fl.items()):
                    rep.fail(row, "ships", "%s from %s: the row's packages "
                             "ship nothing there" % (key, w[0]))
        desk = [p for p, o in fl.items()
                if p.startswith("usr/share/applications/") and
                p.endswith(".desktop") and o & added]
        desk += sorted(set(pk) & written)
        if desk or vendored or cat.of("entry", row) or \
                not cat.of("cmd", row):
            drawn.add(row)
        if kind == "app" and not vendored and not cat.of("cmd", row):
            if not desk:
                rep.fail(row, "ships", "no desktop entry in the packages its "
                         "layer adds, and no cmd row: nothing on the host "
                         "reaches it")

    # toolkit
    gtk_off = {}
    for row in want_rows:
        kind, parent, pk, _ = cat.rows[row]
        if kind != "app":
            continue
        c = cat.chain(row)
        if row in unresolved:
            continue
        roots = list(pk)
        if isinstance(vend_deb.get(row), dict):
            roots.append(vend_deb[row])
        if (cat.of("deb", row) and not isinstance(vend_deb.get(row), dict)) \
                or not roots:
            continue
        base = c[0]
        bst = layer(base)[0]
        ctx = layer(row)[1]
        own = resolve(ctx, bst, roots, [])
        pulled = {n for (n, a), s in own.have.items()
                  if bst.have.get((n, a)) is not s}
        tk = toolkits(pulled)
        env = {tuple(e[1][0].split("=", 1)) for e in cat.of("env", row)
               if "=" in e[1][0]}
        # A row reached only through `cmd` draws nothing unless a command
        # opens a window, so its toolkit findings are WARN.
        say = rep.fail if row in drawn else rep.warn

        def via(kind):
            """The row's own packages whose install pulls `kind`."""
            out = [r if isinstance(r, str) else r["Package"] for r in roots
                   if kind in toolkits(n for (n, a), s in
                                       resolve(ctx, bst, [r], []).have.items()
                                       if bst.have.get((n, a)) is not s)]
            return " (through %s)" % ", ".join(out) if out else ""
        if "kf5" in tk:
            if "rt-qt" not in c:
                say(row, "toolkit", "KDE Frameworks 5 with no rt-qt in the "
                    "chain%s: no platform theme, Qt's light palette"
                    % via("kf5"))
            elif "rt-kde" in c and \
                    ("QT_QPA_PLATFORMTHEME", "gtk3") not in env:
                say(row, "toolkit", "KDE Frameworks 5 on rt-kde without "
                    "`env %s QT_QPA_PLATFORMTHEME=gtk3`%s: rt-kde's "
                    "plasma-integration is Qt 6 only" % (row, via("kf5")))
        elif "kf6" in tk:
            if "rt-kde" not in c:
                say(row, "toolkit", "KDE Frameworks 6 with no rt-kde in the "
                    "chain%s: no KDE platform theme" % via("kf6"))
        elif "qt" in tk:
            if "rt-qt" not in c:
                say(row, "toolkit", "Qt widgets with no rt-qt in the "
                    "chain%s: no platform theme, Qt's light palette"
                    % via("qt"))
        elif "gtk" in tk:
            # What costs is GTK in the row's own layer: a runtime of the
            # chain that carries it, as rt-electron does, stores it once.
            pst = layer(parent)[0]
            if "rt-gtk" not in c and "gtk" in toolkits(
                    n for (n, a), s in layer(row)[0].have.items()
                    if pst.have.get((n, a)) is not s):
                gtk_off.setdefault(parent, []).append((row, via("gtk")))
        elif not cat.of("bin", row) and parent in ("rt-gtk", "rt-qt",
                                                   "rt-kde"):
            other = " (it pulls GTK 2, which rt-gtk does not carry)" \
                if any(n.startswith("libgtk2.0-0") for n in pulled) else ""
            rep.warn(row, "toolkit", "on %s, but its packages pull none of "
                     "GTK 3 or 4, Qt widgets or KDE Frameworks%s"
                     % (parent, other))
    # GTK off rt-gtk is drawn right, by the base's Breeze GTK theme; what it
    # costs is GTK stored again in each such layer, which is the runtime's
    # to answer when several of its rows do it.
    for parent, rows in sorted(gtk_off.items()):
        if len(rows) >= 3:
            rep.warn(parent, "toolkit", "%d rows on it pull GTK 3 or 4, which "
                     "it does not carry, so each of their layers carries GTK "
                     "again: %s" % (len(rows), " ".join(r for r, _ in rows)))
            continue
        for row, why in rows:
            rep.warn(row, "toolkit", "GTK 3 or 4 off rt-gtk%s: drawn right by "
                     "the base's Breeze GTK theme, but its layer carries GTK "
                     "again" % why)


def run(cat_path, want, vendor, offline, verbose, mirror):
    cat = Catalogue(cat_path)
    rep = Report()
    check_structure(cat, rep)
    if not offline:
        check_archive(cat, rep, want, vendor, verbose, mirror)
    return cat, rep


def print_report(cat, rep):
    for level, row, check, msg in sorted(rep.lines,
                                         key=lambda l: (l[1], l[0], l[2])):
        print("%s  %-24s %-9s %s" % (level, row, check, msg))
    f = sum(1 for l in rep.lines if l[0] == "FAIL")
    w = len(rep.lines) - f
    print("catcheck: %d rows, snapshot %s: %d FAIL, %d WARN"
          % (len(cat.rows), cat.snapshot, f, w))
    return f


# ── the proof ─────────────────────────────────────────────────────────────

# Every fault the fixture plants, by row and check, with words its line must
# hold: a branch that stopped firing is not covered by another branch's line
# on the same row. A fault not reported in those words, or a line reported
# that is not here, fails the self-test. The vendor check asks the network
# and has no fault here.
EXPECT = {
    ("FAIL", "app.missing", "chain"): "no such package",
    ("FAIL", "app.brokendep", "chain"): "needs libgone1",
    ("FAIL", "app.oldlib", "chain"): "needs libfoo1 (>= 2.0)",
    ("FAIL", "app.virtual", "chain"): "virtual package provided by mta-a",
    ("FAIL", "app.skew", "chain"): "Multi-Arch: same",
    ("FAIL", "app.nocmd", "ships"): "cmd notthere",
    ("FAIL", "app.nolauncher", "ships"): "no desktop entry",
    ("FAIL", "app.unrecommended", "recommends"): "needs borgbackup",
    ("FAIL", "data.empty", "ships"): "graft from usr/share/nothing",
    ("FAIL", "data.crowded", "structure"): "9 graft rows",
    ("FAIL", "app.qtonbase", "toolkit"): "Qt widgets with no rt-qt",
    ("FAIL", "app.kf5bare", "toolkit"): "Frameworks 5 on rt-kde without",
    ("FAIL", "app.kf5ongtk", "toolkit"): "Frameworks 5 with no rt-qt",
    ("FAIL", "app.kf6onqt", "toolkit"): "Frameworks 6 with no rt-kde",
    ("WARN", "app.gtkonbase", "toolkit"): "GTK 3 or 4 off rt-gtk",
    ("WARN", "app.idle", "toolkit"): "pull none of",
    ("FAIL", "app.early", "structure"): "stands above its pack row",
    ("FAIL", "app.orphan", "structure"): "names no pack row",
    ("FAIL", "app.nothing", "structure"): "no packages and no deb",
    ("FAIL", "app.loose", "structure"): "does not close",
    ("FAIL", "app.nometa", "structure"): "no meta row",
    ("FAIL", "app.twosrc", "structure"): "a bin row beside",
    ("FAIL", "app.badrepo", "structure"): "40 hex digits",
    ("FAIL", "app.needy", "structure"): "needs data.ghost",
    ("FAIL", "group office", "structure"): "member app.ghost",
}


def self_test():
    mirror = "file://" + os.path.join(FIXTURE, "archive")
    cat, rep = run(os.path.join(FIXTURE, "catalogue"), None, False, False,
                   False, mirror)
    ok = True
    for k, words in sorted(EXPECT.items()):
        if not any((l[0], l[1], l[2]) == k and words in l[3]
                   for l in rep.lines):
            print("catcheck: self-test: %s %s %s (%s) was not caught"
                  % (k + (words,)))
            ok = False
    for l in sorted(rep.lines):
        if (l[0], l[1], l[2]) not in EXPECT:
            print("catcheck: self-test: a clean row was reported: %s %s %s %s"
                  % l)
            ok = False
    for a, b, want in (("1.0", "1.0-1", -1), ("1:0.1", "2.0", 1),
                       ("1.0~rc1", "1.0", -1), ("2.10", "2.9", 1),
                       ("1.0+dfsg-2", "1.0+dfsg-10", -1),
                       ("1:2:3-1", "1:2:4-1", -1)):
        c = vercmp(a, b)
        if (c > 0) - (c < 0) != want:
            print("catcheck: self-test: %s against %s compares %d" % (a, b, c))
            ok = False
    print("catcheck: self-test %s" % ("ok" if ok else "FAILED"))
    return 0 if ok else 1


def main():
    ap = argparse.ArgumentParser(description="every catalogue row, checked "
                                 "against the archive and its vendors")
    ap.add_argument("--catalogue", default=DEFAULT_CAT)
    ap.add_argument("--rows", default="", help="ID,... (their chains too)")
    ap.add_argument("--no-vendor", action="store_true",
                    help="ask no vendor; rows that need one are resolved "
                    "without it")
    ap.add_argument("--offline", action="store_true",
                    help="the structure checks alone")
    ap.add_argument("--mirror", default=MIRROR,
                    help="the snapshot archive's root (default %(default)s)")
    ap.add_argument("--self-test", action="store_true")
    ap.add_argument("-v", "--verbose", action="store_true")
    o = ap.parse_args()
    if o.self_test:
        return self_test()
    if not shutil.which("gpg") and not o.no_vendor and not o.offline:
        sys.exit("catcheck: a repo row's key is read with gpg, which is not "
                 "here; --no-vendor skips the vendors")
    want = None
    if o.rows:
        c = Catalogue(o.catalogue)
        want = set()
        for r in o.rows.split(","):
            if r not in c.rows:
                sys.exit("catcheck: %s is not a row of %s" % (r, o.catalogue))
            want |= set(c.chain(r) or [r])
    try:
        cat, rep = run(o.catalogue, want, not o.no_vendor, o.offline,
                       o.verbose, o.mirror.rstrip("/"))
    except Unreadable as e:
        print("catcheck: an archive index could not be read, so nothing "
              "was checked: %s" % e, file=sys.stderr)
        return 2
    return 1 if print_report(cat, rep) else 0


if __name__ == "__main__":
    sys.exit(main())
