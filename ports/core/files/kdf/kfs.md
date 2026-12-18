## About

KDiskFree shows how full each disk is. It lists every mounted filesystem with its type, size, free
space, usage bar and mount point, the folder where the filesystem appears. It also mounts or
unmounts the entries of `/etc/fstab`, the system's table of filesystems, with a click.

The port installs three front ends over one private library:

- the `kdf` window;
- `kwikdisk`, a tray icon with the same list as a menu;
- a Storage Devices page for System Settings.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Requires [kdoctools](#port-kdoctools), which
  builds the handbook. Upstream looks for it as optional. Once it is required, a missing one stops
  the configure instead of leaving the handbook out.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

KDiskFree does not measure or mount the disks itself. It runs command-line tools from two
packages, and both are in `depends`.

The list is the output of `df -kT`, run as a child process and parsed by column. The mount points
are read from `/etc/fstab`. The `-T` column is what gives each row its type, so the program needs
a `df` that has it. [coreutils](#port-coreutils)' `df` in `/usr/bin` does, and coreutils is in
`depends` for run time only.

Mounting runs `mount %d` and unmounting runs `umount %d`, through the shell command line kdf
builds. [util-linux](#port-util-linux) answers both commands. An ordinary user can mount only the
`fstab` entries marked `user`.

The tray icon is a StatusNotifierItem, the desktop protocol for tray icons. `kwikdisk` therefore
shows only where a tray host is running, as it is in the Plasma panel.
