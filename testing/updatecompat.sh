#!/bin/bash
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   testing/updatecompat.sh — the v0.3 client against a release candidate
#
#   testing/updatecompat.sh [--ref DIR] [--work DIR] [--root-time T]
#                           [--trust DIR] [CANDIDATE]
#
#   CANDIDATE  the three update lanes testing/rclanes.sh writes, build/rc by
#              default: tree/ (kdos-ports.tar.xz and its .sig), binhost/ (a
#              binhost with its kdos-update.idx) and image/ (what
#              script/release-image.sh writes). With none named and no
#              build/rc the check says so and exits 0 when the recipes
#              pass ports/holds-v0.3 and ports/kept-v0.4; a CANDIDATE named
#              that is no directory is a usage error.
#   --ref      the published v0.3 artefacts: kdos-v0.3.iso and
#              binhost/PACKAGES with the package files beside it, the first
#              two taken only when their SHA-256 is the published one. Default
#              $KDOS_V03_REF, else ~/.cache/kdos-portwork/v0.3-artefacts;
#              an ISO not found there is looked for at
#              build/iso-build/kdos.iso and a PACKAGES at build/binhost.
#   --work     scratch, emptied first; $KDOS_UPDATECOMPAT_WORK, else
#              build/updatecompat. A slot unpacked from the image lands
#              here, several GiB.
#   --root-time  the v0.3 root's TREE_TIME, in Unix seconds, in place of
#              its own: a v0.3 machine is offered only an image newer than
#              that, so the check runs against v0.3's own published files
#              (its own proof) only with an earlier time.
#   --trust    a directory of .pub keys the v0.3 machine also trusts, for
#              lanes signed with a test key (testing/rclanes.sh --key): the
#              client then reads them through, and the signature checks
#              still fail, since no v0.3 machine holds such a key.
#
# EVERY v0.3 MACHINE RUNS v0.3's CODE ON THE NEXT RELEASE'S FILES, and no
# update can change that code before it has read them. So the reader here is
# v0.3's, compiled from `git archive v0.3 src` with this host's compiler, and
# the machine is v0.3's: /etc, /ports, the package database and the zstd,
# xz and Limine of the published ISO's system.sfs, unpacked into a sysroot
# whose world set names every package v0.3's binhost published. The client
# is pointed at the candidate with KDOS_UPDATE_TREE, KDOS_UPDATE_BINHOST and
# KDOS_UPDATE_IMAGE and reads it as a machine reads a directory on a stick.
# An /etc/kdos/update.conf on this host would be read before those
# variables, so the check refuses to run beside one.
#
# What it asserts, each a FAIL line naming what a v0.3 machine would meet:
#   - `kdos update fetch` takes the tree, the binhost and the image, and the
#     sysroot's /ports then holds the candidate's commit. fetch refuses to
#     run unless it is root; fakeroot gives it that, and nothing it does
#     here needs more than this user's files;
#   - the build-config hash: v0.3 judges a package by the hash its index's
#     own header names, so the candidate may be built under another config
#     than v0.3 was, but under one: every B: in the candidate's PACKAGES is
#     the header's, and the candidate root's /etc/kdos/chroot.env makes the
#     same. A second value refuses the packages that carry it;
#   - every signature line is by ccb53bac7fdba3cd or 68d153e8bd271d30, the
#     tree's by the first, and each verifies against the sysroot's rings;
#   - every index line fits relidx.c's limits and a GitHub asset: release
#     at most 47 characters, asset at most 255, any file under 2 GiB, an
#     image part at most 1,900 MiB (image.c fills every part but the last
#     to exactly that), the image lane one release of 1,000;
#   - the tree's RELEASE is at most 16 KiB;
#   - `kdos image verify` passes against the v0.3 keys, and every bundle
#     decodes with the v0.3 root's own zstd to a `kdos-objects 1` stream;
#   - `kdos update check --json` offers lane `image`, and
#     `kdos update apply --dry-run --image` covers the whole world set from
#     the candidate binhost under its own B: and v0.3's recipe hash;
#   - `kdos image unpack` writes the slot with the v0.3 zstd, and v0.3's
#     kpkg runs `check --all --brief --log --root <slot>` on it and exits 0;
#   - the candidate's own kpkg, run from the slot through the slot's loader,
#     takes the five argument vectors v0.3's update.c gives it: `fetch
#     --size P` printing `<file> <bytes>`, `fetch P`, `binhost --root R
#     <cache> P`, `remove P` and `install -f`, the last only as far as its
#     argument parsing, since a source build needs the slot's chroot. P is
#     `which`, or $KDOS_UPDATECOMPAT_PORT; its source is served from
#     ports/.srccache ($KDOS_SRCCACHE) as an archive disk;
#   - the boot menu: Limine 12.9.0's command-line tool has no configuration
#     parser, so the menu the candidate's kdos-bootctl writes is proved on a
#     v0.3 ESP only by a boot. Here every option name and line form it writes
#     on a fixture ESP must be one v0.3's kdos-bootctl writes there;
#   - one-slot continuity: a machine with one slot updates from the binhost
#     package by package and takes a package only when its version or
#     release moved, so every package at the same version and release in
#     v0.3's PACKAGES and the candidate's keeps its v0.3 build. Each ELF file
#     of that build (the package from $REF/binhost or binhost-superseded)
#     must find every DT_NEEDED soname in the candidate's root (build/fs,
#     where every port is installed, or $KDOS_UPDATECOMPAT_ROOT) or in the
#     package itself; a soname that is gone needs the consumer's `release`
#     raised. An ELF file of that build that binds Qt's private API (a
#     Qt_6_PRIVATE_API version reference) fails too when the candidate's
#     qt6-qtbase is at another version than v0.3's: that API carries no
#     compatibility promise from one Qt release to the next, and nothing
#     checks it at load time;
#   - /etc in a slot: the ISO's usr/share/kdos/etc-pristine/image names
#     each file with the bytes the ISO's /etc holds; v0.3's `kdos image
#     carry` from the unedited v0.3 root into a copy of the slot's /etc,
#     then the candidate's own `kdos-bootctl settle` over it, leaves no
#     .kdos-new beside a file holding v0.3's bytes, and os-release the
#     candidate's;
#   - a service switched on: v0.3's carry leaves the marker that keeps the
#     SSH server off in the slot, and the candidate's `kdos-bootctl
#     carry-services` on the slot's trial boot deletes it. mount and umount
#     are stand-ins, so the mount itself is proved only by a boot;
#   - /etc on a machine with one slot: v0.3's apply brings kdos-kpkg and
#     kdos-base-files in with kdos-tools, whose version or release has moved
#     and which depends on both, and v0.3's kpkg installs the two into a copy
#     of the v0.3 root's /etc and package database: every file that still
#     holds v0.3's default takes the candidate's, an edited one stays with
#     the default beside it, an SSH server switched on stays on, and
#     os-release is the candidate's;
#   - accounts: every account the ISO's /etc/passwd and /etc/group name
#     has the same number in the slot's, and an account only the slot has
#     takes no number of the ISO's; after v0.3's carry, which merges the two
#     by name, no number names two accounts, and every owner and group
#     other than root in the image manifest names the same account as in
#     the slot's own files. The carry keeps the machine's numbers and the
#     slot's files keep the image's, so a number that moved gives the file
#     to another account (script/lib/accounts.py compare and carried, each
#     with the slot's table for the accounts the slot's files leave out);
#   - removed accounts: the slot's account files hold no person's account
#     v0.3's image held (the live account kdos and its group) and every
#     system account of the ISO the slot's table still numbers, the ISO's
#     usr/share/kdos/accounts-pristine/image names exactly the ISO's
#     accounts, a machine that kept the live account kdos keeps it, and on
#     a machine whose installer renamed kdos to its owner's name, one
#     installed OEM (kdos dropped) and one whose owner also removed a
#     system account, neither v0.3's carry nor the candidate's own gives
#     back an account the machine removed (script/lib/accounts.py gained) or
#     names a number twice, and after either carry the candidate's settle
#     leaves every group only the slot brought, whose image line names
#     kdos, ada's and without kdos;
#   - port continuity: every package name v0.3 published is a port of the
#     candidate tree, or a line `<port> <reason>` of ports/removed-v0.4, and
#     no firmware-* port is on that list; every port of the candidate tree
#     has a stanza in the candidate's PACKAGES;
#   - files that change package: a root with one slot updates in place, and
#     v0.3's client installs there the newer version of each package the
#     root holds, every world package it lacks and every dependency either
#     lacks, over the edges a prebuilt install follows. So a file a v0.3
#     package P shipped (its package file from $REF/binhost) that the
#     candidate ships in another package Q must find Q on every v0.3 root
#     that holds P: in the v0.3 ISO's package database, in P's v0.3
#     dependency closure, or in the candidate's closure of P when P's
#     version or release moved. Otherwise P's upgrade deletes the file and
#     nothing installs it again. A dependency goes in before what needs it,
#     and v0.3's kpkg refuses a file another package owns, so Q's recipe
#     must also name P in `replaces =`. A file the candidate ships in no
#     package is upstream's to drop and passes. A dependency a package
#     gained while its version and release stayed is never installed there,
#     and is named on a `--` line.
#     v0.3's kpkg also removes every directory P's upgrade leaves out of
#     P's manifest once it is empty, without asking whether another package
#     lists it. So a directory P's v0.3 package lists and its candidate does
#     not, that a package Q lists, must hold a file of a package other than
#     P on every v0.3 root that holds P and Q; otherwise the upgrade removes
#     a directory Q's entry names and `kpkg check` fails on Q;
#   - programs v0.3's fs/ runs: kdos-base-files replaces v0.3's copy of
#     each fs/ file on a root with one slot, except one its owner edited,
#     which stays. A program a v0.3 package shipped under a bin, sbin or
#     libexec directory that no candidate package ships, and that a line of
#     v0.3's fs/ that is not a comment names, by its path or as a word of
#     its own, is gone from under such an edited file: a `--` line names it.
#     A FAIL when the candidate has no kdos-base-files, which leaves every
#     one of those files v0.3's.
#
# Before any of that, and with no candidate too, two checks of this
# checkout's recipes:
#   - the holds: every line `<port> <version> <reason>` of ports/holds-v0.3
#     names a port of this checkout (ports/core/<shelf>/<port>/ or
#     src/<area>/<port>/) whose recipe's `version =` is that version,
#     carries a reason, and is the port's only line. A line naming another
#     version is a hold the recipe has already moved past or a recipe bumped
#     without its hold dropped, and the next release would retry the wrong
#     one;
#   - the builds a one-slot machine keeps: a port at the version and release
#     v0.3's PACKAGES gives its package whose recipe hash is not that
#     stanza's E: leaves every one-slot machine v0.3's build of it, since
#     v0.3's client takes a package only when its version or release moved.
#     A port under src/ fails, and so does any other that ports/kept-v0.4
#     does not name, one `<port> <reason>` line each saying why v0.3's
#     build still serves; a line of that file for a port not in that state,
#     for a port under src/, with no reason or naming a port twice fails
#     too. The hash is kp_recipe_hash's, from script/book/kfsgen.py. With
#     no published PACKAGES found this is a `--` line.
#
# Exit 0 when everything holds, or when both of those do and there is no
# candidate; 1 on any FAIL; 2 for a usage error.
# ---------------------------------

set -uo pipefail
HERE=$PWD
cd "$(dirname "$0")/.." || exit 2
REPO=$PWD

# What v0.3 published, by hash, and what its client trusts and computes.
V03_TAG=v0.3
V03_ISO_SHA=456d5e51ab6ce6e19bcf5ca03f338b56f6e7f32787931a78e83e7319696736de
V03_PACKAGES_SHA=a5634d4ce4b213197ab1c79f9a81362ae1501a466be7f24c5dedb48550f25c6f
V03_B=af1015679c7c67365c2c9fd8e5e0b13832d7202b76cc33b99df7711d721f56cb
KEY_RELEASE=ccb53bac7fdba3cd
KEY_BINHOST=68d153e8bd271d30
# relidx.c's field limits, image.c's part size, and what GitHub stores.
REL_MAX=47
ASSET_MAX=255
ASSET_BYTES=2147483648
PART_BYTES=$((1900 << 20))
RELEASE_CAP=1000
NOTES_MAX=16384

