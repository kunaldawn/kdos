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

root="${PKG_ROOT:-/}"
grep -q '^tor:' "$root/etc/group" 2>/dev/null || groupadd -R "$root" -r tor
grep -q '^tor:' "$root/etc/passwd" 2>/dev/null || \
	useradd -R "$root" -r -g tor -d /var/lib/tor -s /sbin/nologin tor

while IFS=: read -r n _ uid gid _; do
	[ "$n" = tor ] || continue
	chown "$uid:$gid" "$root/var/lib/tor"
	chmod 700 "$root/var/lib/tor"
done < "$root/etc/passwd"
