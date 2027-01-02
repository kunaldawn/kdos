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

tar xf "$PORT_SRC/$name-vendor-$version.tar.xz"

export CARGO_HOME="$SRC_ROOT/.cargo"
export RUSTFLAGS="-C target-feature=-crt-static"

cargo build --release --frozen --offline --package krokiet --features heif
readelf -d target/release/krokiet | grep -q 'NEEDED.*\[libheif.so'

install -Dm755 target/release/krokiet "$PKG/usr/bin/krokiet"
install -Dm644 data/io.github.qarmin.krokiet.desktop -t "$PKG/usr/share/applications"
install -Dm644 data/io.github.qarmin.krokiet.metainfo.xml -t "$PKG/usr/share/metainfo"
install -Dm644 data/icons/io.github.qarmin.krokiet.svg -t "$PKG/usr/share/icons/hicolor/scalable/apps"
install -Dm644 krokiet/LICENSE_GPL_APP krokiet/LICENSE_MIT_CODE krokiet/LICENSE_CC_BY_4_ICONS krokiet/LICENSE_CC_BY_4_AUDIO_FILES -t "$PKG/usr/share/licenses/$name"
