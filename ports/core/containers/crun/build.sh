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

patch -p1 -i "$PORT_SRC/kill-all-without-cgroup.patch"
patch -p1 -i "$PORT_SRC/exec-outside-cgroup.patch"
./autogen.sh
./configure \
	--prefix=/usr \
	--disable-systemd \
	--enable-embedded-blake3 \
	--disable-criu \
	--disable-shared \
	--enable-static
make
make DESTDIR=$PKG install
