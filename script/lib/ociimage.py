#!/usr/bin/env python3
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   script/lib/ociimage.py — a container image from a list of files, no daemon
# ---------------------------------
#
#   ociimage.py --root DIR --list FILE --name REPO:TAG --out FILE.tar.xz
#               [--epoch SECONDS] [--label KEY=VALUE]... [--env KEY=VALUE]...
#               [--workdir DIR] [--cmd ARG]... [--dir PATH:MODE]...
#
#   --root    the tree the files are read from
#   --list    the paths to carry, one per line, relative to the root; a
#             leading ./ and a trailing / are dropped, as in a kpkg manifest
#   --name    the name the engines load it as, localhost/kdos-sdk:v0.3
#   --out     the xz-compressed archive to write; FILE.layer and FILE.new
#             beside it are the scratch the layer and the archive are written
#             to first, and neither outlives the run
#   --epoch   every mtime and the config's `created` (default
#             $SOURCE_DATE_EPOCH, which must then be set)
#   --label, --env, --workdir, --cmd
#             the image config's Labels, Env, WorkingDir and Cmd
#   --dir     a directory the root may lack (/workspace, /kdos), mode in
#             octal; a directory the list carries keeps the root's mode
#
# ONE TAR IS BOTH A DOCKER ARCHIVE AND AN OCI LAYOUT, the shape `docker save`
# writes from Docker 25 on: manifest.json (Config, RepoTags, Layers), which
# `docker load` and `podman load` read as a docker-archive, and index.json,
# oci-layout and blobs/sha256/<hex> for the layer, the config and the OCI
# manifest, which docker's containerd store and `skopeo copy oci-archive:`
# read. manifest.json names the same blobs, so each is stored once. The one
# layer is an uncompressed tar, and the config's rootfs.diff_ids is its
# sha256; the whole archive is compressed once, with
# `xz -9 -T0 --block-size=32MiB`, the settings kpkg's packages use, whose
# output does not depend on the thread count.
#
# THE SAME ROOT AND LIST GIVE THE SAME BYTES, in any run and with any thread
# count; a different xz release may compress the same tar differently.
# Names are sorted; every mtime is the epoch; owners are numeric, uid and gid
# 0, with no user or group name; the format is GNU tar, which writes no pax
# time headers; JSON is written with sorted keys and no spaces. A hard link
# is written as a link to the first of its names in sort order, and a hard
# link to a file the list leaves out is written as the file. What the tar
# does not carry: extended attributes, ACLs and file capabilities, and
# sockets, which are skipped.
#
# A PATH IS WRITTEN WHERE IT IS, NOT WHERE IT IS SPELLED. A manifest names
# ./lib/libz.so.1 where the root's lib is a link to usr/lib; written under
# lib/, the file would sit beside the lib link in the layer and an engine
# would refuse it or drop the link. Every directory of a listed path is
# resolved inside the root (an absolute link target is the root's, never the
# host's), so the entry is usr/lib/libz.so.1; the last component is never
# followed, so a listed link stays a link. Every directory above an entry is
# written too, with the root's mode. A listed path the root lacks fails the
# run, naming the first ten.

import argparse
import datetime
import hashlib
import io
import json
import os
import re
import subprocess
import sys
import tarfile

TAG_RE = re.compile(r"[A-Za-z0-9_][A-Za-z0-9_.-]{0,127}")
XZ = ["xz", "-9", "-T0", "--block-size=32MiB", "-c"]
MT_MANIFEST = "application/vnd.oci.image.manifest.v1+json"
MT_CONFIG = "application/vnd.oci.image.config.v1+json"
MT_LAYER = "application/vnd.oci.image.layer.v1.tar"
MT_INDEX = "application/vnd.oci.image.index.v1+json"


class Fail(Exception):
    pass


class Sink:
    """A write-only file that hashes and counts what passes through it."""

    def __init__(self, f):
        self.f = f
        self.sha = hashlib.sha256()
        self.n = 0

    def write(self, b):
        self.f.write(b)
        self.sha.update(b)
        self.n += len(b)
        return len(b)

    def tell(self):
        return self.n

    def flush(self):
        self.f.flush()


