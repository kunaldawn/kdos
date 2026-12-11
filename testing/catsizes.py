#!/usr/bin/env python3
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   testing/catsizes.py — what each catalogue row adds, from apt itself
# ---------------------------------
#
#   python3 testing/catsizes.py [--catalogue FILE] [--engine podman|docker]
#                               [--write] [--rows ID,ID...]
#
# An app or data row's `meta` bytes are what its image adds over its
# parent's, and the store's room check and Discover's size both read them.
# This measures them without building anything: in a container of the image
# the catalogue's `base` row is built FROM (its `image` row, else
# debian:trixie-slim), pinned to the catalogue's snapshot (the date in the
# image's own sources file when the catalogue says `auto`, as the store takes
# it), it asks `apt-get install -s --no-install-recommends` for the row's
# whole chain and for its parent's chain, and sums the Installed-Size of every
# package the first installs and the second does not. A `deb` row's package
# is fetched the way the store's RUN fetches it (a `github` row's tag from the
# `releases/latest` redirect or the release feed, a `url` row's by its URL),
# and its own Installed-Size is read out of the package; a `repo` row's
# repository is added to the container under its pinned key first, so apt
# resolves and sizes the vendor's packages with Debian's. A package with no
# Installed-Size in its index (some vendors leave it out) is downloaded and
# unpacked, and the `du` of its files is counted instead; a row with a
# package that cannot be sized either way is reported and --write leaves its
# figure as it stands.
#
# Installed-Size is the unpacked files, which is what a row's figure means;
# the base and runtime rows were measured with `du` of a built image, so they
# are never measured here and --rows skips them. --write rewrites the bytes
# field of every measured app and data row's `meta` line in place. The
# network is needed: the snapshot archive and, for a `deb` row, the release.
#
# A row with a `bin` row is not measured: most of its bytes are its
# publisher's archive, unpacked, which no Installed-Size describes. Nor is a
# row whose chain names a `release` suite, which this simulation does not
# add. Its figure is the built image's size over its parent's, and is left as
# it stands.

import argparse
import hashlib
import os
import re
import shutil
import subprocess
import sys
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_CAT = os.path.join(HERE, "..", "src", "system", "kdos-appbox", "catalogue")
DEFAULT_IMAGE = "debian:trixie-slim"
CACHE = os.path.expanduser("~/.cache/kdos-portwork/catsizes")


def parse(path):
    rows, debs, meta, repos, images = {}, {}, {}, {}, {}
    bins, rels = set(), set()
    snapshot = "auto"
    for line in open(path, encoding="utf-8"):
        line = line.rstrip("\n")
        if not line or line.startswith("#"):
            continue
        w = line.split()
        if w[0] == "snapshot" and len(w) >= 3:
            snapshot = w[2]
        elif w[0] in ("base", "runtime", "app", "data") and len(w) >= 3:
            rows[w[1]] = (w[0], "" if w[2] == "-" else w[2], w[3:])
        elif w[0] == "deb" and len(w) >= 4:
            debs[w[1]] = tuple(w[2:6])
        elif w[0] == "repo" and len(w) >= 7:
            repos[w[1]] = tuple(w[2:7])
        elif w[0] == "image" and len(w) >= 3:
            images[w[1]] = w[2]
        elif w[0] == "bin" and len(w) >= 4:
            bins.add(w[1])
        elif w[0] == "release" and len(w) >= 3:
            rels.add(w[1])
        elif w[0] == "meta" and len(w) >= 3:
            f = line.split(None, 2)[2].split("|")
            if len(f) >= 3:
                meta[w[1]] = int(f[2] or 0)
    return (rows, debs, meta, repos, snapshot,
            images.get("base", DEFAULT_IMAGE), bins, rels)


