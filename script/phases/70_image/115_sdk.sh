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
#
# Write the KDOS SDK container image, when asked.
#
# `make build KDOS_SDK_IMAGE=1` writes build/sdk/kdos-sdk-<tag>.tar.xz and
# its .sha256: the image `docker load` and `podman load` read as
# localhost/kdos-sdk:<tag>, which runs the build (`make build`) and the
# vendoring toolchains of ports/fetch. script/lib/ociimage.py writes it, so
# the same tree gives the same bytes and no container engine is needed here.
#
# THE IMAGE IS ports/sdk's SET, READ FROM /kdos/build/fs. The packages are
# script/lib/imageset.py --seeds ports/sdk over build/fs's database; the
# step fails when one of the set is not installed, since an image without it
# fails the first build that execs it. Every file is the one build/fs holds,
# so the image is right whether or not 017_stage.sh has made / the trimmed
# base, which carries no compiler. The image takes, beside the packages' own
# files:
#   - each package's database entries, so `kpkg list` inside is truthful;
#   - /usr/bin/kpkg, its four links and /etc/kpkg.conf, which
#     10_bootstrap/120_kpkg.sh installs: kdos-kpkg, which owns the first
#     five, is not in the closure;
#   - the fs/ files a shell and a build read (passwd, group, os-release,
#     profile, hosts, nsswitch.conf, shells, the loader's path);
#   - the top-level links and the empty directories of the root, and
#     /workspace, where the Makefile mounts the repository.
# linux's boot/ and modules are left out: the build needs its headers only.
#
# THE TAG IS THE RELEASE, KDOS_GIT_RELEASE, for a clean tagged checkout;
# otherwise the commit, with -dirty after it for a checkout with changes, so
# an image never carries a release's name it was not built from. The labels
# org.opencontainers.image.version and .revision carry the tag and the
# commit, and io.kdos.toolchain.{rust,go,node,ghc,cabal} the versions of the
# rust, go, nodejs, ghc and cabal-install packages inside, which is how a
# tree tells whether an image vendors with its own toolchains.
#
# THE FILE IS REPLACED WHOLE, and an earlier tag's image beside it stays.
# Writing it costs about two and a half minutes on 16 threads: the layer is
# about 3.5 GB before xz and the archive about 650 MB.

set -e
source script/phases/70_image/phase.env

if [ "${KDOS_SDK_IMAGE:-0}" != 1 ]; then
    echo "[sdk] off — make build KDOS_SDK_IMAGE=1 writes one"
    exit 0
fi

FS=/kdos/build/fs
DB=$FS/var/lib/kpkg/db
OUT=/kdos/build/sdk
IMAGESET=(python3 /kdos/script/lib/imageset.py --tree /kdos --seeds ports/sdk)

if [ -n "${KDOS_GIT_RELEASE:-}" ]; then
    tag=$KDOS_GIT_RELEASE
elif [ -n "${KDOS_GIT_COMMIT:-}" ]; then
    tag=$KDOS_GIT_COMMIT
    [ "${KDOS_GIT_DIRTY:-0}" != 1 ] || tag+=-dirty
else
    echo "FATAL: [sdk] neither KDOS_GIT_RELEASE nor KDOS_GIT_COMMIT is set; the image has no name" >&2
    exit 1
fi

check=$("${IMAGESET[@]}" --check)
want=$(printf '%s\n' "$check" | sed -n 's/.*, \([0-9]*\) ports in the closure.*/\1/p')
mapfile -t pkgs < <("${IMAGESET[@]}" --root "$FS" --keep)
if [ "${#pkgs[@]}" != "$want" ]; then
    echo "FATAL: [sdk] ports/sdk's closure is $want ports and build/fs holds ${#pkgs[@]} of them" >&2
    exit 1
fi

ver() {
    local v=
    [ ! -f "$DB/$1" ] || read -r v _ < "$DB/$1" || true
    [ -n "$v" ] || { echo "FATAL: [sdk] $1 is not installed in build/fs" >&2; exit 1; }
    printf '%s\n' "$v"
}
rust_v=$(ver rust)
go_v=$(ver go)
node_v=$(ver nodejs)
ghc_v=$(ver ghc)
cabal_v=$(ver cabal-install)

mkdir -p "$OUT"
list=$OUT/.kdos-sdk-$tag.list
trap 'rm -f "$list"' EXIT
{
    for p in "${pkgs[@]}"; do
        tail -n +2 "$DB/$p" | grep -Ev '^\./(boot|lib/modules|usr/lib/modules)(/|$)' || true
        echo "./var/lib/kpkg/db/$p"
        for d in .files .needs .pkgsha .recipe; do
            [ ! -e "$DB/$d/$p" ] || echo "./var/lib/kpkg/db/$d/$p"
        done
    done
    for f in usr/bin/kpkg usr/bin/kpkgadd usr/bin/kpkgbuild usr/bin/kpkgdel \
             usr/bin/kpkgdepends etc/kpkg.conf \
             etc/passwd etc/group etc/os-release etc/profile etc/hosts \
             etc/nsswitch.conf etc/shells etc/ld-musl-x86_64.path \
             bin sbin lib lib64 tmp var/tmp root home dev proc sys run kdos ports; do
        [ ! -e "$FS/$f" ] && [ ! -L "$FS/$f" ] || echo "./$f"
    done
} > "$list"

python3 /kdos/script/lib/ociimage.py --root "$FS" --list "$list" \
    --name "localhost/kdos-sdk:$tag" --out "$OUT/kdos-sdk-$tag.tar.xz" \
    --epoch "$SOURCE_DATE_EPOCH" \
    --label "org.opencontainers.image.version=$tag" \
    --label "org.opencontainers.image.revision=${KDOS_GIT_COMMIT:-}" \
    --label "org.opencontainers.image.source=https://github.com/kunaldawn/kdos" \
    --label "io.kdos.toolchain.rust=$rust_v" \
    --label "io.kdos.toolchain.go=$go_v" \
    --label "io.kdos.toolchain.node=$node_v" \
    --label "io.kdos.toolchain.ghc=$ghc_v" \
    --label "io.kdos.toolchain.cabal=$cabal_v" \
    --env PATH=/usr/bin:/usr/sbin --env LANG=C.UTF-8 \
    --workdir /workspace --cmd /workspace/script/kdosbuild.sh \
    --dir workspace:0755

( cd "$OUT" && sha256sum "kdos-sdk-$tag.tar.xz" > "kdos-sdk-$tag.tar.xz.sha256" )
echo "[sdk] $OUT/kdos-sdk-$tag.tar.xz ($(stat -c %s "$OUT/kdos-sdk-$tag.tar.xz") bytes, ${#pkgs[@]} packages)"
echo "[sdk] load it with: xz -dc build/sdk/kdos-sdk-$tag.tar.xz | docker load"