usage() {
    sed -n '11,37p' "$0" | sed 's/^# \{0,1\}//'
    exit 2
}

# A path named on the command line or in the environment is the caller's,
# taken from the directory the check was started in; the defaults are the
# checkout's.
caller() { case $1 in /*) printf '%s\n' "$1" ;; *) printf '%s/%s\n' "$HERE" "$1" ;; esac; }
REF=$HOME/.cache/kdos-portwork/v0.3-artefacts
[ -z "${KDOS_V03_REF:-}" ] || REF=$(caller "$KDOS_V03_REF")
W=build/updatecompat
[ -z "${KDOS_UPDATECOMPAT_WORK:-}" ] || W=$(caller "$KDOS_UPDATECOMPAT_WORK")
CAND="" ROOT_TIME="" TRUST=""
while [ $# -gt 0 ]; do
    case $1 in
        --ref|--work|--trust|--root-time)
                [ $# -ge 2 ] && [ -n "$2" ] || usage ;;&
        --ref)  REF=$(caller "$2"); shift 2 ;;
        --work) W=$(caller "$2"); shift 2 ;;
        --trust) TRUST=$(caller "$2"); [ -d "$TRUST" ] || usage; TRUST=$(cd "$TRUST" && pwd); shift 2 ;;
        --root-time) ROOT_TIME=$2; [[ $ROOT_TIME =~ ^[0-9]+$ ]] || usage; shift 2 ;;
        -h|--help) usage ;;
        -*)     usage ;;
        *)      [ -z "$CAND" ] || usage; CAND=$(caller "$1"); shift ;;
    esac
done

fails=0
fail() { echo "  FAIL  $*"; fails=$((fails + 1)); }
ok() { echo "  ok    $*"; }
note() { echo "  --    $*"; }

echo "==> ports/holds-v0.3 against this checkout's recipes"
HOLDS=$REPO/ports/holds-v0.3
if [ -f "$HOLDS" ]; then
    nheld=0 lineno=0 seen=" "
    while IFS= read -r line || [ -n "$line" ]; do
        lineno=$((lineno + 1))
        read -r p v reason <<< "$line"
        case $p in ''|'#'*) continue ;; esac
        nheld=$((nheld + 1))
        case $seen in *" $p "*) fail "ports/holds-v0.3:$lineno: $p is held on an earlier line too"; continue ;; esac
        seen+="$p "
        if [ -z "$v" ] || [ -z "$reason" ]; then
            fail "ports/holds-v0.3:$lineno: $p is not <port> <version> <reason>"
            continue
        fi
        recipes=()
        for r in "$REPO"/ports/core/*/"$p"/kpkgbuild "$REPO"/src/*/"$p"/kpkgbuild; do
            [ -f "$r" ] && recipes+=("$r")
        done
        if [ ${#recipes[@]} -ne 1 ]; then
            fail "ports/holds-v0.3:$lineno: $p is ${#recipes[@]} ports of this tree, not one"
            continue
        fi
        have=$(awk '$1 == "version" && $2 == "=" { sub(/^[^=]*=[ \t]*/, ""); sub(/[ \t]+$/, ""); print; exit }' "${recipes[0]}")
        [ "$have" = "$v" ] ||
            fail "ports/holds-v0.3:$lineno: $p is held at $v, but ${recipes[0]#"$REPO"/} is version ${have:-(none)}"
    done < "$HOLDS"
    [ "$fails" != 0 ] || ok "$nheld holds, each at its recipe's version"
else
    note "no ports/holds-v0.3"
fi

echo
echo "==> builds a one-slot machine keeps, against this checkout's recipes"
# v0.3's survey() counts a package behind only when its version, or at that
# version its release, is older than the recipe's, and a machine with one
# slot updates from the binhost package by package. A package rebuilt at the
# same version and release is never taken there: the machine keeps v0.3's
# build beside everything else at the new release's.
EPKGS=""
for f in "$REF/PACKAGES" "$REF/binhost/PACKAGES" build/binhost/PACKAGES; do
    [ -f "$f" ] && [ "$(sha256sum < "$f" | cut -d' ' -f1)" = "$V03_PACKAGES_SHA" ] && { EPKGS=$f; break; }
done
if [ -z "$EPKGS" ]; then
    note "no published v0.3 PACKAGES (sha256 ${V03_PACKAGES_SHA:0:16}…) at $REF or build/binhost: the builds a one-slot machine keeps are not checked"
else
    kfails=$fails kdone="" kother=""
    while IFS= read -r l; do
        case $l in
            "F "*) fail "${l#F }" ;;
            "DONE "*) kdone=${l#DONE } ;;
            *) kother+="        $l"$'\n' ;;
        esac
    done < <(python3 -I - "$REPO" "$EPKGS" "$REPO/ports/kept-v0.4" 2>&1 <<'PY'
import glob, os, sys
repo, pk03, keptf = sys.argv[1:]
sys.path.insert(0, os.path.join(repo, "script/book"))
from kfsgen import parse_recipe, recipe_hash
old, cur, p = {}, {}, None
for line in open(pk03, encoding="utf-8", errors="replace"):
    line = line.rstrip("\n")
    if line.startswith("P:"):
        p = line[2:]
        old[p] = {}
    elif p and line[1:2] == ":":
        old[p].setdefault(line[0], line[2:])
# The repositories v0.3's kpkg.conf names, as port continuity reads them.
for a in ("ports/core/*", "src/system", "src/art", "src/desktop", "src/daemons"):
    for k in sorted(glob.glob(f"{repo}/{a}/*/kpkgbuild")):
        r = parse_recipe(k)
        d = os.path.dirname(k)
        cur[r["name"]] = (r["version"], r["release"] or "0", os.path.relpath(d, repo), d)
kept = {}
if os.path.isfile(keptf):
    for n, line in enumerate(open(keptf, encoding="utf-8"), 1):
        w = line.split(None, 1)
        if not w or w[0].startswith("#"):
            continue
        if w[0] in kept:
            print(f"F ports/kept-v0.4:{n}: {w[0]} is named on an earlier line too")
            continue
        if len(w) < 2 or not w[1].strip():
            print(f"F ports/kept-v0.4:{n}: {w[0]} is not <port> <reason>")
        kept[w[0]] = n
same = nkept = 0
seen = set()
for p, s in sorted(old.items()):
    c = cur.get(p)
    if not c or (s.get("V"), s.get("R") or "0") != c[:2]:
        continue
    same += 1
    if s.get("E") == recipe_hash(c[3]):
        continue
    seen.add(p)
    if c[2].startswith("src/"):
        print(f"F {c[2]} is at v0.3's {c[0]}-{c[1]} with another recipe: a one-slot machine keeps v0.3's build of KDOS's own code; raise its release")
    elif p not in kept:
        print(f"F {c[2]} is at v0.3's {c[0]}-{c[1]} with another recipe: a one-slot machine keeps v0.3's build; raise its release, or name it in ports/kept-v0.4 with why that build serves")
    else:
        nkept += 1
for p, n in sorted(kept.items(), key=lambda x: x[1]):
    if p in cur and cur[p][2].startswith("src/"):
        print(f"F ports/kept-v0.4:{n}: {p} is under src/, whose builds a one-slot machine always takes")
    elif p not in seen:
        print(f"F ports/kept-v0.4:{n}: {p} is not a port at v0.3's version and release with another recipe; drop the line")
print(f"DONE {same} {nkept}")
PY
)
    if [ -z "$kdone" ]; then
        printf '%s' "$kother"
        fail "the check of the builds a one-slot machine keeps did not run"
    elif [ "$fails" = "$kfails" ]; then
        set -- $kdone
        ok "of the $1 ports at v0.3's version and release, $2 keep v0.3's build with another recipe, each named in ports/kept-v0.4"
    fi
fi

if [ -z "$CAND" ]; then
    CAND=build/rc
    if [ ! -d "$CAND" ]; then
        echo
        if [ "$fails" != 0 ]; then
            echo "updatecompat: $fails FAILED against this checkout's recipes; no release candidate at $CAND"
            exit 1
        fi
        echo "updatecompat: no release candidate at $CAND (testing/rclanes.sh $CAND writes one); the v0.3 update client was not run, and this pass says nothing about it"
        exit 0
    fi
fi
[ -d "$CAND" ] || { echo "updatecompat: $CAND is not a directory" >&2; exit 2; }
CAND=$(cd "$CAND" && pwd)
echo
finish() {
    echo
    if [ "$fails" = 0 ]; then
        echo "updatecompat: the v0.3 client takes $CAND"
        exit 0
    fi
    echo "updatecompat: $fails FAILED against $CAND"
    exit 1
}
# A step that cannot run ends the check: everything after it reads what it
# would have made.
stop() { fail "$*"; finish; }

echo "==> the candidate and the v0.3 reference"
for d in tree binhost image; do
    [ -d "$CAND/$d" ] || stop "$CAND has no $d/: testing/rclanes.sh writes tree/, binhost/ and image/"
done
[ -f "$CAND/tree/kdos-ports.tar.xz" ] && [ -f "$CAND/tree/kdos-ports.tar.xz.sig" ] ||
    stop "$CAND/tree holds no kdos-ports.tar.xz and .sig"
for f in kdos-update.idx kdos-update.idx.sig PACKAGES PACKAGES.sig; do
    [ -f "$CAND/binhost/$f" ] || stop "$CAND/binhost has no $f"
done
for f in kdos-update.idx kdos-update.idx.sig kdos-image.manifest kdos-image.manifest.sig; do
    [ -f "$CAND/image/$f" ] || stop "$CAND/image has no $f"
done
[ ! -e /etc/kdos/update.conf ] ||
    stop "this host has /etc/kdos/update.conf, which the v0.3 client reads before KDOS_UPDATE_*; run the check elsewhere"
for t in ${CC:-cc} git tar xz curl sha256sum unsquashfs xorriso python3 readelf; do
    command -v "${t%% *}" >/dev/null 2>&1 || stop "$t is not installed"
done
if [ "$(id -u)" = 0 ]; then
    ASROOT=()
elif command -v fakeroot >/dev/null 2>&1; then
    ASROOT=(fakeroot)
else
    stop "kdos update fetch needs root: run this as root, or install fakeroot"
fi
git -C "$REPO" rev-parse -q --verify "refs/tags/$V03_TAG^{commit}" >/dev/null ||
    stop "this checkout has no tag $V03_TAG (git fetch --tags)"

ISO="" PKGS=""
for f in "$REF/kdos-v0.3.iso" build/iso-build/kdos.iso; do
    [ -f "$f" ] && [ "$(sha256sum < "$f" | cut -d' ' -f1)" = "$V03_ISO_SHA" ] && { ISO=$f; break; }
done
[ -n "$ISO" ] || stop "no published v0.3 ISO (sha256 ${V03_ISO_SHA:0:16}…) at $REF/kdos-v0.3.iso or build/iso-build/kdos.iso"
for f in "$REF/PACKAGES" "$REF/binhost/PACKAGES" build/binhost/PACKAGES; do
    [ -f "$f" ] && [ "$(sha256sum < "$f" | cut -d' ' -f1)" = "$V03_PACKAGES_SHA" ] && { PKGS=$f; break; }
done
[ -n "$PKGS" ] || stop "no published v0.3 PACKAGES (sha256 ${V03_PACKAGES_SHA:0:16}…) at $REF or build/binhost"
ok "v0.3 ISO $ISO and binhost index $PKGS"

if [ -e "$W" ]; then
    [ -f "$W/.updatecompat" ] || [ -z "$(ls -A "$W")" ] ||
        stop "$W is not empty and not this check's scratch; name another with --work"
    chmod -R u+rwX "$W" 2>/dev/null
    rm -rf "$W"
fi
mkdir -p "$W" || stop "cannot create $W"
W=$(cd "$W" && pwd)
: > "$W/.updatecompat"
SR=$W/sysroot
SLOT=$W/slot
BIN=$W/bin

