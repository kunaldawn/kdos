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
source script/phases/10_bootstrap/phase.env
source script/lib/port.sh

mkdir -pv $SYSROOT/{etc,var,tmp,root,home,run,dev,proc,sys}
mkdir -pv $SYSROOT/usr/{bin,lib,sbin,include,share,local}
mkdir -pv $SYSROOT/var/{empty,lib,log,local,tmp}
mkdir -pv $SYSROOT/var/local/log
# 1777 on both: rootless podman/skopeo stage pulled image layers in /var/tmp.
chmod 1777 $SYSROOT/tmp $SYSROOT/var/tmp

# /var/run must be a link to /run.
#
# `sd_bus_open_system()` in basu defaults to
# `unix:path=/var/run/dbus/system_bus_socket`, and other upstream code carries
# the same /var/run path compiled in. dbus-daemon listens on
# /run/dbus/system_bus_socket, so with /var/run a real empty directory every
# sd-bus client on this machine fails to reach the system bus, and reports
# NetworkManager or bluetoothd unreachable while both are running. The link serves every such client at
# once. /var/lock is a link to /run/lock for the same reason.
# A directory left by an earlier build has to go first: `ln -sfT` refuses to
# replace one. This is the build tree, never a running system, so there is no
# runtime state under it to lose.
mkdir -pv $SYSROOT/run/lock
# An `if`, not an `&&` chain: this script runs under `set -e`, and a chain
# whose FIRST test is false returns non-zero and takes the whole build with it.
for d in run lock; do
	if [ -d "$SYSROOT/var/$d" ] && [ ! -L "$SYSROOT/var/$d" ]; then
		rm -rf "$SYSROOT/var/$d"
	fi
done
ln -svfT ../run "$SYSROOT/var/run"
ln -svfT ../run/lock "$SYSROOT/var/lock"

cd $SYSROOT

# merged /usr
#
# -T on every one: without it a second pass over a tree that already has the
# links dereferences them and writes the new link INSIDE the target — /usr/bin/bin,
# /usr/lib/lib — dangling and owned by no package, so the orphan sweep, which works
# from the kpkg database, steps over them and they ship in system.sfs. A second pass is
# ordinary: a partial 10_bootstrap snapshot resume, or `--steps 10_bootstrap:000_file_system.sh`.
ln -svfT usr/bin bin
ln -svfT usr/sbin sbin
ln -svfT usr/lib lib
ln -svfT usr/lib64 lib64

cd $WORKSPACE

# Copy the fs/ overlay into the rootfs.
#
# /etc/{passwd,group,shadow} are merged rather than overwritten. Package
# postinstalls add service users (polkitd, geoclue, avahi, ...) long after
# this step runs, so re-running the overlay sync on an existing tree — which is
# exactly what the build plan's step picker is for — would otherwise delete
# them and quietly break the daemons that run as them. Repo entries win; entries that
# exist only in the tree are appended back.
ACCOUNT_FILES="passwd group shadow"
EXTRA_DIR=$(mktemp -d)

for account in $ACCOUNT_FILES; do
    src="$WORKSPACE/fs/etc/$account"
    dst="$SYSROOT/etc/$account"
    if [ -f "$src" ] && [ -f "$dst" ]; then
        awk -F: 'NR==FNR { seen[$1]=1; next } !($1 in seen)' "$src" "$dst" \
            > "$EXTRA_DIR/$account"
    fi
done

# A file DELETED from fs/ has to disappear from the tree too. cp -r overwrites
# but never removes, so a path dropped from fs/ would stay in the tree, owned
# by nothing, and ship in every image built from it. So: remember what fs/
# provided last time, and on the next sync delete every remembered path that
# fs/ no longer provides.
#
# Only paths this manifest lists are deleted, and the sweep does not consult the
# package database: a file a package installed over one of them still goes.
# The manifest is rewritten AFTER the copy, from fs/ itself. A link is provided even
# when its target is not in fs/ (etc/mtab points into /proc), hence -e OR -L.
MANIFEST="$SYSROOT/var/lib/kdos/fs-manifest"
if [ -f "$MANIFEST" ]; then
    while IFS= read -r rel; do
        [ -n "$rel" ] || continue
        [ -e "$WORKSPACE/fs/$rel" ] || [ -L "$WORKSPACE/fs/$rel" ] && continue
        if [ -f "$SYSROOT/$rel" ] || [ -L "$SYSROOT/$rel" ]; then
            echo "removing $rel (no longer in fs/)"
            rm -f "$SYSROOT/$rel"
        fi
    done < "$MANIFEST"
fi

# fs/usr/lib64 is a link to lib, so gcc's runtime and every lib64 default
# land in /usr/lib. cp cannot replace a real directory with a link, so a tree
# whose usr/lib64 is still a directory keeps it and the copy fails there; the
# link reaches such a tree when it is rebuilt from empty. On such a tree any
# failure of the whole cp is tolerated, not only that one, so an unrelated copy
# error passes silently there.
LIB64_DIR=0
if [ -d "$SYSROOT/usr/lib64" ] && [ ! -L "$SYSROOT/usr/lib64" ]; then
    echo "fs: usr/lib64 is a directory in this tree; the link to lib needs an empty tree" >&2
    LIB64_DIR=1
