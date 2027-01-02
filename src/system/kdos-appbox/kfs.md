## About

`kdos-appbox` runs applications KDOS does not compile, each in a [box](../../../docs/kdos/06-reference/glossary.md#box)
of its own: a rootless [podman](#port-podman) container. It is also `kdos-box`, `xdg-open` and the
command of every boxed application. See
[kdos-appbox](../../../docs/kdos/04-programs/kdos-appbox.md).

## Flags

- `-std=c11` — Comes after `$CFLAGS` and replaces the tree's `-std=gnu11`. `-D_GNU_SOURCE` keeps
  musl's POSIX and GNU declarations visible.

## Notes

- **Both links go to `/usr/local/bin`**, which `/etc/profile` puts before `/usr/bin`, so this
  `xdg-open` answers and not the one of [xdg-utils](#port-xdg-utils). That script is still needed: it
  is run, by its full path, when nothing here opens a file or a link.
- **Keep the `xdg-open` link in this package and not in `fs/`**, or a root filesystem could hold the link
  without the program.
- **`run-media.sh` and `mqueue.sh` are boot steps shipped here and not in `fs/`.** A machine updated in
  place keeps its old `rcS` but takes this package. Why each is needed is in
  [Mount points that must be right](../../../docs/kdos/03-architecture/boot-and-init.md#mount-points-that-must-be-right).
- **A box without its helpers does not fall back to an open one.** Without
  [kdos-boxinit](#port-kdos-boxinit) no pack box or store box starts. Without
  [kdos-boxsock](#port-kdos-boxsock) or [xdg-dbus-proxy](#port-xdg-dbus-proxy) the box starts and the
  launch is refused.
- **Without the catalogue file** `catalogue`, `install`, `export` and `import` stop, and Discover lists
  no boxed application.
- **Name only toolbox or distrobox images in `bases`.** A plain image has to install `sudo` from its
  mirrors at the first start.
- **Nothing in an AppImage may run on the host.** `unsquashfs` reads it in a
  [bubblewrap](#port-bubblewrap) sandbox. A DwarFS one is opened only inside its image build.
- **`kbuildsycoca6` is run after launchers are written**, if it is installed. Without it the menu shows
  them when kded next rebuilds its cache.
- **On a Plasma bump**, check that libnotificationmanager's `notification.cpp` still reads
  `X-Flatpak-RenamedFrom`. A boxed program's notification finds its icon by it.
- **An edit of the catalogue rebuilds this port**, and so does one of any library in `src/libs`.
