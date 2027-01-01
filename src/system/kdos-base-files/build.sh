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

FS="$PORT_SRC/fs"
DEF="$PKG/usr/share/kdos/etc-default/$name"

# The accounts, what names this machine, and the link 10_bootstrap makes.
OWN='etc/(passwd|group|shadow|gshadow|subuid|subgid|fstab|mtab|hostname|resolv\.conf)'
# The files of /etc/skel `kdos theme` writes.
THEMED='etc/skel/\.config/(btop/themes/kdos\.theme|mc/ini|starship\.toml|tmux/tmux\.conf)'

install -d "$DEF"
(cd "$FS" && find . \( -type f -o -type l \) | sed 's|^\./||' | LC_ALL=C sort) > "$DEF/paths"

while IFS= read -r rel; do
	case "$rel" in
	usr/lib64|root/*) continue ;;
	etc/*) to="$DEF/$rel" ;;
	usr/*) to="$PKG/$rel" ;;
	*) echo "fs/$rel is outside etc/, root/ and usr/" >&2; exit 1 ;;
	esac
	if [[ $rel =~ ^($OWN|$THEMED)$ ]]; then
		continue
	fi
	if [ -L "$FS/$rel" ]; then
		echo "fs/$rel is a link, which no rule here places" >&2
		exit 1
	fi
	mode=644
	[ ! -x "$FS/$rel" ] || mode=755
	case "$rel" in etc/udev/rules.d/*) mode=644 ;; esac
	install -Dm"$mode" "$FS/$rel" "$to"
done < "$DEF/paths"