def resolve_dir(root, parts, cache):
    """The directory `parts` names, as components under root with every
    link followed inside the root."""
    key = "/".join(parts)
    if key in cache:
        return cache[key]
    cur = []
    todo = list(parts)
    hops = 0
    while todo:
        c = todo.pop(0)
        if c in ("", "."):
            continue
        if c == "..":
            if cur:
                cur.pop()
            continue
        p = os.path.join(root, *cur, c)
        if os.path.islink(p):
            hops += 1
            if hops > 40:
                raise Fail(f"{key}: too many links")
            t = os.readlink(p)
            if t.startswith("/"):
                cur = []
            todo = t.split("/") + todo
        else:
            cur.append(c)
    cache[key] = cur
    return cur


def canonical(root, rel, cache):
    parts = [c for c in rel.split("/") if c not in ("", ".")]
    if not parts:
        return None
    return "/".join(resolve_dir(root, parts[:-1], cache) + [parts[-1]])


def read_list(path):
    out = []
    with open(path, encoding="utf-8", errors="surrogateescape") as f:
        for line in f:
            line = line.rstrip("\n")
            if line.startswith("./"):
                line = line[2:]
            line = line.strip("/")
            if line:
                out.append(line)
    return out


def entries(root, listed, dirs):
    cache = {}
    names = set()
    for rel in listed:
        c = canonical(root, rel, cache)
        if c is not None:
            names.add(c)
    missing = sorted(n for n in names if not os.path.lexists(os.path.join(root, n)))
    if missing:
        more = f" and {len(missing) - 10} more" if len(missing) > 10 else ""
        raise Fail(f"{len(missing)} listed path(s) not in {root}: "
                   + ", ".join(missing[:10]) + more)
    for n in list(names):
        head = n.rpartition("/")[0]
        while head and head not in names:
            names.add(head)
            head = head.rpartition("/")[0]
    synthetic = {}
    for d, mode in dirs.items():
        parts = d.split("/")
        for i in range(1, len(parts) + 1):
            p = "/".join(parts[:i])
            if p in names or p in synthetic:
                continue
            if os.path.lexists(os.path.join(root, p)):
                names.add(p)
            else:
                synthetic[p] = mode if i == len(parts) else 0o755
    return sorted(names | set(synthetic)), synthetic


def normalise(ti, epoch):
    ti.uid = ti.gid = 0
    ti.uname = ti.gname = ""
    ti.mtime = epoch
    return ti


def write_layer(root, names, synthetic, epoch, f):
    sink = Sink(f)
    with tarfile.open(fileobj=sink, mode="w", format=tarfile.GNU_FORMAT) as tar:
        for n in names:
            if n in synthetic:
                ti = tarfile.TarInfo(n)
                ti.type = tarfile.DIRTYPE
                ti.mode = synthetic[n]
                tar.addfile(normalise(ti, epoch))
                continue
            path = os.path.join(root, n)
            ti = tar.gettarinfo(path, arcname=n)
            if ti is None:
                continue
            normalise(ti, epoch)
            if ti.isreg():
                with open(path, "rb") as src:
                    tar.addfile(ti, src)
            else:
                tar.addfile(ti)
    return sink.sha.hexdigest(), sink.n


def jbytes(obj):
    return json.dumps(obj, sort_keys=True, separators=(",", ":")).encode()


def keyvals(items, what):
    out = {}
    for kv in items:
        k, sep, v = kv.partition("=")
        if not sep or not k:
            raise Fail(f"{what} {kv!r} is not KEY=VALUE")
        out[k] = v
    return out


