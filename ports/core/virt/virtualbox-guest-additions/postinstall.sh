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

# Everything is written under PKG_ROOT, the root kpkgadd is installing into:
# --root and an A/B update install into a tree that is not the running one.
#
# VBoxService mounts every shared folder marked for automount owned by root
# and the group vboxsf, mode 0770; without the group it logs that it is
# missing and mounts them with gid 0, readable by root alone. The desktop
# account joins it only when the group is first made, so a user who later
# leaves it stays out across reinstalls. The guard reads PKG_ROOT's files,
# because getent answers for the running root and not the tree being
# installed.
root="${PKG_ROOT:-/}"
if ! grep -q '^vboxsf:' "$root/etc/group" 2>/dev/null; then
	groupadd -R "$root" -r vboxsf
	grep -q '^kdos:' "$root/etc/passwd" 2>/dev/null && \
		usermod -R "$root" -a -G vboxsf kdos
fi
