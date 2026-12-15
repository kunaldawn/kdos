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
#
# Give every account of the image the number ports/accounts gives it.
#
# THE BUILD NUMBERS AN ACCOUNT BY WHEN ITS PORT WAS INSTALLED: a port's
# postinstall.sh makes it with useradd -r, which takes the next free number,
# so build/fs's numbers follow the order of the build. A machine an A/B
# update reaches keeps the numbers its own release shipped, because the arm
# merges the running /etc/passwd and /etc/group into the slot by name, while
# every file of the slot keeps the number the image gave it: a directory the
# image gives to postgres would be radicale's there, and an account the slot
# alone has would share a number with an account of the machine. So the
# image takes its numbers from the table, which keeps every number a release
# shipped, and never from the build.
#
# script/lib/accounts.py apply renumbers the stage's /etc/passwd and
# /etc/group and re-owns every file of the stage whose owner or group moved,
# keeping setuid, setgid and capabilities, and stops the image on an account
# the table does not name, on a file with a POSIX ACL, and on a file owned
# by a number no account names that the table gives to one.
#
# The table is read at /ports, where the chroot binds the recipe tree; the
# walk enters no mount, so neither /ports nor /kdos is re-owned.
#
# It runs in the stage, after 017_stage.sh trimmed it, so it walks only the
# base, and before any step that reads an owner from /etc/passwd or writes
# /etc (the theme's greeter home, the homes, the initramfs's copy of the
# account files, the /etc release list). Under KDOS_IMAGE=full the stage is
# build/fs, which then keeps the table's numbers for the rest of the build.

set -e
source script/phases/70_image/phase.env

python3 /kdos/script/lib/accounts.py apply --root / --table /ports/accounts
