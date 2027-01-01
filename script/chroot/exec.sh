#!/bin/bash

# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   KD's Homebrew Linux Distro
# ---------------------------------

set -e

if [ "$EUID" -ne 0 ]; then
    echo "Error: This script must be run as root (or with sudo) for chroot execution."
    exit 1
fi

# Every entry runs in its own private mount namespace. Each has its own /proc,
# /dev, /sys, /tmp, /run and repository binds: nothing it mounts is visible to
# a concurrent entry or to the container, and all of it disappears with the
# entry's last process, so there is nothing to unmount and nothing a killed
# run can leave behind. Concurrent entries are safe for that reason alone.
# KDOS_CHROOT_NS marks the re-executed copy; it is not forwarded into the
# chroot.
if [ -z "${KDOS_CHROOT_NS:-}" ]; then
    KDOS_CHROOT_NS=1 exec unshare --mount --propagation private -- bash "$0" "$@"
fi

# The repository root is two levels above this file, script/chroot/.
SCRIPT_DIR="$(readlink -f "$0")"
SCRIPT_DIR="${SCRIPT_DIR%/*}"
REPO_ROOT="${SCRIPT_DIR%/*/*}"
CHROOT_DIR="$REPO_ROOT/build/fs"

if [ ! -d "$CHROOT_DIR" ]; then
    echo "Error: Chroot directory $CHROOT_DIR does not exist"
    exit 1
fi

# Diagnostics go to a file, never to stdout/stderr: the orchestrator parses the output
# of commands run through this wrapper (kpkgdepends prints the install order
# and nothing else), so a stray message here becomes a bogus package name.
MOUNT_LOG="$REPO_ROOT/build/logs/chroot.log"
log_mount() {
    mkdir -p "${MOUNT_LOG%/*}" 2>/dev/null || return 0
    printf '%(%Y-%m-%d %H:%M:%S)T %s\n' -1 "$*" >> "$MOUNT_LOG" 2>/dev/null || true
}

# THE BASE IMAGE IS MADE FROM A STAGE, NEVER FROM build/fs ITSELF. build/fs
# keeps every package the build installed: the next build continues from it
# and the binhost is made from it. Under KDOS_IMAGE=base (the default) every
# 70_image step from $STAGE_FIRST on runs in an overlay over it: the lower
# layer build/fs, read and never written; the upper build/image-upper, which
# receives every change those steps make, the packages 017_stage.sh removes
# included; the merged view build/image-root, which becomes this entry's
# root and which 110_iso.sh squashes. The overlay is mounted in this entry's
# own namespace like every other mount here, so each step mounts it again
# over the same upper and sees what the steps before it left.
# $STAGE_FIRST starts from an empty upper; a later step whose stage was never
# made (build/image-stage.ok absent: 017 did not finish since its last start)
# is refused, since it would squash a tree nobody trimmed. KDOS_IMAGE=full
# runs every step on build/fs, as a build of every package's medium.
STAGE_FIRST=017_stage.sh
STAGE_OK="$REPO_ROOT/build/image-stage.ok"
case "${KDOS_IMAGE:=base}" in
    base|full) ;;
    *) echo "Error: KDOS_IMAGE must be base or full, got '$KDOS_IMAGE'" >&2; exit 1 ;;
