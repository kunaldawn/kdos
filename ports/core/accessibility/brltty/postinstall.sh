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
# BrlAPI admits a client through polkit's org.a11y.brlapi.write-display, and
# the rule build.sh installs grants that action to the brlapi group and to
# nobody else: without the group every BrlAPI client — brltty-clip included —
# is refused by the running daemon. The desktop account joins it only when the
# group is first made, so a user who later leaves it stays out across
# reinstalls: the account PKG_ROOT's passwd numbers 1000, which is the live
# account kdos in the image and the owner on an installed machine, whose
# installer renamed kdos and kept its number. The guard and the account are
# read from PKG_ROOT's files, because getent answers for the running root and
# not the tree being installed.
root="${PKG_ROOT:-/}"
owner=
if [ -f "$root/etc/passwd" ]; then
	while IFS=: read -r name _ uid _; do
		if [ "$uid" = 1000 ]; then
			owner=$name
			break
		fi
	done < "$root/etc/passwd"
fi
if ! grep -q '^brlapi:' "$root/etc/group" 2>/dev/null; then
	groupadd -R "$root" -r brlapi
	if [ -n "$owner" ]; then
		usermod -R "$root" -a -G brlapi "$owner"
	fi
fi