echo
echo "==> the v0.3 client, from $V03_TAG"
mkdir -p "$W/v03" "$BIN"
git -C "$REPO" archive "$V03_TAG" src | tar -x -C "$W/v03" || stop "git archive $V03_TAG src failed"
V=$W/v03/src
L=$V/libs
# selftest.sh's two compiles, without -Werror: a newer host compiler's new
# warning about v0.3's code is not a fault of the candidate.
${CC:-cc} -O2 -std=gnu11 -D_GNU_SOURCE -w \
    -I"$L/libkbase" -I"$L/libkcolor" -I"$L/libkpkg" -I"$L/libkxdg" -I"$L/libkproc" \
    -I"$L/libksig" -I"$L/libkpack" -I"$L/libkbuild" -I"$V/system/kdos-tools" \
    -o "$BIN/kdos-tools" "$V"/system/kdos-tools/*.c "$L"/libkbase/*.c "$L"/libkcolor/*.c \
    "$L"/libkpkg/*.c "$L"/libkxdg/*.c "$L"/libkproc/*.c "$L"/libksig/*.c \
    "$L"/libksig/monocypher/*.c "$L"/libkpack/*.c "$L"/libkbuild/kb_json.c -ldl ||
    stop "v0.3's kdos-tools does not compile here"
${CC:-cc} -O2 -std=gnu11 -D_GNU_SOURCE -w \
    -I"$L/libkbase" -I"$L/libkpkg" -I"$L/libksig" -I"$V/system/kdos-kpkg" \
    -o "$BIN/kdos-kpkg" "$V"/system/kdos-kpkg/*.c "$L"/libkbase/*.c "$L"/libkpkg/*.c \
    "$L"/libksig/*.c "$L"/libksig/monocypher/*.c ||
    stop "v0.3's kpkg does not compile here"
ln -s kdos-tools "$BIN/kdos"
ln -s kdos-tools "$BIN/kdos-bootctl"
ln -s kdos-kpkg "$BIN/kpkg"
ok "kdos-tools and kpkg of $(git -C "$REPO" rev-parse --short "$V03_TAG^{commit}")"

echo
echo "==> a v0.3 machine, from the ISO's system.sfs"
off=$(xorriso -indev "$ISO" -find /system.sfs -exec report_lba -- 2>/dev/null |
    awk -F' *, *' '/^File data lba:/ { print $2 * 2048; exit }')
[ -n "$off" ] || stop "$ISO has no /system.sfs"
unsquashfs -q -n -o "$off" -d "$SR" "$ISO" etc ports var/lib/kpkg var/lib/kdos \
    usr/share/kdos/etc-pristine usr/share/kdos/accounts-pristine \
    usr/bin/zstd usr/bin/xz usr/bin/limine usr/lib/libc.so 'usr/lib/libzstd.so*' \
    'usr/lib/liblzma.so*' 'usr/lib/libz.so*' 'usr/lib/liblz4.so*' >/dev/null 2>"$W/unsquashfs.err"
chmod -R u+rwX "$SR"
for f in etc/kdos/chroot.env etc/kdos-release etc/kdos/keys/tree/kdos-release.pub \
         etc/kdos/keys/kdos-binhost.pub usr/share/kdos/etc-pristine/image \
         usr/share/kdos/accounts-pristine/image ports/TREE usr/bin/zstd usr/lib/libc.so; do
    [ -e "$SR/$f" ] || { cat "$W/unsquashfs.err"; stop "the v0.3 root has no /$f"; }
done
# The v0.3 root's own programs, run through its own loader; kdos-tools finds
# zstd and xz by PATH, so the client decodes every bundle with these.
for p in zstd xz limine; do
    printf '#!/bin/sh\nexec "%s/usr/lib/libc.so" --library-path "%s/usr/lib" "%s/usr/bin/%s" "$@"\n' \
        "$SR" "$SR" "$SR" "$p" > "$BIN/$p"
    chmod +x "$BIN/$p"
done
"$BIN/zstd" -V >/dev/null 2>&1 || stop "the v0.3 root's zstd does not run through its loader"
if [ -n "$ROOT_TIME" ]; then
    awk -v t="$ROOT_TIME" '/^TREE_TIME=/ { $0 = "TREE_TIME=\"" t "\"" } { print }' \
        "$SR/etc/kdos-release" > "$W/kdos-release" && mv "$W/kdos-release" "$SR/etc/kdos-release"
    note "the v0.3 root's TREE_TIME is taken as $ROOT_TIME (--root-time)"
fi
if [ -n "$TRUST" ]; then
    for k in "$TRUST"/*.pub; do
        [ -f "$k" ] || continue
        cp "$k" "$SR/etc/kdos/keys/test-${k##*/}"
        cp "$k" "$SR/etc/kdos/keys/tree/test-${k##*/}"
        note "the v0.3 root also trusts ${k##*/} (--trust)"
    done
fi
# /etc as the ISO holds it, before anything here writes the root: the bytes
# a v0.3 machine nobody edited keeps.
(cd "$SR" && find etc -type f -print0 | LC_ALL=C sort -z | xargs -0 -r sha256sum) > "$W/v03-etc.sums"
awk '/^P:/ { print substr($0, 3) }' "$PKGS" | LC_ALL=C sort -u > "$SR/var/lib/kdos/world"
nworld=$(wc -l < "$SR/var/lib/kdos/world")
printf '/dev/sda2 / ext4 rw 0 0\n' > "$W/mounts"
ok "the v0.3 root at $SR, $nworld packages in its world set"

repos="$SR/ports/core $SR/ports/src/system $SR/ports/src/art $SR/ports/src/desktop $SR/ports/src/daemons"
mkdir -p "$W/state" "$W/cache" "$W/esp-none"
client() {
    env KDOS_UPDATE_SYSROOT="$SR" KDOS_UPDATE_STATE="$W/state/update.state" \
        KDOS_UPDATE_CACHE="$W/cache" KDOS_TREE_KEYS="$SR/etc/kdos/keys/tree" \
        KPKG_KEYRING="$SR/etc/kdos/keys" KPKG_CONF="$SR/etc/kpkg.conf" KPKG_ROOT="$SR" \
        PORT_REPO="$repos" KDOS_UPDATE_TREE="$CAND/tree" KDOS_UPDATE_BINHOST="$CAND/binhost" \
        KDOS_UPDATE_IMAGE="$CAND/image" KDOS_MOUNTS="$W/mounts" \
        KDOS_BOOTSTATE="$W/esp-none/bootstate" KDOS_UPDATE_SLOT= KDOS_UPDATE_FRONT= \
        PATH="$BIN:$PATH" "$@"
}

# What the client is handed is checked first, each check on its own, so a
# candidate the client refuses still gets every reason named.
echo
echo "==> the build-config hash"
# kp_hash.c's kp_buildconfig_hash over a chroot.env, as build_env_load reads
# it: KEY=value lines, a value in double quotes taken without them.
bhash() {
    awk -v arch="$(uname -m)" '
        { k = $0; sub(/=.*/, "", k); v = $0; sub(/^[^=]*=/, "", v)
          if (v ~ /^".*"$/) v = substr(v, 2, length(v) - 2); e[k] = v }
        END { printf "arch=%s\nlibc=musl\ntarget=%s\ncc=%s\ncflags=%s\ncxxflags=%s\nldflags=%s\n",
                     arch, e["KDOS_TARGET"] != "" ? e["KDOS_TARGET"] : "native", e["KPKG_CC_ID"],
                     e["CFLAGS"], e["CXXFLAGS"], e["LDFLAGS"] }' "$1" | sha256sum | cut -d' ' -f1
}
[ "$(bhash "$SR/etc/kdos/chroot.env")" = "$V03_B" ] ||
    stop "the B: computed here from v0.3's own chroot.env is not $V03_B: this computation is wrong"
# The header's B:, the index's own, is the first line of that name.
CAND_B=$(awk '/^B:/ { print substr($0, 3); exit } /^P:/ { exit }' "$CAND/binhost/PACKAGES")
[ "${#CAND_B}" = 64 ] || fail "the candidate's PACKAGES names no build-config hash before its first package: v0.3 then judges it by the machine's own"
bad=$(awk -v b="$CAND_B" '/^B:/ && substr($0, 3) != b { n++ } END { print n + 0 }' "$CAND/binhost/PACKAGES")
nb=$(grep -c '^B:' "$CAND/binhost/PACKAGES")
[ "$bad" = 0 ] && [ "$nb" -gt 1 ] && ok "all $nb B: lines of the candidate's PACKAGES are ${CAND_B:0:12}…$([ "$CAND_B" = "$V03_B" ] && echo ", v0.3's own")" ||
    fail "$bad of $nb B: lines of the candidate's PACKAGES are not its header's ${CAND_B:0:12}…: a v0.3 machine is refused those packages"

echo
echo "==> signatures"
sig_check() {   # <file> <ring> <what> [<key id it must carry>]
    local f=$1 ring=$2 what=$3 need=${4:-} ids
    ids=$(awk '{ print $2 }' "$f.sig" | LC_ALL=C sort -u | tr '\n' ' ')
    for id in $ids; do
        [ "$id" = "$KEY_RELEASE" ] || [ "$id" = "$KEY_BINHOST" ] ||
            fail "$what is signed by $id, which no v0.3 machine holds"
    done
    [ -z "$need" ] || case " $ids" in *" $need "*) ;; *) fail "$what carries no signature by $need" ;; esac
    if KPKG_KEYRING="$ring" "$BIN/kpkg" verify-pkg "$f" >/dev/null 2>&1; then
        ok "$what: ${ids% }"
    else
        fail "$what does not verify against v0.3's ${ring#"$SR"/}"
    fi
}
sig_check "$CAND/tree/kdos-ports.tar.xz" "$SR/etc/kdos/keys/tree" "the tree" "$KEY_RELEASE"
sig_check "$CAND/binhost/kdos-update.idx" "$SR/etc/kdos/keys" "the binhost's index"
sig_check "$CAND/binhost/PACKAGES" "$SR/etc/kdos/keys" "PACKAGES"
[ ! -f "$CAND/binhost/swcatalog--xml--kdos-binhost.xml" ] ||
    sig_check "$CAND/binhost/swcatalog--xml--kdos-binhost.xml" "$SR/etc/kdos/keys" "the AppStream catalogue"
sig_check "$CAND/image/kdos-update.idx" "$SR/etc/kdos/keys" "the image's index"
sig_check "$CAND/image/kdos-image.manifest" "$SR/etc/kdos/keys" "the image manifest"