fi
if ! cp -r $WORKSPACE/fs/* $SYSROOT/; then
    [ "$LIB64_DIR" = 1 ] || exit 1
fi

# KDOS's own licence, the repository's MIT text. kpkg builds every package of
# our own with usr/share/licenses/<name>/LICENSE as a link to ../kdos/LICENSE
# (src/system/kdos-kpkg/prune.c), so the text is on every root from this step
# on, the image's and every machine's installed from it, and those links
# resolve; without it each one dangles and 087_gates.sh's entrycheck stops the
# image. No package owns the text, and testing/unowned.py subtracts it.
install -Dm644 "$WORKSPACE/LICENSE" "$SYSROOT/usr/share/licenses/kdos/LICENSE"

# cp overwrites CONTENT and keeps the DESTINATION's mode, so on its own a
# permission change in fs/ does not reach a tree that has been synced before.
# That is not cosmetic: rcS runs `[ -x "$_script" ] || continue`, so an init
# script left at 644 is skipped at boot and nothing says so. Replay the
# execute bit — 755/644 is exactly what cp itself produces for a NEW file
# under the umask this build runs with, so a first sync and a re-sync agree.
# Regular files only: chmod follows a symlink.
( cd "$WORKSPACE/fs" && find . -type f ) | while IFS= read -r rel; do
    rel="${rel#./}"
    [ -f "$SYSROOT/$rel" ] || continue
    if [ -x "$WORKSPACE/fs/$rel" ]; then
        chmod 755 "$SYSROOT/$rel"
    else
        chmod 644 "$SYSROOT/$rel"
    fi
done

# THE FILES 644 IS WRONG FOR, AND GIT CANNOT SAY SO.
#
# git records one permission bit — executable or not — so a file in fs/ has no
# way to carry a mode narrower than 644, and the replay above hands every
# non-executable file exactly that. For nearly everything under fs/ that is
# correct. For a password database it is not: /etc/shadow at 644 is every
# hash on the machine readable by every account on it.
#
# THIS IS WHAT pam_unix's `unix_chkpwd` EXISTS FOR. It is setuid root so that
# the lock screen never opens the shadow file itself; a world-readable shadow
# makes that setuid bit decoration and hands the hashes out anyway.
#
# OWNERSHIP TOO, AND FOR THE SAME REASON. git records no owner at all, so a
# file that must belong to root belongs to whoever ran the build until
# something says otherwise. `/etc/polkit-1/rules.d` is the sharp case: polkitd
# reads every rule it finds there with no ownership or mode check, so a
# directory writable by the desktop user is that user granting themselves
# whatever they like — and the whole point of the rules file is that it is a
# short, reviewed list.
#
# udevd IS THE SHARPER CASE OF THE SAME THING, because it needs no service to
# be up: it reads every file in /etc/udev/rules.d with no ownership check and
# runs every RUN+= as root, so a rules directory the desktop user can write is
# that user executing arbitrary code as root on the next uevent.
#
# A PATH ENDING IN `/` MEANS THE DIRECTORY AND EVERYTHING UNDER IT, which is
# what rules.d needs and a file list cannot give: ports install rules there in
# the package phases, long after this runs, and naming them here would be a list that goes
# stale the next time a port is added.
#
# A path here that fs/ does not carry is a mistake worth hearing about, not a
# line to skip in silence — the whole point is that these modes cannot be
# expressed where the file lives.
while read -r rel mode owner; do
    [ -n "$rel" ] || continue
    if [ ! -e "$SYSROOT/${rel%/}" ]; then
        echo "fs modes: $rel is not on the image" >&2
        continue
    fi
    case "$rel" in
    */)
        find "$SYSROOT/${rel%/}" -type d -exec chmod 755 {} +
        find "$SYSROOT/${rel%/}" -type f -exec chmod "$mode" {} +
        [ -n "$owner" ] && chown -R "$owner" "$SYSROOT/${rel%/}"
        ;;
    *)
        chmod "$mode" "$SYSROOT/$rel"
        [ -n "$owner" ] && chown "$owner" "$SYSROOT/$rel"
        ;;
    esac
done <<'FSMODES'
etc/shadow 600 0:0
etc/polkit-1/rules.d 755 0:0
etc/polkit-1/rules.d/50-kdos.rules 644 0:0
etc/udev/rules.d/ 644 0:0
FSMODES

mkdir -p "$(dirname "$MANIFEST")"
# POSIX find only, no -printf: this runs on the build container's userland,
# and a find without the GNU extension writes an EMPTY manifest, which
# protects nothing.
( cd "$WORKSPACE/fs" && find . \( -type f -o -type l \) ) \
    | sed 's|^\./||' | sort > "$MANIFEST"
echo "fs manifest: $(wc -l < "$MANIFEST") paths"

for account in $ACCOUNT_FILES; do
    extra="$EXTRA_DIR/$account"
    [ -s "$extra" ] || continue
    cat "$extra" >> "$SYSROOT/etc/$account"
    echo "kept $(wc -l < "$extra") runtime-added entry(ies) in /etc/$account:" \
         "$(cut -d: -f1 "$extra" | tr '\n' ' ')"
done

rm -rf "$EXTRA_DIR"