esac
if [ "$KDOS_IMAGE" = base ] && [ "${1:-}" = bash ] &&
   [[ "${2:-}" == script/phases/70_image/* ]] && [[ ! "${2##*/}" < "$STAGE_FIRST" ]]; then
    UPPER="$REPO_ROOT/build/image-upper"
    WORK="$REPO_ROOT/build/image-work"
    MERGED="$REPO_ROOT/build/image-root"
    if [ "${2##*/}" = "$STAGE_FIRST" ]; then
        rm -f "$STAGE_OK"
        rm -rf "$UPPER" "$WORK"
    elif [ ! -f "$STAGE_OK" ]; then
        echo "Error: ${2##*/} runs in the image stage, and $STAGE_FIRST has not made it;" >&2
        echo "       run 70_image from $STAGE_FIRST, or build with KDOS_IMAGE=full" >&2
        exit 1
    fi
    mkdir -p "$UPPER" "$WORK" "$MERGED"
    mount -t overlay overlay \
        -o "lowerdir=$CHROOT_DIR,upperdir=$UPPER,workdir=$WORK" "$MERGED"
    log_mount "image stage: ${2##*/} in $MERGED over $CHROOT_DIR"
    CHROOT_DIR=$MERGED
fi

mkdir -p "$CHROOT_DIR"/{dev,proc,sys,tmp,run,ports,kdos}

# The build's HOME, a scratch directory and not /root: every tool's dotfiles,
# caches and registries land here, under var/tmp, which the snapshots leave out
# and 70_image neither squashes nor ships. On disk rather than in the per-entry
# /tmp, because a Go or Rust build caches gigabytes under it.
mkdir -p "$CHROOT_DIR/var"
[ -d "$CHROOT_DIR/var/tmp" ] || mkdir -m 1777 "$CHROOT_DIR/var/tmp"
[ -d "$CHROOT_DIR/var/tmp/kdos-home" ] || mkdir -m 0700 "$CHROOT_DIR/var/tmp/kdos-home"

# Virtual filesystems. The namespace is fresh, so every mount is made
# unconditionally: none of them can already be there.
mount --bind /dev "$CHROOT_DIR/dev"
mount -t proc proc "$CHROOT_DIR/proc"
mount -t sysfs sysfs "$CHROOT_DIR/sys"
# The cgroup tree, read-only, over the fresh sysfs's empty /sys/fs/cgroup.
# cargo and go size themselves from cpu.max through it; without it they
# see every host thread whatever --cpus cap the container runs under. The bind
# and the remount are two steps because busybox mount ignores ro on a bind.
if [ -d /sys/fs/cgroup ]; then
    if mount --bind /sys/fs/cgroup "$CHROOT_DIR/sys/fs/cgroup"; then
        mount -o remount,bind,ro "$CHROOT_DIR/sys/fs/cgroup" \
            || { umount "$CHROOT_DIR/sys/fs/cgroup"; log_mount "warning: cgroup tree not mounted: no read-only bind"; }
    else
        log_mount "warning: cgroup tree not mounted"
    fi
fi
mount -t tmpfs tmpfs "$CHROOT_DIR/tmp"
mount -t tmpfs tmpfs "$CHROOT_DIR/run"

# Mount repository and ports
mount --bind "$REPO_ROOT" "$CHROOT_DIR/kdos"
mkdir -p "$CHROOT_DIR"/kdos/{build,script,src,fs,docs}
mount --bind "$REPO_ROOT/build" "$CHROOT_DIR/kdos/build"
mount --bind "$REPO_ROOT/ports" "$CHROOT_DIR/ports"

# Explicitly mount sub-mounts that might be hidden by the main bind mount
mount --bind "$REPO_ROOT/script" "$CHROOT_DIR/kdos/script"
mount --bind "$REPO_ROOT/src" "$CHROOT_DIR/kdos/src"
# fs/ too: a medium that carries the sources copies the overlay from here, and
# without the bind /kdos/fs is the container's empty mount point.
mount --bind "$REPO_ROOT/fs" "$CHROOT_DIR/kdos/fs"
# docs/ read-only: the kdos-doc port renders docs/kdos from it through its
# `kdos` and `screenshots` links, kdos-kfs renders docs/kfs through its `docs`
# link, and a build has no business writing either book. Without the bind
# /kdos/docs is the container's empty mount point and both ports fail.
# kdos-kfs also reads the recipes at /kdos/ports, bound below with testing/.
if [ -d "$REPO_ROOT/docs" ]; then
    mount --bind "$REPO_ROOT/docs" "$CHROOT_DIR/kdos/docs"
    mount -o remount,bind,ro "$CHROOT_DIR/kdos/docs" \
        || log_mount "warning: docs bound read-write: no read-only remount"
fi
# testing/ read-only and ports/ again under /kdos: 70_image's 087_gates.sh runs
# testing/linkcheck.py and its siblings from /kdos, and they read the recipes
# at /kdos/ports. Without the binds both are the container's empty mount
# points and the gate fails every image.
if [ -d "$REPO_ROOT/testing" ]; then
    mkdir -p "$CHROOT_DIR/kdos/testing" "$CHROOT_DIR/kdos/ports"
    mount --bind "$REPO_ROOT/testing" "$CHROOT_DIR/kdos/testing"
    mount -o remount,bind,ro "$CHROOT_DIR/kdos/testing" \
        || log_mount "warning: testing bound read-write: no read-only remount"
    mount --bind "$REPO_ROOT/ports" "$CHROOT_DIR/kdos/ports"
fi
# The Makefile and the Dockerfile read-only: kdos-kfs renders Part I of KDOS
# from Scratch from /kdos, and that part shows lines of both; 110_iso.sh
# copies both onto a medium that carries the sources. Without the binds each
# is the container's empty mount point, and the book prints "not in this tree"
# where the listing goes. A file the container lacks is skipped.
for _f in Makefile Dockerfile; do
    [ -f "$REPO_ROOT/$_f" ] && [ -e "$CHROOT_DIR/kdos/$_f" ] || continue
    mount --bind "$REPO_ROOT/$_f" "$CHROOT_DIR/kdos/$_f"
    mount -o remount,bind,ro "$CHROOT_DIR/kdos/$_f" \
        || log_mount "warning: $_f bound read-write: no read-only remount"
done

# AT LEAST 4096 OPEN FILES, soft and hard. QtWebEngine's configure writes a
# linker wrapper that runs `ulimit -n 4096` before its bfd link, and that call
# fails, and the link with it, when the hard limit is lower. Root may raise
# the hard limit; a limit already at or above 4096 is left alone.
_nofile=$(ulimit -Hn)
if [ "$_nofile" != unlimited ] && [ "$_nofile" -lt 4096 ]; then
    ulimit -Hn 4096 2>/dev/null || log_mount "warning: hard open-files limit stays at $_nofile"
fi
_nofile=$(ulimit -Sn)
if [ "$_nofile" != unlimited ] && [ "$_nofile" -lt 4096 ]; then
    ulimit -Sn 4096 2>/dev/null || log_mount "warning: soft open-files limit stays at $_nofile"
fi

case "${KDOS_PKG_STORE:-0}" in
    1)     _store=/kdos/build/pkgstore; _store_check=0 ;;
    check) _store=/kdos/build/pkgstore; _store_check=1 ;;
    *)     _store=; _store_check=0 ;;