echo
echo "==> asset names and sizes"
idx_check() {   # <dir> <lane>
    local out
    out=$(awk -v rmax="$REL_MAX" -v amax="$ASSET_MAX" -v big="$ASSET_BYTES" \
              -v part="$PART_BYTES" -v lane="$2" '
        function name_ok(s, max) { return length(s) > 0 && length(s) <= max &&
                                          s ~ /^[A-Za-z0-9_+~][A-Za-z0-9._+~-]*$/ }
        NR == 1 { if ($0 != "# kdos-update-index 1") print "the first line is not # kdos-update-index 1"; next }
        /^#/ || NF == 0 { next }
        $1 == "version" { if (!name_ok($2, rmax)) print "version " $2 " is past " rmax " characters or the alphabet"; next }
        $1 == "releases" { next }
        NF != 5 { print "line " NR " is not <sha256> <size> <release> <asset> <path>"; next }
        {
            if ($3 != "-" && !name_ok($3, rmax)) print $5 ": release " $3 " is past " rmax " characters or the alphabet"
            if (!name_ok($4, amax)) print $5 ": asset " $4 " is past " amax " characters or the alphabet"
            if ($2 + 0 >= big) print $5 ": " $2 " bytes, past one GitHub asset"
            if (lane == "image" && $5 ~ /\.full\.[0-9]+$/ && $2 + 0 > part) print $5 ": " $2 " bytes, past a 1,900 MiB part"
            if (index($5, lane "/") != 1) print $5 " is not under " lane "/"
            if (prev != "" && $5 <= prev) print $5 " is out of order"
            prev = $5; n++
            low = tolower($4); gsub(/[^a-z0-9._-]/, ".", low); gsub(/\.\.+/, ".", low)
            if (low in seen) print $4 " and " seen[low] " are one name on GitHub"
            seen[low] = $4
        }
        END { print "#count " n + 0 }' "$1/kdos-update.idx")
    local n=${out##*#count }
    out=${out%#count*}
    if [ -n "${out//[$'\n ']/}" ]; then
        while IFS= read -r l; do [ -z "$l" ] || fail "$2: $l"; done <<< "$out"
    else
        ok "$2: $n files, every name and size within the limits"
    fi
    [ "$2" != image ] || [ "$n" -le "$RELEASE_CAP" ] || fail "image: $n files; one release holds $RELEASE_CAP"
}
idx_check "$CAND/binhost" binhost
idx_check "$CAND/image" image
TREE_TAR=$CAND/tree/kdos-ports.tar.xz
tar -tJf "$TREE_TAR" > "$W/tree.list" 2>/dev/null || fail "kdos-ports.tar.xz is not an xz tar"
if grep -qx './RELEASE' "$W/tree.list"; then
    notes=$(tar -xJOf "$TREE_TAR" ./RELEASE | wc -c)
    [ "$notes" -le "$NOTES_MAX" ] && ok "RELEASE is $notes bytes" ||
        fail "RELEASE is $notes bytes; a v0.3 machine reads the first $NOTES_MAX"
else
    fail "the candidate tree has no RELEASE"
fi

echo
echo "==> port continuity"
# The repositories v0.3's kpkg.conf names, and nothing else: a port moved to
# another area is one no v0.3 machine can see.
awk -F/ '($2 == "core" && NF == 5 && $5 == "kpkgbuild") ||
         ($2 == "src" && $3 ~ /^(system|art|desktop|daemons)$/ && NF == 5 && $5 == "kpkgbuild") { print $4 }' \
    "$W/tree.list" | LC_ALL=C sort -u > "$W/ports.names"
RM=$REPO/ports/removed-v0.4
: > "$W/removed.names"
if [ -f "$RM" ]; then
    while read -r p reason; do
        case $p in ''|'#'*) continue ;; esac
        [ -n "$reason" ] || fail "ports/removed-v0.4: $p has no reason"
        case $p in firmware-*) fail "ports/removed-v0.4 names $p: a firmware-* port is never removed or renamed" ;; esac
        printf '%s\n' "$p" >> "$W/removed.names"
    done < "$RM"
    LC_ALL=C sort -u -o "$W/removed.names" "$W/removed.names"
fi
LC_ALL=C comm -23 "$SR/var/lib/kdos/world" "$W/ports.names" > "$W/gone.names"
unlisted=$(LC_ALL=C comm -23 "$W/gone.names" "$W/removed.names")
nlisted=$(LC_ALL=C comm -12 "$W/gone.names" "$W/removed.names" | wc -l)
[ -z "$unlisted" ] && ok "every v0.3 package is a port, $nlisted listed in ports/removed-v0.4" ||
    fail "v0.3 packages that are no port and not in ports/removed-v0.4: $(echo $unlisted)"
awk '/^P:/ { print substr($0, 3) }' "$CAND/binhost/PACKAGES" | LC_ALL=C sort -u > "$W/binhost.names"
unbuilt=$(LC_ALL=C comm -23 "$W/ports.names" "$W/binhost.names")
[ -z "$unbuilt" ] && ok "every one of $(wc -l < "$W/ports.names") ports has a stanza in the candidate binhost" ||
    fail "ports with no stanza in the candidate binhost: $(echo $unbuilt)"

echo
echo "==> one-slot continuity"
OROOT=${KDOS_UPDATECOMPAT_ROOT:-$REPO/build/fs}
if [ ! -d "$OROOT/usr/lib" ]; then
    fail "no candidate root at $OROOT (build/fs, or KDOS_UPDATECOMPAT_ROOT): the v0.3 builds a one-slot machine keeps cannot be checked"
elif [ ! -d "$REF/binhost" ]; then
    fail "no v0.3 package files at $REF/binhost: the v0.3 builds a one-slot machine keeps cannot be checked"
else
    python3 -I - "$PKGS" "$CAND/binhost/PACKAGES" "$REF" "$OROOT" "$W/oneslot.tmp" > "$W/oneslot.out" 2>&1 <<'PY'
import os, re, subprocess, sys, tarfile
v2, v3, ref, root, tmp = sys.argv[1:]
def stanzas(path):
    out, cur = {}, {}
    for line in open(path, encoding="utf-8", errors="replace"):
        line = line.rstrip("\n")
        if not line:
            if "P" in cur:
                out[cur["P"]] = cur
            cur = {}
        elif line[1:2] == ":":
            cur[line[0]] = line[2:]
    if "P" in cur:
        out[cur["P"]] = cur
    return out
old, new = stanzas(v2), stanzas(v3)
have = set()
for d in ("lib", "usr/lib"):
    for top, _, files in os.walk(os.path.join(root, d)):
        have.update(f for f in files if ".so" in f)
qt = (old.get("qt6-qtbase", {}).get("V"), new.get("qt6-qtbase", {}).get("V"))
kept = bad = 0
for name in sorted(old):
    o, n = old[name], new.get(name)
    if not n or (o.get("V"), o.get("R")) != (n.get("V"), n.get("R")):
        continue
    kept += 1
    f = next((os.path.join(ref, d, o["F"]) for d in ("binhost", "binhost-superseded")
              if os.path.isfile(os.path.join(ref, d, o["F"]))), None)
    if not f:
        print(f"{name} {o['V']}-{o['R']}: its v0.3 package {o['F']} is not under {ref}")
        bad += 1
        continue
    missing, private = {}, None
    with tarfile.open(f) as t:
        members = t.getmembers()
        own = {os.path.basename(m.name) for m in members}
        for m in members:
            if not m.isfile() or m.size < 64:
                continue
            data = t.extractfile(m).read()
            if data[:4] != b"\x7fELF":
                continue
            if qt[0] != qt[1] and not private and b"Qt_6_PRIVATE_API" in data:
                private = m.name
            with open(tmp, "wb") as out:
                out.write(data)
            r = subprocess.run(["readelf", "-d", "-W", tmp], capture_output=True, text=True, errors="replace")
            for so in re.findall(r"\(NEEDED\)\s+Shared library: \[([^\]]+)\]", r.stdout):
                if so not in have and so not in own:
                    missing.setdefault(so, m.name)
    if missing or private:
        bad += 1
        why = [f"{so} ({p})" for so, p in sorted(missing.items())]
        if private:
            why.append(f"Qt {qt[0]}'s private API, and the candidate's Qt is {qt[1]} ({private})")
        print(f"{name} {o['V']}-{o['R']}: " + ", ".join(why))
print(f"KEPT {kept} BAD {bad}")
PY
    sum=$(tail -n1 "$W/oneslot.out")
    case $sum in
        "KEPT "*" BAD 0") kept=${sum#KEPT }; ok "none of the ${kept%% *} v0.3 builds a one-slot machine keeps links a soname the candidate lacks or a moved Qt's private API" ;;
        KEPT*) head -n -1 "$W/oneslot.out" | head -n 40 | sed 's/^/        /'
               fail "${sum##* } v0.3 build(s) a one-slot machine keeps link a soname the candidate lacks or a moved Qt's private API: raise each port's release" ;;
        *) sed 's/^/        /' "$W/oneslot.out" | tail -n 20; fail "the one-slot continuity check did not run" ;;
    esac
fi

echo
echo "==> kdos update fetch"
want=$(tar -xJOf "$TREE_TAR" ./TREE 2>/dev/null | awk '$1 == "commit" { print $2; exit }')
[ -n "$want" ] || fail "kdos-ports.tar.xz has no ./TREE naming a commit"
if client "${ASROOT[@]}" "$BIN/kdos" update fetch > "$W/fetch.log" 2>&1; then
    ok "fetch exited 0"
else
    sed 's/^/        /' "$W/fetch.log"
    stop "kdos update fetch refused the candidate"
fi
have=$(awk '$1 == "commit" { print $2; exit }' "$SR/ports/TREE")
if [ -n "$want" ] && [ -n "$have" ] && { [[ $want == "$have"* ]] || [[ $have == "$want"* ]]; }; then
    ok "/ports holds the candidate's tree $have"
else
    fail "/ports holds tree $have, not the candidate's ${want:-?}"
fi
grep -q '^slot image: .*, signed by key' "$W/fetch.log" && ok "the slot image manifest was fetched" ||
    { sed 's/^/        /' "$W/fetch.log"; fail "fetch did not take the slot image"; }
grep -q '^binhost index: [0-9]* packages, signed by key' "$W/fetch.log" && ok "the binhost index was fetched" ||
    { sed 's/^/        /' "$W/fetch.log"; fail "fetch did not take the binhost index"; }

echo
echo "==> the image, read by v0.3"
if KPKG_KEYRING="$SR/etc/kdos/keys" "$BIN/kdos" image verify "$CAND/image" > "$W/verify.log" 2>&1; then
    ok "$(tail -n1 "$W/verify.log")"
else
    sed 's/^/        /' "$W/verify.log"
    fail "kdos image verify refuses the image"
fi
# Every bundle whole, with v0.3's zstd and the memory limit the client
# gives it: the full parts as one stream, in the manifest's order, and each
# delta on its own.
decode() {   # <what> <file>...
    local res
    res=$(cat "${@:2}" | "$BIN/zstd" -dcq --memory=2048MB |
          { IFS= read -r l; printf '%s\n' "$l"; cat > /dev/null; }; echo "rc=${PIPESTATUS[0]}${PIPESTATUS[1]}")
    if [ "$res" = $'kdos-objects 1\nrc=00' ]; then
        ok "$1 decodes with v0.3's zstd"
    else
        fail "$1 does not decode with v0.3's zstd to a kdos-objects 1 stream"
    fi
}
mapfile -t parts < <(awk '$1 == "part" { print $2 }' "$CAND/image/kdos-image.manifest")
if [ "${#parts[@]}" = 0 ]; then
    fail "the manifest names no part"
