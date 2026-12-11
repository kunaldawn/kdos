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

mkdir .kdos-vendor
tar xf $PORT_SRC/${name}-vendor-${version}.tar.xz -C .kdos-vendor
export CARGO_HOME="$PWD/.kdos-vendor/.cargo"
export CARGO_NET_OFFLINE=true
export RUSTFLAGS="-C target-feature=-crt-static"
export PCRE2_SYS_STATIC=0
export FISH_BUILD_DOCS=1

patch -p1 -i "$PORT_SRC/cmake-install-code.patch"
patch -p1 -i "$PORT_SRC/firejail-comment-usr-etc.patch"

cmake -B build \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_INSTALL_PREFIX=/usr \
	-DCMAKE_INSTALL_SYSCONFDIR=/etc \
	-DFISH_USE_SYSTEM_PCRE2=ON \
	-DWITH_MESSAGE_LOCALIZATION=OFF \
	-DWITH_DOCS=OFF
cmake --build build --target all sphinx-manpages
readelf -d build/fish | grep -q 'NEEDED.*\[libpcre2-32\.so\.0\]'
DESTDIR=$PKG cmake --install build

install -Dm644 /dev/stdin "$PKG/etc/fish/conf.d/kdos-profile.fish" <<'FISH'
if status is-login
    for _kdos_env in (/bin/sh -c '. /etc/profile >/dev/null 2>&1; env -0' </dev/null | string split0)
        set -l _kdos_kv (string split -m 1 = -- $_kdos_env)
        switch $_kdos_kv[1]
            case PATH
                fish_add_path --append --path (string split : -- $_kdos_kv[2])
            case PWD OLDPWD SHLVL _ LINES COLUMNS
            case '*'
                set -gx $_kdos_kv[1] $_kdos_kv[2]
        end
    end
    set -e _kdos_env
end
FISH

install -Dm644 /dev/stdin "$PKG/etc/fish/conf.d/atuin.fish" <<'FISH'
if status is-interactive; and command -q atuin
    atuin init fish --disable-up-arrow | source
end
FISH
