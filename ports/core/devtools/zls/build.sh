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

export ZIG_GLOBAL_CACHE_DIR="$SRC_ROOT/zig-cache"
mkdir -p "$ZIG_GLOBAL_CACHE_DIR/p"

unpack_zig_dep() {
	mkdir -p "$ZIG_GLOBAL_CACHE_DIR/p/$2"
	tar xf "$PORT_SRC/zlsdep-$1.tar.gz" --strip-components=1 \
		-C "$ZIG_GLOBAL_CACHE_DIR/p/$2"
}
unpack_zig_dep known_folders known_folders-0.0.0-Fy-PJiDLAAB98m3uYUzatrTb2mO2fpvwx2zpSroEtfbO
unpack_zig_dep diffz         diffz-0.0.1-G2tlISvOAQDORzPTSxDgiKwlHuADKeJMdJrw4kRfLufj
unpack_zig_dep lsp_kit       lsp_kit-0.1.0-bi_PL9o2DADHS1PDra3MGz1MXnsboN_ewNvrc419z7Fb
unpack_zig_dep tracy         N-V-__8AAAZPdAGoNF3-tqKYHjTOa5QQ02rEWNvkDr-Vpl0C

zig build --system "$ZIG_GLOBAL_CACHE_DIR/p" -Doptimize=ReleaseSafe -Dcpu=baseline -Dpie=true --prefix "$PKG/usr"
strip --strip-debug "$PKG/usr/bin/zls"
