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

gcc $CFLAGS -O2 -std=gnu11 -Wall -Wextra -U_FORTIFY_SOURCE \
	-ffreestanding -fpie -fvisibility=hidden -fno-stack-protector \
	-fno-tree-loop-distribute-patterns -fno-asynchronous-unwind-tables \
	-static -no-pie -nostdlib -Wl,-z,noexecstack \
	-Wl,-Ttext-segment=0x200000000000 \
	-o ld-linux-x86-64.so.2 "$PORT_SRC"/stub.c $LDFLAGS

install -Dm755 ld-linux-x86-64.so.2 "$PKG/usr/lib/ld-linux-x86-64.so.2"