else
    decode "the full bundle (${#parts[@]} part$([ "${#parts[@]}" = 1 ] || echo s))" "${parts[@]/#/$CAND/image/}"
fi
while read -r d; do
    decode "delta $d" "$CAND/image/$d"
done < <(awk '$1 == "delta" { print $2 }' "$CAND/image/kdos-image.manifest")
"$BIN/xz" -t "$CAND/tree/kdos-ports.tar.xz" && ok "the tree decodes with v0.3's xz" ||
    fail "the tree does not decode with v0.3's xz"

echo
echo "==> kdos update check and apply --dry-run --image"
client "$BIN/kdos" update check --json > "$W/check.json" 2> "$W/check.err"
grep -q '"lane":"image"' "$W/check.json" && ok "check offers lane image" ||
    { sed 's/^/        /' "$W/check.json" "$W/check.err"; fail "check does not offer lane image"; }
mkdir -p "$W/dry"
if client "$BIN/kdos" update apply --dry-run --image --root "$W/dry" > "$W/dry.log" 2>&1 &&
   ! grep -q 'needs-source\|not in release' "$W/dry.log"; then
    ok "$(grep -m1 '^slot image' "$W/dry.log")"
    ok "the $nworld world packages and their dependencies are covered by the candidate binhost"
else
    sed 's/^/        /' "$W/dry.log"
    fail "apply --dry-run --image refuses: a v0.3 machine with this world set would get no image"
fi

echo
echo "==> the slot, written by v0.3"
if client "$BIN/kdos" image unpack "$CAND/image" "$SLOT" --keys "$SR/etc/kdos/keys" \
       > "$W/unpack.log" 2>&1; then
    ok "kdos image unpack wrote $(du -sh "$SLOT" 2>/dev/null | cut -f1) with v0.3's zstd"
else
    tail -n 20 "$W/unpack.log" | sed 's/^/        /'
    stop "kdos image unpack could not write the slot"
fi
# The acquire checks the slot with the running root's pack store bound over
# the slot's (check_slot in update.c), so the store's directories are the
# v0.3 root's here too.
if [ -d "$SR/var/lib/kdos/packs" ] && [ -d "$SLOT/var/lib/kdos/packs" ]; then
    rm -rf "$SLOT/var/lib/kdos/packs"
    cp -a "$SR/var/lib/kdos/packs" "$SLOT/var/lib/kdos/packs"
fi
# A file whose mode lets only root read it (dbus-daemon-launch-helper is
# 4110) cannot be hashed by anyone else and is reported `changed`. Run as
# another user, those lines alone are set aside, by name.
find "$SLOT" -xdev -type f ! -readable -printf './%P\n' 2>/dev/null | LC_ALL=C sort > "$W/unreadable"
"$BIN/kpkg" check --all --brief --log "$W/slot-check.log" --root "$SLOT" > "$W/slot-check.out" 2>&1
rc=$?
awk '$2 == "missing" || $2 == "changed" || $2 == "mode" { print $2, $3 }' "$W/slot-check.log" |
    LC_ALL=C sort -u > "$W/slot-faults"
real=$(awk 'NR == FNR { u[$0] = 1; next } !($1 == "changed" && ($2 in u))' "$W/unreadable" "$W/slot-faults")
nunread=$(awk 'NR == FNR { u[$0] = 1; next } $1 == "changed" && ($2 in u)' "$W/unreadable" "$W/slot-faults" | wc -l)
if [ "$rc" = 0 ] || { [ "$rc" = 1 ] && [ -z "$real" ] && [ "$(id -u)" != 0 ]; }; then
    ok "v0.3's kpkg check --all: $(tail -n1 "$W/slot-check.out")"
    [ "$nunread" = 0 ] || note "$nunread file(s) only root can read were not hashed; run as root to check them"
else
    printf '%s\n' "$real" | head -n 20 | sed 's/^/        /'
    fail "v0.3's kpkg check --all --root fails on the slot (exit $rc): every acquire would stop there"
fi
[ -f "$SLOT/etc/kdos/chroot.env" ] && [ "$(bhash "$SLOT/etc/kdos/chroot.env")" = "$CAND_B" ] &&
    ok "the slot's chroot.env makes B: ${CAND_B:0:12}…" ||
    fail "the slot's /etc/kdos/chroot.env does not make the candidate index's B:, which a build in the slot is judged by"

echo
echo "==> the slot's account numbers against v0.3's"
# v0.3's carry merges the machine's /etc/passwd and /etc/group into the slot
# by name and keeps the machine's numbers, while every file of the slot keeps
# the number the image gave it; the candidate's numbers are ports/accounts',
# which 70_image/018_accounts.sh gives the image. The slot's account files
# leave out the live account kdos and its group (script/release-image.sh),
# so the slot's accounts are its files' and, for those, its table's.
if python3 "$REPO/script/lib/accounts.py" compare --table "$SLOT/ports/accounts" "$SR" "$SLOT" \
        > "$W/accounts.log" 2>&1; then
    ok "$(sed 's/^accounts: //' "$W/accounts.log")"
else
    grep -v ' numbered otherwise than ' "$W/accounts.log" | head -n 30 | sed 's/^accounts: /        /'
    fail "$(tail -n1 "$W/accounts.log" | sed 's/^accounts: //'): their files belong to another account after the update"
fi
AL=$SR/usr/share/kdos/accounts-pristine/image
if python3 "$REPO/script/lib/accounts.py" names --root "$SR" | grep -v '^#' | cmp -s - <(grep -v '^#' "$AL"); then
    ok "v0.3's own account list names the ISO's $(grep -vc '^#' "$AL") accounts and groups"
else
    fail "the ISO's /usr/share/kdos/accounts-pristine/image is not its account names"
fi
# A person's account of the ISO (uid or gid from 1000 to 60000, the range
# of its login.defs) must be out of every account file of the slot, and
# every other account of the ISO the slot's table still numbers must be in
# the slot's passwd or group: both update clients install packages into the
# slot before the carry, and a postinstall.sh reads the slot's own files.
person=$(awk -F: '$3 >= 1000 && $3 <= 60000 { print FILENAME ":" $1 }' "$SR/etc/passwd" "$SR/etc/group" |
    sed 's|.*/||')
left=$(for f in passwd group shadow gshadow subuid subgid; do
           [ -r "$SLOT/etc/$f" ] || continue
           k=passwd; case $f in group|gshadow) k=group ;; esac
           cut -d: -f1 "$SLOT/etc/$f" | while read -r n; do
               echo "$person" | grep -qx "$k:$n" && echo "$f:$n"
           done
       done | sort -u)
[ -n "$person" ] && [ -z "$left" ] && ok "the slot's account files hold no person's account of v0.3's image ($(echo $person))" ||
    fail "the slot's account files hold v0.3's person's accounts, which v0.3's carry gives back beside the owner a machine renamed them to: $(echo ${left:-the ISO names none})"
lost=$(for f in passwd group; do
           k=user; [ $f = group ] && k=group
           awk -F: '$3 < 1000 || $3 > 60000 { print $1 }' "$SR/etc/$f" | while read -r n; do
               awk -v k=$k -v n="$n" '$1 == k && $2 == n { f = 1 } END { exit !f }' "$SLOT/ports/accounts" || continue
               grep -q "^$n:" "$SLOT/etc/$f" || echo "$f:$n"
           done
       done)
[ -z "$lost" ] && ok "the slot's account files hold every system account of v0.3's image its table still numbers" ||
    fail "the slot's account files lack system accounts a postinstall.sh run in the slot looks for: $(echo $lost | cut -c1-400)"

