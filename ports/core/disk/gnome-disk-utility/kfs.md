## About

GNOME Disks is a graphical tool for managing drives. It partitions, formats, encrypts, images,
restores and benchmarks them, and reads their SMART data, the health record a drive keeps about
itself. It does all of this through [udisks2](#port-udisks2). It is a GTK 3 application installed
beside Plasma's own disk tools for what they do not do: writing and restoring whole-disk images and
benchmarking a drive. `gnome-disk-image-mounter` mounts an image file as a loop device, a device
that presents a file as if it were a disk.

## Flags

- `--wrap-mode=nodownload` — Fail the configure on a missing dependency instead of letting meson
  look for a subproject to fetch. A subproject is a dependency's source that meson builds along
  with the program.
- `-Dlogind=libelogind` — Link [elogind](#port-elogind)'s `libelogind` (upstream's choices are
  `libsystemd`, `libelogind` and `none`). Disks asks `sd-login` which seat its own session is on;
  a seat is one set of screen, keyboard and mouse. In its "attached to another seat" check, Disks
  leaves out a drive udisks tags with a different seat. A drive with no seat tag, which is every
  drive on a single-seat machine, is shown either way.
- `-Dgsd_plugin=false` — Build no plug-in for `gnome-settings-daemon`, which warns about failing
  disks in a GNOME session. KDOS runs no GNOME session.
- `-Dman=true` — Install the manual pages `gnome-disks(1)` and `gnome-disk-image-mounter(1)`,
  built with [libxslt](#port-libxslt) and [docbook-xsl](#port-docbook-xsl).

## Notes

`build.sh` removes `gnome-disk-image-mounter.desktop` and `gnome-disk-image-writer.desktop`. A
`.desktop` file is a desktop entry, the description of a program that menus and file managers read.
These two are hidden entries that exist only to claim `application/x-cd-image` and the raw
disk-image types. Installed, they would compete for those types with the handler `mimeapps.list`
names, and an image would open in whichever entry sorted first.

It also replaces upstream's `org.gnome.DiskUtility.desktop` with its own. The replacement is named
*Disks (GNOME)* so that the menu does not show two rows called *Disks*. It leaves out
`DBusActivatable=true`, the key that asks for a program to be started through D-Bus instead of by
its command, so the launcher runs the `gnome-disks` named in `Exec`.

`build.sh` removes `org.gnome.DiskUtility.service` from `/usr/share/dbus-1/services` for the same
reason. That file tells the session bus which command owns the name `org.gnome.DiskUtility`, and
with it installed the bus would start `gnome-disks --gapplication-service` for any program that
called the name. Upstream has no option that leaves it out. Without it Disks starts only from its
command, and still takes the name itself while it runs.

Upstream installs the icon as SVG only; `build.sh` renders it to PNG in three hicolor sizes with
[librsvg](#port-librsvg)'s `rsvg-convert`.
