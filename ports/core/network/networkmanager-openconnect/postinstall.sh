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


# nm-openconnect-service makes the tunnel device owned by nm-openconnect and
# runs openconnect as that account; without it openconnect runs as root, with
# the vpnc-script and every reply from the server handled by a root process.
#
# Everything is written under PKG_ROOT, the root kpkgadd is installing into:
# --root and an A/B update install into a tree that is not the running one, and
# an account made in / instead would be missing from the system that needs it.
#
# The guard reads PKG_ROOT's files: getent answers for the running root, not
# the tree being installed, and would let useradd run against an account the
# target already has.
root="${PKG_ROOT:-/}"
grep -q '^nm-openconnect:' "$root/etc/group" 2>/dev/null || groupadd -R "$root" -r nm-openconnect
grep -q '^nm-openconnect:' "$root/etc/passwd" 2>/dev/null || \
	useradd -R "$root" -r -g nm-openconnect -d /nonexistent -s /sbin/nologin nm-openconnect