echo
echo "==> the candidate's kpkg, with v0.3's argument vectors"
# The slot's own programs through the slot's own loader. A link the slot
# holds as an absolute path is resolved inside the slot.
in_slot() {
    local p=$1 t n=0
    while [ -L "$SLOT$p" ] && [ "$n" -lt 8 ]; do
        t=$(readlink "$SLOT$p")
        case $t in /*) p=$t ;; *) p=$(dirname "$p")/$t ;; esac
        n=$((n + 1))
    done
    printf '%s%s\n' "$SLOT" "$p"
}
CK=$(in_slot /usr/bin/kpkg)
[ -x "$CK" ] && [ -x "$SLOT/usr/lib/libc.so" ] || stop "the slot has no /usr/bin/kpkg or /usr/lib/libc.so"
PORT=${KDOS_UPDATECOMPAT_PORT:-which}
KR=$W/kroot
mkdir -p "$KR" "$W/sources" "$W/packages" "$W/work" "$W/bhcache" "$W/archive"
ckpkg() {
    env -u KDOS_TARGET -u KPKG_CC_ID -u CFLAGS -u CXXFLAGS -u LDFLAGS \
        KPKG_CONF="$SLOT/etc/kpkg.conf" KPKG_ROOT="$KR" PORT_REPO="$repos" \
        SOURCE_DIR="$W/sources" PACKAGE_DIR="$W/packages" WORK_DIR="$W/work" \
        KPKG_KEYRING="$SR/etc/kdos/keys" KDOS_SOURCES_BASE="$W/archive" \
        "${slotenv[@]}" "$SLOT/usr/lib/libc.so" --library-path "$SLOT/usr/lib" "$CK" "$@"
}
slotenv=()
while IFS= read -r l; do
    k=${l%%=*} v=${l#*=}
    [[ $v == \"*\" ]] && v=${v:1:${#v}-2}
    slotenv+=("$k=$v")
done < <(grep -E '^(KPKG_CC_ID|CFLAGS|CXXFLAGS|LDFLAGS|KDOS_TARGET)=' "$SLOT/etc/kdos/chroot.env")
pdir=""
for d in $repos; do
    for c in "$d"/*/"$PORT" "$d/$PORT"; do [ -f "$c/kpkgbuild" ] && { pdir=$c; break 2; }; done
done
[ -n "$pdir" ] || stop "$PORT is not a port of the candidate tree; name another with KDOS_UPDATECOMPAT_PORT"
srcc=$REPO/ports/.srccache
[ -z "${KDOS_SRCCACHE:-}" ] || srcc=$(caller "$KDOS_SRCCACHE")
nsrc=0
: > "$W/k-size.want"
while read -r hex file; do
    line=$(grep -m1 "^$hex " "$SR/ports/sources.idx") || stop "$file of $PORT is not in the candidate's sources.idx"
    read -r _ tag asset _ <<< "$line"
    from=$srcc/sha256-${hex:0:2}/$hex
    [ -f "$from" ] || stop "$file of $PORT is not in $srcc; make fetch, or KDOS_SRCCACHE"
    mkdir -p "$W/archive/$tag"
    ln "$from" "$W/archive/$tag/$asset" 2>/dev/null || cp "$from" "$W/archive/$tag/$asset"
    printf '%s %s\n' "$file" "$(stat -c %s "$from")" >> "$W/k-size.want"
    nsrc=$((nsrc + 1))
done < <(awk '$1 == "sha256" && $2 == "=" { print $3, $4 }' "$pdir/kpkgbuild")
# remote_sizes in update.c splits each line at its last space and keeps the
# number only for a name the recipe's sha256 lines spell: every archive must
# come back so, at its size.
ckpkg fetch --size "$PORT" > "$W/k-size.out" 2>&1; rc=$?
lines=$(awk 'NR == FNR { want[$0] = 1; next } $0 in want { k++ } END { print k + 0 }' \
    "$W/k-size.want" "$W/k-size.out")
[ "$rc" = 0 ] && [ "$lines" = "$nsrc" ] && ok "fetch --size $PORT: $lines line(s) of <file> <bytes>" ||
    { sed 's/^/        /' "$W/k-size.out"; fail "fetch --size $PORT exited $rc with $lines of $nsrc lines update.c reads as its archives' sizes"; }
ckpkg fetch "$PORT" > "$W/k-fetch.out" 2>&1 && ok "fetch $PORT" ||
    { sed 's/^/        /' "$W/k-fetch.out"; fail "fetch $PORT"; }
pkgfile=$(awk -v p="$PORT" '$0 == "P:" p { s = 1; next } /^P:/ { s = 0 } s && /^F:/ { print substr($0, 3); exit }' "$CAND/binhost/PACKAGES")
if [ -z "$pkgfile" ]; then
    fail "$PORT has no stanza in the candidate's PACKAGES"
else
    for f in PACKAGES PACKAGES.sig "$pkgfile" "$pkgfile.sig"; do
        [ ! -f "$CAND/binhost/$f" ] || ln "$CAND/binhost/$f" "$W/bhcache/$f" 2>/dev/null ||
            cp "$CAND/binhost/$f" "$W/bhcache/$f"
    done
    ckpkg binhost --root "$KR" "$W/bhcache" "$PORT" > "$W/k-binhost.out" 2>&1 &&
        [ -f "$KR/var/lib/kpkg/db/$PORT" ] && ok "binhost --root <root> <cache> $PORT installed it" ||
        { sed 's/^/        /' "$W/k-binhost.out"; fail "binhost --root <root> <cache> $PORT"; }
    ckpkg remove "$PORT" > "$W/k-remove.out" 2>&1 && [ ! -e "$KR/var/lib/kpkg/db/$PORT" ] &&
        ok "remove $PORT" || { sed 's/^/        /' "$W/k-remove.out"; fail "remove $PORT"; }
fi
# A port no tree holds: the vector is taken when kpkg reads -f as its flag
# and goes on to look for the port, and refused when it names the flag as an
# unknown option or as a port, or never reaches the port at all.
ckpkg install -f kdos-updatecompat-none > "$W/k-install.out" 2>&1
if grep -q 'kdos-updatecompat-none' "$W/k-install.out" &&
   ! grep -qiE 'unknown option|usage:|no tool named|(^|[^[:alnum:]])-f([^[:alnum:]-]|$)' "$W/k-install.out"; then
    ok "install -f is taken: $(grep -m1 'kdos-updatecompat-none' "$W/k-install.out")"
else
    sed 's/^/        /' "$W/k-install.out"
    fail "install -f is not an argument vector the candidate's kpkg takes"
fi

echo
echo "==> files that change package"
# Every package file of both binhosts is listed once, in parallel, as
# `<package>\t<path>` lines; v0.3's package files are found beside
# PACKAGES under $REF, by name, and checked against the stanza's size.
listpk() {   # <PACKAGES> <out> <dir>...
    local idx=$1 out=$2 p f s d hit; shift 2
    mkdir -p "$out.d" || return 1
    while IFS=$'\t' read -r p f s; do
        hit=""
        for d in "$@"; do [ -f "$d/$f" ] && { hit=$d/$f; break; }; done
        if [ -z "$hit" ] || [ "$(stat -c %s "$hit")" != "$s" ]; then
            echo "$p $f" >> "$out.missing"; continue
        fi
        printf '%s\0%s\0%s\0' "$p" "$hit" "$out.d/$p"
    done < <(awk '/^P:/ { p = substr($0, 3) } /^F:/ { f = substr($0, 3) } /^S:/ { print p "\t" f "\t" substr($0, 3) }' "$idx") |
        xargs -0 -r -n3 -P "$(nproc)" sh -c 'tar -tJf "$2" | awk -v p="$1" "{ print p \"\t\" \$0 }" > "$3"' _
    find "$out.d" -type f -exec cat {} + > "$out"
}
mkdir -p "$W/moved"
git -C "$REPO" archive "$V03_TAG" ports/core ports/buildonly src |
    tar -x -C "$W/moved" --wildcards '*/kpkgbuild' ports/buildonly 2>/dev/null
mv "$W/moved/ports" "$W/moved/v03" && mv "$W/moved/src" "$W/moved/v03/src"
mkdir -p "$W/moved/cand"
tar -xJf "$TREE_TAR" -C "$W/moved/cand" --wildcards './core/*/kpkgbuild' './src/*/kpkgbuild' ./buildonly 2>/dev/null
ls "$SR/var/lib/kpkg/db" | grep -v '^\.' | LC_ALL=C sort > "$W/moved/base"
listpk "$PKGS" "$W/moved/v03.files" "$REF/binhost" "$REF/binhost-superseded" "$(dirname "$PKGS")"
listpk "$CAND/binhost/PACKAGES" "$W/moved/cand.files" "$CAND/binhost"
if [ -s "$W/moved/v03.files.missing" ] || [ -s "$W/moved/cand.files.missing" ]; then
    cat "$W/moved/"*.missing | head -n 10 | sed 's/^/        /'
    fail "$(cat "$W/moved/"*.missing | wc -l) package file(s) of v0.3's or the candidate's binhost are not here at their index's size: which files change package cannot be checked"
else
    python3 -I - "$W/moved" "$PKGS" "$CAND/binhost/PACKAGES" > "$W/moved.out" 2>&1 <<'PY'
import collections, glob, os, sys
w, pk03, pkc = sys.argv[1:]
def canon(f):
    f = f[2:] if f.startswith("./") else f
    for a in ("bin", "sbin", "lib", "lib64", "lib32"):
        if f.startswith(a + "/"):
            return "usr/" + f
    return f
def owners(path):
    own = collections.defaultdict(set)
    for line in open(path, encoding="utf-8", errors="surrogateescape"):
        p, _, f = line.rstrip("\n").partition("\t")
        if f and not f.endswith("/") and f != "./.POSTINSTALL":
            own[canon(f)].add(p)
    return own
def recipes(*globs):
    deps, reps, vers = {}, {}, {}
    for g in globs:
        for k in glob.glob(g):
            name, d, rep, v, rel = None, [], [], "", "1"
            for l in open(k, encoding="utf-8", errors="replace"):
                key, eq, val = l.partition("=")
                if not eq or l.startswith("#"):
                    continue
                key = key.strip()
                if key == "name":
                    name = val.strip()
                elif key == "version":
                    v = val.strip()
                elif key == "release":
                    rel = val.strip()
                elif key == "replaces":
                    rep += val.split()
                elif key == "depends" and not d:
                    d = val.split()
            if name:
                deps[name], reps[name], vers[name] = d, rep, (v, rel)
    return deps, reps, vers
def words(path):
    # Several names to a line, as imageset.py reads ports/buildonly.
    try:
        return set(w for l in open(path) for w in l.split("#")[0].split())
    except OSError:
        return set()
def needs(path):
    n, p = {}, None
    for l in open(path, encoding="utf-8", errors="replace"):
        l = l.rstrip("\n")
        if l.startswith("P:"):
            p = l[2:]
        elif l.startswith("N:") and p:
            n[p] = set(l[2:].split())
    return n
def closure(root, deps, bo, nl):
    seen, todo = set(), [root]
    while todo:
        x = todo.pop()
        if x in seen:
            continue
        seen.add(x)
        for d in deps.get(x, []):
            if d not in bo or x not in nl or d in nl[x]:
                todo.append(d)
    return seen
d03, _, ver03 = recipes(w + "/v03/core/*/*/kpkgbuild", w + "/v03/src/*/*/kpkgbuild")
dc, repl, verc = recipes(w + "/cand/core/*/*/kpkgbuild", w + "/cand/src/*/*/kpkgbuild")
bo03, boc = words(w + "/v03/buildonly"), words(w + "/cand/buildonly")
n03, nc = needs(pk03), needs(pkc)
base = words(w + "/base")
o03, oc = owners(w + "/v03.files"), owners(w + "/cand.files")
held = {}
def holds(p):
    if p not in held:
        held[p] = closure(p, d03, bo03, n03) | base
        # What v0.3's worklist adds with a package that is behind.
        if verc.get(p) != ver03.get(p):
            held[p] = held[p] | closure(p, dc, boc, nc)
    return held[p]
moved = collections.defaultdict(list)
clash = collections.defaultdict(list)
for f, ps in o03.items():
    qs = oc.get(f)
    if not qs:
        continue
    for p in ps:
        if p not in qs and not qs & holds(p):
            moved[(p, ",".join(sorted(qs)))].append(f)
        for q in qs if p not in qs else ():
            if p not in repl.get(q, []):
                clash[(p, q)].append(f)
for (p, q), fs in sorted(moved.items()):
    fs.sort()
    print(f"MOVED {p} -> {q}: {len(fs)} file(s), {fs[0]}")
for (p, q), fs in sorted(clash.items()):
    fs.sort()
    print(f"CLASH {q} over {p}: {len(fs)} file(s), {fs[0]}")
for p in sorted(d03):
    lack = sorted(d for d in dc.get(p, []) if d not in holds(p)
                  and (d not in boc or p not in nc or d in nc[p]))
    if lack:
        print(f"GAINED {p}: {' '.join(lack)}")
def dirs(path):
    own = collections.defaultdict(set)
    for line in open(path, encoding="utf-8", errors="surrogateescape"):
        p, _, f = line.rstrip("\n").partition("\t")
        if f.endswith("/") and f != "./":
            own[p].add(canon(f))
    return own
ds03, dsc = dirs(w + "/v03.files"), dirs(w + "/cand.files")
listers = collections.defaultdict(set)
for q, ds in dsc.items():
    for d in ds:
        listers[d].add(q)
dropped = {(p, d) for p in ds03 if p in dsc for d in ds03[p] - dsc[p]
           if listers.get(d, set()) - {p}}
filled = collections.defaultdict(set)
want = {d for _, d in dropped}
for f, ps in oc.items():
    for i in range(len(f)):
        if f[i] == "/" and f[:i + 1] in want:
            filled[f[:i + 1]] |= ps
emptied = collections.defaultdict(list)
for p, d in sorted(dropped):
    for q in sorted(listers[d] - {p}):
        if not filled[d] & ((holds(p) | {q}) - {p}):
            emptied[(p, q)].append(d)
for (p, q), ds in sorted(emptied.items()):
    print(f"DIR {p} -> {q}: {len(ds)} directory(s), {ds[0]}")
print(f"DONE {len(o03)} {len(moved) + len(emptied) + len(clash)}")
PY
    sum=$(tail -n1 "$W/moved.out")
    case $sum in
        "DONE "*)
            while IFS= read -r l; do
                fail "${l#MOVED }: a v0.3 root holding the first may lack the second, and its in-place update deletes the files"
            done < <(grep '^MOVED ' "$W/moved.out")
            while IFS= read -r l; do
                fail "${l#CLASH }: the first goes in while the second still owns them, and v0.3's kpkg refuses it; name the second in the first's replaces ="
            done < <(grep '^CLASH ' "$W/moved.out")
            while IFS= read -r l; do
                fail "${l#DIR }: the first's upgrade empties a directory the second lists, and v0.3's kpkg removes it"
            done < <(grep '^DIR ' "$W/moved.out")
            ngain=$(grep -c '^GAINED ' "$W/moved.out")
            [ "$ngain" = 0 ] ||
                note "$ngain package(s) gained a dependency at the version and release v0.3 has, which an in-place update does not install: $(grep '^GAINED ' "$W/moved.out" | cut -c8- | tr '\n' ';')"
            set -- $sum
            [ "$3" != 0 ] || ok "every one of the $2 paths v0.3's packages shipped stays in its package, in one a v0.3 root holding it keeps, or in none, and no upgrade removes a directory another package lists" ;;
        *) tail -n 20 "$W/moved.out" | sed 's/^/        /'; fail "the check of files that change package did not run" ;;
    esac
fi

echo
echo "==> programs v0.3's fs/ runs"
if [ -s "$W/moved/v03.files.missing" ] || [ -s "$W/moved/cand.files.missing" ]; then
    fail "the package files of both binhosts are not all here: which programs v0.3's fs/ runs cannot be checked"
else
    rm -rf "$W/v03fs" && mkdir -p "$W/v03fs" &&
        git -C "$REPO" archive "$V03_TAG" fs | tar -x -C "$W/v03fs"
    python3 -I - "$W/moved" "$W/v03fs/fs" > "$W/fsprog.out" 2>&1 <<'PY'
import collections, os, re, sys
w, fsroot = sys.argv[1:]
def canon(f):
    f = f[2:] if f.startswith("./") else f
    for a in ("bin", "sbin", "lib", "lib64", "lib32"):
        if f.startswith(a + "/"):
            return "usr/" + f
    return f
def owners(path):
    own = collections.defaultdict(set)
    for line in open(path, encoding="utf-8", errors="surrogateescape"):
        p, _, f = line.rstrip("\n").partition("\t")
        if f and not f.endswith("/") and f != "./.POSTINSTALL":
            own[canon(f)].add(p)
    return own
o03, oc = owners(w + "/v03.files"), owners(w + "/cand.files")
# A program a v0.3 package shipped and no candidate package ships.
prog = re.compile(r"^usr/(?:local/)?(?:s?bin|libexec|lib/libexec)/[^/]+$")
gone = {f: ps for f, ps in o03.items() if prog.match(f) and f not in oc}
names = collections.defaultdict(set)
for f in gone:
    names[os.path.basename(f)].add(f)
# Named by its absolute path, or by its bare name as a word of its own, on a
# line that is not a comment.
word = re.compile(r"(?<![\w.$@/-])(/?(?:usr/|bin/|sbin/)?[\w.+-]+(?:/[\w.+-]+)*)(?![\w.+-])")
hits = collections.defaultdict(set)
for d, _, fs in os.walk(fsroot):
    for n in fs:
        p = os.path.join(d, n)
        rel = os.path.relpath(p, fsroot)
        if os.path.islink(p):
            continue
        try:
            text = open(p, encoding="utf-8", errors="surrogateescape").read()
        except OSError:
            continue
        if "\0" in text:
            continue
        for i, line in enumerate(text.split("\n"), 1):
            s = line.lstrip()
            if not s or s[0] in "#;*" or s.startswith(("//", "/*")):
                continue
            for m in word.finditer(line):
                t = m.group(1)
                if t.startswith("/"):
                    f = canon(t[1:])
                    if f in gone:
                        hits[f].add(f"{rel}:{i}")
                elif "/" not in t and t in names:
                    for f in names[t]:
                        hits[f].add(f"{rel}:{i}")
for f in sorted(hits):
    at = sorted(hits[f])
    print(f"RUNS /{f} ({','.join(sorted(gone[f]))}) {len(at)} line(s), {at[0]}")