esac

_release=
[ "${KDOS_GIT_DIRTY:-0}" = 0 ] && _release=${KDOS_GIT_TAG:-}

# Execute command inside chroot, from /kdos so relative paths hold, with an
# environment cleared by `env -i` down to HOME, TERM, PATH and the variables
# named on that line.
#
# EVERY BUILD KNOB HAS TO BE NAMED ON THAT LINE: `env -i` clears the
# environment, so a variable the Makefile passes into the container reaches
# every step that runs on the HOST and none that runs in the chroot — a
# `make build KDOS_ISO_SOURCES=1` that arrives here unnamed produces an
# ordinary stick and says nothing about why. What each forwarded one is:
#   KDOS_REPLAY        the developer picked this step deliberately, so
#                      mark-file guards ("already built, exit 0") stand down
#   KDOS_JOBS          the job count; empty lets common.env compute it inside
#                      the chroot the way it does on the host
#   KDOS_ISO_SOURCES,  opt-in packaging, read by 70_image
#   KDOS_ISO_OFFLINE,
#   KDOS_PACK_KDOS,
#   KDOS_MAKE_BINHOST,
#   KDOS_SDK_IMAGE
#   KDOS_ISO_COMP,     system.sfs codec and block size, read by
#   KDOS_ISO_BLOCK     70_image/110_iso.sh; empty is the release default there
#   KDOS_ISO_MAX,      the release size gate in 70_image/110_iso.sh: the
#   KDOS_ISO_GATE      largest ISO in bytes, and 1 to enforce it on a base
#                      image or 0 for a developer one; unset, the limit is
#                      2,040 MiB and the gate is on
#   KDOS_ISO_SOURCES_MAX the largest KDOS_ISO_SOURCES=1 image in bytes, which
#                      KDOS_ISO_MAX does not gate; unset or 0, none
#   KDOS_IMAGE         base or full: read here first, to choose the stage
#                      above, and by 70_image/017_stage.sh, which does
#                      nothing under full
#   KDOS_CCACHE        1 (the default) caches CMake compiles in build/ccache;
#                      0 turns the cache off, read by script/env/chroot.env
#   KPKG_KEEP_CACHE    KDOS_MAKE_BINHOST again, so every chroot `kpkg install`
#                      keeps the package it built for 70_image to index
#   KDOS_PKG_STORE,    the package store: 0 (the default) off, 1 on, check
#   KDOS_PKG_STORE_MAX builds every hit and compares; the cap 70_image's
#                      015_pkgstore.sh evicts down to
#   KPKG_STORE,        what kpkg reads: the store directory, empty when off,
#   KPKG_STORE_CHECK   and 1 for check mode
#   KPKG_STORE_SALT    set by kdosbuild on the host: the hash of what the
#                      bootstrap phases built the chroot from
#   KDOS_GIT_COMMIT,   the commit the tree was built from, whether it had
#   KDOS_GIT_DIRTY,    unrecorded changes, and the commit's date; read by
#   KDOS_GIT_DATE      70_image/045_identity.sh into /etc/os-release
#   KDOS_GIT_TIME      the commit's time in Unix seconds, which
#                      70_image/105_ports.sh stamps into /ports/TREE
#   KDOS_GIT_TAG,      the release tag on the commit itself, empty when it
#   KDOS_GIT_RELEASE   has none, and that tag again only when the checkout
#                      is clean, set here: a dirty tree's packages are not
#                      the release's. 70_image/105_ports.sh stamps
#                      KDOS_GIT_RELEASE into /ports/TREE and 010_binhost.sh
#                      into the binhost index as `version`, the one name
#                      `kdos update` matches the two by; empty, both name
#                      the commit. 70_image/045_identity.sh stops the build
#                      when KDOS_GIT_RELEASE without its v is not
#                      /etc/os-release's VERSION_ID
#
# /usr/local/bin is LAST, unlike fs/etc/profile which puts it first. Our own
# tools install there — kdos, kdos-appbox — and 70_image calls kdos-appbox
# by name: leave it off and `kdos-appbox genlaunchers` in 030_launchers.sh is not
# on $PATH, that step's own guard reports it as not installed and exits 0, and
# the image ships launchers for packs it does not carry. LAST rather than
# first, so a /usr/local/bin binary cannot shadow a /usr/bin one during a
# port's configure, a failure much harder to see than a missing tool.
#
# /usr/bin comes before /bin. /bin is a link to usr/bin, but CMake turns each
# PATH entry into a search prefix: with /bin first it finds a package's CMake
# config under /lib/cmake, and a config that computes its prefix from its own
# location (harfbuzz, Qt) then answers / and points at //include and //share.
exec chroot "$CHROOT_DIR" /usr/bin/env -i \
    HOME=/var/tmp/kdos-home \
    TERM="$TERM" \
    KDOS_REPLAY="${KDOS_REPLAY:-0}" \
    KDOS_JOBS="${KDOS_JOBS:-}" \
    KDOS_ISO_SOURCES="${KDOS_ISO_SOURCES:-0}" \
    KDOS_ISO_OFFLINE="${KDOS_ISO_OFFLINE:-0}" \
    KDOS_PACK_KDOS="${KDOS_PACK_KDOS:-0}" \
    KDOS_MAKE_BINHOST="${KDOS_MAKE_BINHOST:-0}" \
    KDOS_SDK_IMAGE="${KDOS_SDK_IMAGE:-0}" \
    KDOS_ISO_COMP="${KDOS_ISO_COMP:-}" \
    KDOS_ISO_BLOCK="${KDOS_ISO_BLOCK:-}" \
    KDOS_ISO_MAX="${KDOS_ISO_MAX:-}" \
    KDOS_ISO_GATE="${KDOS_ISO_GATE:-1}" \
    KDOS_ISO_SOURCES_MAX="${KDOS_ISO_SOURCES_MAX:-0}" \
    KDOS_IMAGE="$KDOS_IMAGE" \
    KDOS_CCACHE="${KDOS_CCACHE:-1}" \
    KPKG_KEEP_CACHE="${KDOS_MAKE_BINHOST:-0}" \
    KDOS_PKG_STORE="${KDOS_PKG_STORE:-0}" \
    KDOS_PKG_STORE_MAX="${KDOS_PKG_STORE_MAX:-60G}" \
    KPKG_STORE="$_store" \
    KPKG_STORE_CHECK="$_store_check" \
    KPKG_STORE_SALT="${KPKG_STORE_SALT:-}" \
    KDOS_GIT_COMMIT="${KDOS_GIT_COMMIT:-}" \
    KDOS_GIT_DIRTY="${KDOS_GIT_DIRTY:-0}" \
    KDOS_GIT_DATE="${KDOS_GIT_DATE:-}" \
    KDOS_GIT_TIME="${KDOS_GIT_TIME:-}" \
    KDOS_GIT_TAG="${KDOS_GIT_TAG:-}" \
    KDOS_GIT_RELEASE="$_release" \
    PATH=/usr/bin:/usr/sbin:/bin:/sbin:/usr/local/bin \
    /bin/bash -c "cd /kdos && exec \"\$@\"" -- "$@"