def build(a):
    epoch = a.epoch
    if epoch is None:
        e = os.environ.get("SOURCE_DATE_EPOCH", "")
        if not e.isdigit():
            raise Fail("no --epoch and SOURCE_DATE_EPOCH is not set")
        epoch = int(e)
    repo, sep, tag = a.name.rpartition(":")
    if not sep or not repo or "/" in tag or not TAG_RE.fullmatch(tag):
        raise Fail(f"--name {a.name!r} is not REPO:TAG")
    labels = keyvals(a.label, "--label")
    env = keyvals(a.env, "--env")
    dirs = {}
    for d in a.dir:
        p, sep, m = d.rpartition(":")
        p = p.strip("/")
        if not sep or not p or not re.fullmatch(r"[0-7]{3,4}", m):
            raise Fail(f"--dir {d!r} is not PATH:MODE")
        dirs[p] = int(m, 8)

    root = a.root.rstrip("/") or "/"
    names, synthetic = entries(root, read_list(a.list), dirs)

    scratch = a.out + ".layer"
    try:
        with open(scratch, "wb") as f:
            layer_hex, layer_size = write_layer(root, names, synthetic, epoch, f)

        created = datetime.datetime.fromtimestamp(epoch, datetime.timezone.utc) \
            .strftime("%Y-%m-%dT%H:%M:%SZ")
        conf = {"Env": [f"{k}={v}" for k, v in sorted(env.items())],
                "Labels": labels}
        if a.workdir:
            conf["WorkingDir"] = a.workdir
        if a.cmd:
            conf["Cmd"] = a.cmd
        config = jbytes({
            "architecture": "amd64",
            "os": "linux",
            "created": created,
            "config": conf,
            "rootfs": {"type": "layers", "diff_ids": [f"sha256:{layer_hex}"]},
            "history": [{"created": created, "created_by": "script/lib/ociimage.py"}],
        })
        config_hex = hashlib.sha256(config).hexdigest()
        manifest = jbytes({
            "schemaVersion": 2,
            "mediaType": MT_MANIFEST,
            "config": {"mediaType": MT_CONFIG, "digest": f"sha256:{config_hex}",
                       "size": len(config)},
            "layers": [{"mediaType": MT_LAYER, "digest": f"sha256:{layer_hex}",
                        "size": layer_size}],
        })
        manifest_hex = hashlib.sha256(manifest).hexdigest()
        index = jbytes({
            "schemaVersion": 2,
            "mediaType": MT_INDEX,
            "manifests": [{
                "mediaType": MT_MANIFEST,
                "digest": f"sha256:{manifest_hex}",
                "size": len(manifest),
                "annotations": {"io.containerd.image.name": a.name,
                                "org.opencontainers.image.ref.name": tag},
            }],
        })
        docker = jbytes([{"Config": f"blobs/sha256/{config_hex}",
                          "RepoTags": [a.name],
                          "Layers": [f"blobs/sha256/{layer_hex}"]}])
        files = {
            f"blobs/sha256/{config_hex}": config,
            f"blobs/sha256/{manifest_hex}": manifest,
            f"blobs/sha256/{layer_hex}": None,
            "index.json": index,
            "manifest.json": docker,
            "oci-layout": jbytes({"imageLayoutVersion": "1.0.0"}),
        }

        tmp = a.out + ".new"
        with open(tmp, "wb") as out:
            xz = subprocess.Popen(XZ, stdin=subprocess.PIPE, stdout=out)
            try:
                with tarfile.open(fileobj=Sink(xz.stdin), mode="w",
                                  format=tarfile.GNU_FORMAT) as tar:
                    for d in ("blobs", "blobs/sha256"):
                        ti = tarfile.TarInfo(d)
                        ti.type = tarfile.DIRTYPE
                        ti.mode = 0o755
                        tar.addfile(normalise(ti, epoch))
                    for n in sorted(files):
                        ti = normalise(tarfile.TarInfo(n), epoch)
                        ti.mode = 0o644
                        if files[n] is None:
                            ti.size = layer_size
                            with open(scratch, "rb") as src:
                                tar.addfile(ti, src)
                        else:
                            ti.size = len(files[n])
                            tar.addfile(ti, io.BytesIO(files[n]))
            finally:
                xz.stdin.close()
                rc = xz.wait()
        if rc != 0:
            raise Fail(f"xz exited {rc}")
        os.replace(tmp, a.out)
    finally:
        for f in (scratch, a.out + ".new"):
            if os.path.exists(f):
                os.unlink(f)
    nfiles = sum(1 for n in names if n not in synthetic)
    print(f"ociimage: {a.out}: {a.name}, {nfiles} entries, layer "
          f"{layer_size} bytes sha256:{layer_hex}")


def main():
    ap = argparse.ArgumentParser(description="a container image from a list of files")
    ap.add_argument("--root", required=True)
    ap.add_argument("--list", required=True)
    ap.add_argument("--name", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--epoch", type=int)
    ap.add_argument("--label", action="append", default=[])
    ap.add_argument("--env", action="append", default=[])
    ap.add_argument("--workdir")
    ap.add_argument("--cmd", action="append", default=[])
    ap.add_argument("--dir", action="append", default=[])
    a = ap.parse_args()
    try:
        build(a)
    except (Fail, OSError) as e:
        print(f"ociimage: {e}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