print(f"DONE {len(gone)} {len(hits)}")
PY
    sum=$(tail -n1 "$W/fsprog.out")
    case $sum in
        "DONE "*)
            while IFS= read -r l; do
                if grep -qx kdos-base-files "$W/binhost.names"; then
                    note "v0.3's fs/ runs ${l#RUNS }, which no candidate package ships: gone from under a copy of that file its owner edited"
                else
                    fail "v0.3's fs/ runs ${l#RUNS }, which no candidate package ships, and with no kdos-base-files a one-slot machine keeps v0.3's fs/"
                fi
            done < <(grep '^RUNS ' "$W/fsprog.out")
            set -- $sum
            [ "$3" != 0 ] || ok "none of the $2 programs v0.3's packages shipped and the candidate's do not is named in v0.3's fs/" ;;
        *) tail -n 20 "$W/fsprog.out" | sed 's/^/        /'; fail "the check of the programs v0.3's fs/ runs did not run" ;;
    esac
fi

echo
echo "==> the boot menu"
if grep -q 'print-config' <<< "$("$BIN/limine" --help 2>&1)"; then
    note "Limine 12.9.0 has a configuration parser here; add it to this check"
else
    note "$("$BIN/limine" --version 2>&1 | head -n1)'s tool parses no limine.conf: only a boot of a v0.3 disk proves the menu"
fi
mkbz() {
    python3 -I -c '
import sys
b = bytearray(0x400)
b[0x202:0x206] = b"HdrS"
b[0x20E] = 0x00; b[0x20F] = 0x01
v = (sys.argv[2] + " (kdos@kdos) #1").encode()
b[0x300:0x300 + len(v)] = v
open(sys.argv[1], "wb").write(b)' "$1" "$2"
}
# The ESP kinstall leaves and the steps an update takes on it: the menu of a
# flat install, both slots named, slot b deployed and tried, an accent and a
# splash chosen.
menu() {   # <dir> <kdos-bootctl...>
    local E=$1; shift
    mkdir -p "$E/esp/EFI/kdos" "$E/ra/boot" "$E/rb/boot"
    mkbz "$E/esp/EFI/kdos/vmlinuz" 7.2.6
    echo flat > "$E/esp/EFI/kdos/initramfs.cpio.gz"
    mkbz "$E/ra/boot/vmlinuz-kdos" 7.2.6
    echo a > "$E/ra/boot/initramfs.cpio.gz"
    mkbz "$E/rb/boot/vmlinuz-kdos" 7.3.0
    echo b > "$E/rb/boot/initramfs.cpio.gz"
    {
        printf 'timeout: 10\ndefault_entry: 1\n\n'
        printf '/KDOS\n    protocol: linux\n    path: boot():/EFI/kdos/vmlinuz\n'
        printf '    module_path: boot():/EFI/kdos/initramfs.cpio.gz\n'
        printf '    cmdline: bootstate=UUID=ESP-1 root=UUID=AAAA-1111 rw quiet\n'
    } > "$E/esp/limine.conf"
    local b=(env KDOS_BOOTSTATE="$E/esp/EFI/kdos/bootstate" KDOS_LIMINE_CONF="$E/esp/limine.conf"
             KDOS_MOUNTS="$W/mounts" "$@")
    "${b[@]}" set-slot a AAAA-1111 && "${b[@]}" set-slot b BBBB-2222 &&
        "${b[@]}" deploy "$E/rb" b && "${b[@]}" try b && "${b[@]}" theme bone &&
        "${b[@]}" splash phosphor
}
shape() {   # every option name, and every line that is neither one nor an entry
    awk '/^[ \t]*$/ || /^[ \t]*#/ { next }
         /^\/+[^\/]/ { match($0, /^\/+/); print "entry " RLENGTH; next }
         /^[ \t]*[a-z_]+:/ { k = $0; sub(/^[ \t]*/, "", k); sub(/:.*/, "", k); print "key " k; next }
         { print "line " $0 }' "$1" | LC_ALL=C sort -u
}
ln -s "$(in_slot /usr/bin/kdos-bootctl)" "$W/kdos-bootctl"
if menu "$W/menu-v03" "$BIN/kdos-bootctl" > "$W/menu-v03.log" 2>&1 &&
   menu "$W/menu-cand" "$SLOT/usr/lib/libc.so" --library-path "$SLOT/usr/lib" "$W/kdos-bootctl" \
       > "$W/menu-cand.log" 2>&1; then
    shape "$W/menu-v03/esp/limine.conf" > "$W/menu-v03.shape"
    shape "$W/menu-cand/esp/limine.conf" > "$W/menu-cand.shape"
    new=$(LC_ALL=C comm -13 "$W/menu-v03.shape" "$W/menu-cand.shape")
    [ -z "$new" ] && ok "the candidate's menu uses only what v0.3's writes: $(grep -c '^key' "$W/menu-cand.shape") option names" ||
        fail "the candidate's kdos-bootctl writes what v0.3's does not, unproven on Limine 12.9.0: $(echo $new)"
else
    sed 's/^/        /' "$W/menu-v03.log" "$W/menu-cand.log"
    fail "a fixture ESP's menu could not be written by both kdos-bootctls"
fi

echo
echo "==> /etc, carried by v0.3 and settled by the candidate"
# v0.3's carry reads the release lists of both roots, and the ISO's own names
# every /etc file its image held, so a file nobody edited takes the
# candidate's at the arm. The candidate's initramfs then runs its own
# kdos-bootctl settle on that root before init. The list is checked against the
# ISO's own /etc first, then the carry and the settle run on a copy of the
# slot's /etc from this unedited v0.3 root: no pair may be left whose kept file
# is v0.3's, and os-release must be the candidate's.
EL=$SR/usr/share/kdos/etc-pristine/image
if [ ! -f "$EL" ]; then
    fail "the ISO has no /usr/share/kdos/etc-pristine/image: every v0.3 machine keeps v0.3's /etc"