class Box:
    def __init__(self, engine, image):
        self.engine = engine
        self.name = "kdos-catsizes-%d" % os.getpid()
        subprocess.run([engine, "run", "-d", "--name", self.name, image,
                        "sleep", "infinity"], check=True,
                       stdout=subprocess.DEVNULL)

    def sh(self, script, check=True):
        r = subprocess.run([self.engine, "exec", self.name, "sh", "-c", script],
                           capture_output=True, text=True)
        if check and r.returncode:
            sys.exit("catsizes: %s\n%s" % (script[:120], r.stderr[-2000:]))
        return r.stdout

    def cp_in(self, src, dst):
        subprocess.run([self.engine, "cp", src, "%s:%s" % (self.name, dst)],
                       check=True)

    def close(self):
        subprocess.run([self.engine, "rm", "-f", self.name],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def deb_tag(repo, prefix):
    # The store's rule: the tag `releases/latest` redirects to, or the
    # release feed's newest tag with the prefix when that one lacks it.
    base = "https://github.com/%s" % repo
    with urllib.request.urlopen(base + "/releases/latest", timeout=60) as r:
        tag = r.geturl().split("/releases/tag/", 1)[-1] \
            if "/releases/tag/" in r.geturl() else ""
    if tag and tag.startswith(prefix):
        return tag
    with urllib.request.urlopen(base + "/releases.atom", timeout=60) as r:
        feed = r.read().decode("utf-8", "replace")
    for t in re.findall(r'releases/tag/([^"<]*)', feed):
        if t.startswith(prefix):
            return t
    sys.exit("catsizes: no release of %s has a tag starting %r"
             % (repo, prefix))


def download(url, name, sha256=None):
    os.makedirs(CACHE, exist_ok=True)
    out = os.path.join(CACHE, name)
    if not os.path.exists(out):
        # curl's agent, as the store's RUN fetches with curl: a vendor that
        # refuses an unknown agent refuses Python's.
        req = urllib.request.Request(url, headers={"User-Agent": "curl/8.14"})
        with urllib.request.urlopen(req, timeout=600) as r, \
                open(out + ".part", "wb") as f:
            shutil.copyfileobj(r, f)
        os.rename(out + ".part", out)
    if sha256:
        with open(out, "rb") as f:
            if hashlib.sha256(f.read()).hexdigest() != sha256.lower():
                sys.exit("catsizes: %s is not the pinned download" % url)
    return out


def fetch_deb(row, src):
    if src[0] == "url":
        return download(src[1], "%s.deb" % row, src[2] if len(src) > 2 else None)
    if src[0] != "github" or len(src) < 3:
        sys.exit("catsizes: %s: a deb row is `github` or `url`" % row)
    repo, asset = src[1], src[2]
    prefix = src[3] if len(src) > 3 else ""
    tag = deb_tag(repo, prefix)
    name = asset.replace("{tag}", tag).replace("{version}", tag[len(prefix):])
    return download("https://github.com/%s/releases/download/%s/%s"
                    % (repo, tag, name), name)


def add_repo(box, row, uri, suite, comp, key, fprs):
    """The `repo` row's keyring and sources file, as its RUN writes them."""
    lines = ["Types: deb", "URIs: %s" % uri, "Suites: %s" % suite]
    if comp != "-":
        lines.append("Components: %s" % comp)
    lines += ["Architectures: amd64",
              "Signed-By: /etc/apt/keyrings/kdos-%s.gpg" % row]
    fp = " ".join(fprs.split(","))
    box.sh("mkdir -p /etc/apt/keyrings && curl -fsSLo /tmp/vendor.key '%s' && "
           "export GNUPGHOME=$(mktemp -d) && gpg --batch --quiet --import "
           "/tmp/vendor.key && for f in %s; do gpg --batch --list-keys \"$f\" "
           ">/dev/null 2>&1 || exit 1; done && gpg --batch --export %s > "
           "/etc/apt/keyrings/kdos-%s.gpg && printf '%%s\\n' %s > "
           "/etc/apt/sources.list.d/kdos-%s.sources"
           % (key, fp, fp, row, " ".join("'%s'" % l for l in lines), row))


INST = re.compile(r"^Inst (\S+) \((\S+) .*\[(\S+)\]\)")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--catalogue", default=DEFAULT_CAT)
    ap.add_argument("--engine", default=shutil.which("podman") and "podman"
                    or "docker")
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--rows", default="")
    o = ap.parse_args()

    rows, debs, meta, repos, snapshot, image, bins, rels = parse(o.catalogue)
    want = [i for i in rows if rows[i][0] in ("app", "data")]
    if o.rows:
        want = [i for i in o.rows.split(",")
                if i in rows and rows[i][0] in ("app", "data")]
    def chain(i):
        out = []
        while i:
            out.insert(0, i)
            i = rows[i][1]
        return out

    for i in [i for i in want if i in bins]:
        print("  %s: a publisher's download, measured from its built image; "
              "left as it stands" % i, file=sys.stderr)
    for i in [i for i in want if i not in bins and rels & set(chain(i))]:
        print("  %s: built on a `release` suite this simulation does not add; "
              "left as it stands" % i, file=sys.stderr)
    want = [i for i in want if i not in bins and not rels & set(chain(i))]

    box = Box(o.engine, image)
    try:
        if snapshot == "auto":
            snapshot = box.sh(
                "sed -n 's|^# *https\\?://snapshot.debian.org/archive/debian/"
                "\\([0-9TZ]*\\)$|\\1|p' /etc/apt/sources.list.d/debian.sources"
            ).strip()
        if snapshot and snapshot != "off":
            box.sh(
                "printf '%%s\\n' 'Types: deb' "
                "'URIs: http://snapshot.debian.org/archive/debian/%s/' "
                "'Suites: trixie trixie-updates' 'Components: main' "
                "'Signed-By: /usr/share/keyrings/debian-archive-keyring.pgp' '' "
                "'Types: deb' "
                "'URIs: http://snapshot.debian.org/archive/debian-security/%s/' "
                "'Suites: trixie-security' 'Components: main' "
                "'Signed-By: /usr/share/keyrings/debian-archive-keyring.pgp' "
                "> /etc/apt/sources.list.d/debian.sources && "
                "echo 'Acquire::Check-Valid-Until \"false\";' "
                "> /etc/apt/apt.conf.d/99snapshot" % (snapshot, snapshot))
        if any(":i386" in p for r in rows.values() for p in r[2]):
            box.sh("dpkg --add-architecture i386")
        box.sh("apt-get -o Acquire::Retries=3 "
               "-o APT::Update::Error-Mode=any update -qq")
        wanted = set(sum((chain(w) for w in want), []))
        if any(i in repos for i in wanted):
            box.sh("apt-get install -y -qq --no-install-recommends "
                   "ca-certificates curl gnupg >/dev/null")
            for i in sorted(wanted):
                if i in repos:
                    add_repo(box, i, *repos[i])
            box.sh("apt-get -o Acquire::Retries=3 "
               "-o APT::Update::Error-Mode=any update -qq")

        local = {}          # row id -> (path in box, package name, KiB)
        for i in set(sum((chain(w) for w in want), [])):
            if i in debs:
                f = fetch_deb(i, debs[i])
                box.cp_in(f, "/tmp/%s.deb" % i)
                name, kib = box.sh("dpkg-deb -f /tmp/%s.deb Package "
                                   "Installed-Size" % i).split("\n")[:2]
                local[i] = ("/tmp/%s.deb" % i, name.split(": ")[1],
                            int(kib.split(": ")[1]))

        sims = {}

        def sim(ids):
            key = tuple(ids)
            if key in sims:
                return sims[key]
            pk = []
            for i in ids:
                pk += rows[i][2]
                if i in local:
                    pk.append(local[i][0])
            got = {}
            if pk:
                out = box.sh("apt-get install -s --no-install-recommends %s"
                             % " ".join(pk))
                for line in out.splitlines():
                    m = INST.match(line)
                    if m:
                        n = m.group(1).split(":")[0]
                        arch = "amd64" if m.group(3) == "all" else m.group(3)
                        got["%s:%s" % (n, arch)] = m.group(2)
            sims[key] = got
            return got

        need = {}
        for w in want:
            c = chain(w)
            sim(c)
            sim(c[:-1])
        for s in sims.values():
            need.update(s)
        sizes = {}
        names = sorted(need)
        for k in range(0, len(names), 200):
            args = []
            for n in names[k:k + 200]:
                pkg, arch = n.split(":")
                args.append("%s%s=%s" % (pkg, ":i386" if arch == "i386" else "",
                                        need[n]))
            out = box.sh("apt-cache show --no-all-versions %s 2>/dev/null"
                         % " ".join("'%s'" % a for a in args), check=False)
            for st in out.split("\n\n"):
                f = dict(l.split(": ", 1) for l in st.splitlines()
                         if ": " in l and not l.startswith(" "))
                if "Package" in f and "Installed-Size" in f:
                    arch = f.get("Architecture", "amd64")
                    arch = "amd64" if arch == "all" else arch
                    sizes["%s:%s" % (f["Package"], arch)] = \
                        int(f["Installed-Size"]) * 1024
        for i, (_, name, kib) in local.items():
            sizes["%s:amd64" % name] = kib * 1024
        # A vendor may leave Installed-Size out of its index and its package
        # alike (Spotify, Brave's keyring), so such a package is downloaded
        # and unpacked, and its tree's `du` stands in: summing without it
        # would write a figure short by the whole package.
        for n in names:
            if n in sizes:
                continue
            pkg, arch = n.split(":")
            spec = "%s%s=%s" % (pkg, ":i386" if arch == "i386" else "", need[n])
            kib = box.sh("d=$(mktemp -d) && cd \"$d\" && apt-get -o "
                         "Acquire::Retries=3 download -qq '%s' >/dev/null "
                         "2>&1 && dpkg-deb -x ./*.deb x && du -sk x | cut -f1; "
                         "rm -rf \"$d\"" % spec, check=False).strip()
            if kib.isdigit():
                sizes[n] = int(kib) * 1024

        result = {}
        unsized = set()
        print("%-26s %14s %14s %6s" % ("ROW", "META", "MEASURED", "PKGS"))
        for w in want:
            c = chain(w)
            added = set(sim(c)) - set(sim(c[:-1]))
            missing = [a for a in added if a not in sizes]
            if missing:
                unsized.add(w)
                print("  %s: no Installed-Size for %s; left as it stands"
                      % (w, " ".join(missing)), file=sys.stderr)
            result[w] = sum(sizes.get(a, 0) for a in added)
            print("%-26s %14d %14d %6d" % (w, meta.get(w, 0), result[w],
                                            len(added)))
    finally:
        box.close()

    if o.write:
        text = open(o.catalogue, encoding="utf-8").read().split("\n")
        for n, line in enumerate(text):
            w = line.split()
            if len(w) >= 3 and w[0] == "meta" and w[1] in result \
                    and w[1] not in unsized:
                head, rest = line.split("|", 1)
                f = rest.split("|")
                f[1] = str(result[w[1]])
                text[n] = head + "|" + "|".join(f)
        open(o.catalogue, "w", encoding="utf-8").write("\n".join(text))


if __name__ == "__main__":
    main()