else
    bad=$(awk 'NR == FNR { if ($0 !~ /^#/) want[$2] = $1; next }
               ($2 in want) { if (want[$2] != $1) print $2; delete want[$2] }
               END { for (p in want) print p " (not on the ISO)" }' "$EL" "$W/v03-etc.sums" | LC_ALL=C sort)
    [ -z "$bad" ] && ok "the v0.3 list names $(grep -vc '^#' "$EL") files, each with the ISO's bytes" ||
        fail "the v0.3 list does not match the ISO's /etc: $(echo $bad)"
    CS=$W/carry-slot
    rm -rf "$CS"
    mkdir -p "$CS/usr/share/kdos"
    cp -a "$SLOT/etc" "$CS/etc"
    cp -a "$SLOT/usr/share/kdos/etc-pristine" "$CS/usr/share/kdos/"
    if ! "$BIN/kdos" image carry "$SR" "$CS" > "$W/carry.log" 2>&1; then
        sed 's/^/        /' "$W/carry.log"
        fail "v0.3's kdos image carry failed on a copy of the slot's /etc"
    else
        nkept=$(find "$CS/etc" -name '*.kdos-new' | wc -l)
        note "v0.3's carry left $nkept .kdos-new"
        "$SLOT/usr/lib/libc.so" --library-path "$SLOT/usr/lib" "$W/kdos-bootctl" settle "$CS" \
            > "$W/settle.log" 2>&1 || { sed 's/^/        /' "$W/settle.log"; fail "the candidate's kdos-bootctl settle failed"; }
        left=$(cd "$CS" && find etc -name '*.kdos-new' -print | while read -r n; do
                   d=${n%/*} b=${n##*/}
                   case $d in *.d) b=${b#.} ;; esac
                   k=$d/${b%.kdos-new}
                   [ -f "$k" ] || continue
                   h=$(sha256sum < "$k" | cut -d' ' -f1)
                   grep -qxF "$h  $k" "$W/v03-etc.sums" && echo "/$k"
               done | LC_ALL=C sort)
        [ -z "$left" ] && ok "after the settle no .kdos-new is beside a file that is v0.3's own" ||
            fail "after the settle, v0.3's copy stays in place of the candidate's: $(echo $left)"
        cmp -s "$CS/etc/os-release" "$SLOT/etc/os-release" &&
            ok "os-release is the candidate's: $(grep -m1 '^PRETTY_NAME=' "$CS/etc/os-release")" ||
            fail "after the settle, /etc/os-release is not the candidate's"
        if python3 "$REPO/script/lib/accounts.py" carried --table "$SLOT/ports/accounts" \
                --manifest "$CAND/image/kdos-image.manifest" "$SLOT" "$CS" > "$W/carried.log" 2>&1; then
            ok "$(sed 's/^accounts: //' "$W/carried.log")"
        else
            head -n 30 "$W/carried.log" | sed 's/^accounts: /        /'
            fail "after v0.3's carry, $(grep -c . "$W/carried.log") owner(s) of the image name another account or share a number"
        fi
        grep -q '^kdos:' "$CS/etc/passwd" && ok "a machine that kept the live account's name keeps it" ||
            fail "after v0.3's carry, a machine that kept the live account kdos has none"
    fi
    rm -rf "$CS"
fi

echo
echo "==> the SSH server, switched on in v0.3"
# `service enable sshd` deletes the marker the image ships. v0.3's carry copies
# files and leaves the slot's marker, so the candidate's trial boot asks the
# v0.3 slot (rcS, kdos-bootctl carry-services). The stand-in mount copies what
# the command reads of the other root.
SS=$W/services
rm -rf "$SS"
mkdir -p "$SS/run/usr/share/kdos" "$SS/slot/usr/share/kdos" "$SS/bin" "$SS/esp"
cp -a "$SR/etc" "$SS/run/etc"
cp -a "$SR/usr/share/kdos/etc-pristine" "$SS/run/usr/share/kdos/"
cp -a "$SLOT/etc" "$SS/slot/etc"
cp -a "$SLOT/usr/share/kdos/etc-pristine" "$SS/slot/usr/share/kdos/"
rm -f "$SS/run/etc/service.disabled/sshd"
printf '#!/bin/sh\nfor d; do :; done\ncp -R "%s/." "$d/"\n' "$SS/run" > "$SS/bin/mount"
printf '#!/bin/sh\nexit 0\n' > "$SS/bin/umount"
chmod +x "$SS/bin/mount" "$SS/bin/umount"
printf 'kdos_slot=b\n' > "$SS/cmdline"
svc() {
    env PATH="$SS/bin:$PATH" KDOS_BOOTSTATE="$SS/esp/bootstate" KDOS_CMDLINE="$SS/cmdline" \
        KDOS_SYSROOT="$SS/slot" KDOS_MOUNTS="$W/mounts" \
        "$SLOT/usr/lib/libc.so" --library-path "$SLOT/usr/lib" "$W/kdos-bootctl" "$@"
}
if ! "$BIN/kdos" image carry "$SS/run" "$SS/slot" > "$SS/log" 2>&1; then
    sed 's/^/        /' "$SS/log"
    fail "v0.3's carry failed on a machine with the SSH server on"
elif [ ! -e "$SS/slot/etc/service.disabled/sshd" ]; then
    ok "v0.3's carry leaves the SSH server on"
else
    svc set-slot a AAAA-1111 > "$SS/log" 2>&1 && svc set-slot b BBBB-2222 >> "$SS/log" 2>&1
    awk '/^active / { print "active   = a"; next } /^try / { print "try      = b"; next } { print }' \
        "$SS/esp/bootstate" > "$SS/bs" 2>>"$SS/log" && mv "$SS/bs" "$SS/esp/bootstate"
    svc carry-services >> "$SS/log" 2>&1
    if [ ! -e "$SS/slot/etc/service.disabled/sshd" ] && grep -q 'carry-services' "$SLOT/etc/init.d/rcS"; then
        ok "the candidate's trial boot switches the SSH server v0.3 had on, on again"
    else
        sed 's/^/        /' "$SS/log" | head -n 5
        fail "an update switches the SSH server off on every v0.3 machine that had it on"
    fi
fi
rm -rf "$SS"

echo
echo "==> /etc on a machine with one slot, updated in place by v0.3"
gate=$(python3 -I - "$PKGS" "$CAND/binhost/PACKAGES" "$W/moved/cand" <<'PY'
import glob, sys
def vr(path):
    out, p = {}, None
    for l in open(path, encoding="utf-8", errors="replace"):
        l = l.rstrip("\n")
        if l.startswith("P:"):
            p = l[2:]
            out[p] = ["", "1"]
        elif p and l[:2] in ("V:", "R:"):
            out[p]["VR".index(l[0])] = l[2:]
    return out
old, new = vr(sys.argv[1]), vr(sys.argv[2])
want = ("kdos-kpkg", "kdos-base-files")
for q in want:
    if q not in new:
        print(f"the candidate has no {q} package")
if "kdos-tools" in old and old["kdos-tools"] == new.get("kdos-tools"):
    print("kdos-tools is at v0.3's version and release, so v0.3 brings nothing in with it")
deps = {}
for k in glob.glob(sys.argv[3] + "/src/*/*/kpkgbuild"):
    r = {}
    for l in open(k, encoding="utf-8", errors="replace"):
        a, eq, b = l.partition("=")
        if eq and not l.startswith("#"):
            r.setdefault(a.strip(), b.split())
    if r.get("name"):
        deps[r["name"][0]] = r.get("depends", [])
for q in want:
    if q not in deps.get("kdos-tools", []):
        print(f"kdos-tools does not depend on {q}")
PY
)
if [ -n "$gate" ]; then
    while IFS= read -r l; do
        fail "$l: a one-slot machine keeps v0.3's /etc and kpkg"
    done <<< "$gate"
else
    OS=$W/oneslot-root
    rm -rf "$OS"
    mkdir -p "$OS/usr/share/kdos" "$OS/var/lib/kdos" "$OS/var/lib/kpkg" "$OS/ports"
    cp -a "$SR/etc" "$OS/etc"
    cp -a "$SR/usr/share/kdos/etc-pristine" "$OS/usr/share/kdos/"
    cp -a "$SR/var/lib/kpkg/db" "$OS/var/lib/kpkg/db"
    [ ! -f "$SR/var/lib/kdos/fs-manifest" ] || cp "$SR/var/lib/kdos/fs-manifest" "$OS/var/lib/kdos/"
    cp "$SR/ports/TREE" "$OS/ports/TREE"
    # A file whose default the candidate changed, edited here; and the marker.
    ed=$(awk 'NR == FNR { if ($0 !~ /^#/) was[$2] = $1; next } ($2 in was) && was[$2] != $1 { print $2 }' \
        "$EL" <(cd "$SLOT" && find etc -type f -readable -print0 | LC_ALL=C sort -z | xargs -0 -r sha256sum) |
        grep -vE '^etc/(os-release|kpkg\.conf|skel/|kdos/|init\.d/rcS$)' | grep -vE '\.d/' | head -n 1)
    [ -z "$ed" ] || echo '# edited on this machine' >> "$OS/$ed"
    rm -f "$OS/etc/service.disabled/sshd"
    irc=0
    for q in kdos-kpkg kdos-base-files; do
        f=$(awk -v p="$q" '$0 == "P:" p { s = 1; next } /^P:/ { s = 0 } s && /^F:/ { print substr($0, 3); exit }' "$CAND/binhost/PACKAGES")
        for x in "$f" "$f.sig"; do
            [ ! -f "$CAND/binhost/$x" ] || [ -f "$W/bhcache/$x" ] || cp "$CAND/binhost/$x" "$W/bhcache/$x"
        done
        env -u KDOS_TARGET -u KPKG_CC_ID -u CFLAGS -u CXXFLAGS -u LDFLAGS "${slotenv[@]}" \
            KPKG_CONF="$SR/etc/kpkg.conf" KPKG_ROOT="$OS" PORT_REPO="$repos" KPKG_KEYRING="$SR/etc/kdos/keys" \
            "${ASROOT[@]}" "$BIN/kpkg" binhost --root "$OS" "$W/bhcache" "$q" >> "$W/oneslot-etc.log" 2>&1 || irc=1
    done
    DEF=$OS/usr/share/kdos/etc-default
    if [ "$irc" != 0 ] || [ ! -d "$DEF" ]; then
        tail -n 20 "$W/oneslot-etc.log" | sed 's/^/        /'
        fail "v0.3's kpkg could not install kdos-kpkg and kdos-base-files"
    else
        stale=$(cd "$DEF" && find . -path '*/etc/*' -type f -printf '%P\n' | while read -r n; do
                    k=etc/${n#*/etc/}
                    [ "$k" != "$ed" ] && [ "$k" != etc/os-release ] && [ "$k" != etc/service.disabled/sshd ] || continue
                    cmp -s "$n" "$OS/$k" || echo "/$k"
                done | LC_ALL=C sort)
        [ -z "$stale" ] && ok "$(grep -c . <(find "$DEF" -path '*/etc/*' -type f)) defaults of an unedited v0.3 machine are the candidate's" ||
            fail "v0.3's copy stays in place of the candidate's: $(echo $stale | cut -c1-600)"
        if [ -z "$ed" ]; then
            note "no plain /etc file's default differs from v0.3's: the edited one is testing/selftest.sh's alone"
        elif tail -n1 "$OS/$ed" | grep -qx '# edited on this machine' && [ -f "$OS/$ed.kdos-new" ] &&
                grep -qx "/$ed" "$OS/var/lib/kdos/etc-kept"; then
            ok "an edited /$ed stays, with the candidate's beside it"
        else
            fail "an edited /$ed was replaced, or the candidate's default is not beside it"
        fi
        [ ! -e "$OS/etc/service.disabled/sshd" ] && ok "the SSH server v0.3 had on stays on" ||
            fail "an update in place switches the SSH server off"
        grep -qx "BUILD_ID=\"${want:0:12}\"" "$OS/etc/os-release" &&
            ok "os-release names the candidate's tree: $(grep -m1 '^PRETTY_NAME=' "$OS/etc/os-release")" ||
            fail "/etc/os-release does not name the candidate's tree"
        "$SLOT/usr/lib/libc.so" --library-path "$SLOT/usr/lib" "$OS/usr/bin/kpkg" --version > "$W/k-version" 2>&1 &&
            ok "the installed kpkg runs: $(head -n1 "$W/k-version")" ||
            fail "the kpkg v0.3 installed does not run"
    fi
    rm -rf "$OS"
fi

echo
echo "==> accounts a v0.3 machine removed, carried by v0.3 and by the candidate"
# The installer renames the live account kdos to the owner's name, or drops it
# on an OEM install, and an owner may remove a system account. v0.3's carry
# and the candidate's add to the slot every account file entry only the slot
# has and no list of the running root names; so on each
# machine below neither carry may bring back an account the machine removed
# (kdos, at the owner's uid 1000 with the public live password, first), or
# give two accounts one number. The machines are the ISO's /etc as the
# installer leaves it: `renamed` (kdos is ada), `oem` (kdos dropped, ada made
# at 1000 by the first-boot wizard) and `pruned` (renamed, and mosquitto
# removed). Each root carries its account lists, and each carry is held to
# every account they name. The candidate's runs from a copy of the slot made
# the same way, as on a machine installed from it.
AM=$W/accounts-machines
mkdir -p "$AM"
ln -sf "$(in_slot /usr/bin/kdos-bootctl)" "$W/kdos"
machine() {   # <etc dir> renamed|oem|pruned
    python3 -I - "$1" "$2" <<'PY'
import os, sys
etc, how = sys.argv[1], sys.argv[2]
for k in ("passwd", "group", "shadow", "gshadow", "subuid", "subgid"):
    p = os.path.join(etc, k)
    if not os.path.isfile(p):
        continue
    out = []
    for line in open(p, encoding="utf-8", errors="surrogateescape").read().splitlines():
        f = line.split(":")
        if how == "pruned" and f[0] == "mosquitto":
            continue
        if f[0] == "kdos":
            if how == "oem":
                continue
            f[0] = "ada"
            if k == "passwd" and len(f) > 5:
                f[5] = "/home/ada"
        if k in ("group", "gshadow") and len(f) >= 4:
            m = [x for x in f[-1].split(",") if x and not (how == "oem" and x == "kdos")]
            f[-1] = ",".join("ada" if x == "kdos" else x for x in m)
        out.append(":".join(f))
    if how == "oem":
        out += {"passwd": ["ada:x:1000:1000::/home/ada:/bin/bash"], "group": ["ada:x:1000:"],
                "shadow": ["ada:!:20000::::::"]}.get(k, [])
    open(p, "w", encoding="utf-8", errors="surrogateescape").write("\n".join(out) + "\n")
PY
}
for client in v0.3 candidate; do
    for how in renamed oem pruned; do
        M=$AM/$client-$how
        mkdir -p "$M/run" "$M/slot"
        if [ "$client" = v0.3 ]; then
            cp -a "$SR/etc" "$M/run/etc"
            mkdir -p "$M/run/usr/share/kdos"
            cp -a "$SR/usr/share/kdos/accounts-pristine" "$M/run/usr/share/kdos/"
        else
            cp -a "$SLOT/etc" "$M/run/etc"
            for f in passwd group shadow gshadow subuid subgid; do
                [ -f "$SLOT/etc/$f" ] && [ -f "$SR/etc/$f" ] || continue
                cp "$SR/etc/$f" "$M/run/etc/$f"
                python3 -I - "$SLOT/etc/$f" "$M/run/etc/$f" <<'PY'
import sys
new, run = sys.argv[1], sys.argv[2]
have = {l.split(":", 1)[0] for l in open(run, errors="surrogateescape") if ":" in l}
with open(run, "a", errors="surrogateescape") as o:
    for l in open(new, errors="surrogateescape"):
        if ":" in l and l.split(":", 1)[0] not in have:
            o.write(l)
PY
            done
            mkdir -p "$M/run/usr/share/kdos"
            cp -a "$SLOT/usr/share/kdos/accounts-pristine" "$M/run/usr/share/kdos/"
        fi
        machine "$M/run/etc" "$how"
        cp -a "$SLOT/etc" "$M/slot/etc"
        if [ "$client" = v0.3 ]; then
            "$BIN/kdos" image carry "$M/run" "$M/slot" > "$M/carry.log" 2>&1
        else
            "$SLOT/usr/lib/libc.so" --library-path "$SLOT/usr/lib" "$W/kdos" image carry "$M/run" "$M/slot" \
                > "$M/carry.log" 2>&1
        fi || { sed 's/^/        /' "$M/carry.log"; fail "$client's carry failed on the $how machine"; continue; }
        lists=$M/run/usr/share/kdos/accounts-pristine
        dup=$(for f in passwd group; do cut -d: -f3 "$M/slot/etc/$f" | sort | uniq -d | sed "s|^|$f:|"; done)
        if python3 "$REPO/script/lib/accounts.py" gained --lists "$lists" "$M/run" "$M/slot" > "$M/gained.log" 2>&1 &&
                [ -z "$dup" ]; then
            ok "$client's carry on the $how machine: no account it removed, no number named twice"
        else
            sed 's/^accounts: /        /' "$M/gained.log"
            fail "$client's carry gives the $how machine back an account it removed${dup:+, numbers named twice: $(echo $dup)}"
        fi
        # The new root's own settle, as its initramfs runs it before init:
        # every group only the slot brought whose image line names kdos is
        # ada's, the account numbered 1000, and names no kdos.
        if ! "$SLOT/usr/lib/libc.so" --library-path "$SLOT/usr/lib" "$W/kdos" image settle "$M/slot" > "$M/settle.log" 2>&1; then
            sed 's/^/        /' "$M/settle.log"
            fail "the candidate's settle failed after $client's carry on the $how machine"
        elif bad=$(python3 -I - "$M/run/etc/group" "$SLOT/etc/group" "$M/slot/etc/group" <<'PY'
import sys
def groups(p):
    out = {}
    for l in open(p, encoding="utf-8", errors="surrogateescape"):
        f = l.rstrip("\n").split(":")
        if len(f) == 4:
            out[f[0]] = [m for m in f[3].split(",") if m]
    return out
run, image, slot = (groups(p) for p in sys.argv[1:])
bad = []
for g, members in slot.items():
    if g in run or "kdos" not in image.get(g, []):
        continue
    if "kdos" in members or (g != "wheel" and "ada" not in members):
        bad.append(f"{g}:{','.join(members)}")
print(" ".join(bad))
PY
); [ -n "$bad" ]; then
            fail "after $client's carry and the candidate's settle, the $how machine's new groups are not ada's: $bad"
        else
            ok "$client's carry and the candidate's settle on the $how machine: the groups the slot brings are ada's"
        fi
    done
done
rm -rf "$AM"

finish
