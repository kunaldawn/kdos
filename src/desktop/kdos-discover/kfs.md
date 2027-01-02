## About

This port makes [Discover](#port-discover) the software centre of KDOS. It installs the backend that
lists ports, packs, boxes and Debian applications, the tray notifier for system updates, the program that
writes the catalogue of ports, and the two programs that install ports as root. See
[Discover](../../../docs/kdos/04-programs/discover.md#changing-the-backend).

## Flags

- `-I"$LIBS/libkbase"`, `"$LIBS"/libkbase/*.c` — The two root programs are C over libkbase, and link no
  Qt.
- `-DKPH_BUILD` — Compiles `kdos-ports-helper.c` a second time as `kdos-ports-builder`. pkexec chooses the
  polkit action by the program's path, and a build must ask for the password every time.

## Notes

- **It fits one release of Discover.** On every bump, a point release too, test the backend and the
  notifier again and change `KDOS_DISCOVER_VERSION` in `CMakeLists.txt`. Discover skips a plugin of another
  version without an error.
- **The notifier must never fetch.** Ask kdos-sysupdated for its `State` and not for `CheckNew`, which
  reaches the network at every login.
- **Give every resource an `appstreamId`.** Discover's lists drop each one whose id an earlier one has, and
  that includes an empty id.
- **A port the binary host has is two resources with one id, always**, prebuilt and from source. If one
  came and went with the install, the open page would lose its source picker. A list may hold only one of
  them, because its sort decides which one Discover keeps.
- **Answer a link only after the first refresh has landed**, and an `appstream://` one only after the
  AppStream pool has loaded too. Discover asks for both before that, and "no entry" is final.
- **Read ports from `kdos-ports.xml` and `kdos-binhost.xml`, not from the pool.** The pool merges a port
  and a Debian application of the same id into one.
- **KRunner searches the pool and not this backend.** `debian-exclude` reaches it only through the file
  that `kdos-discover-catalog --debian-exclude` writes at the image step
  [`086_swcatalog.sh`](../../../docs/kfs/15-image/086-swcatalog.md).
- **A catalogue with no `KDOS::BareEntry` mark must still be read.** A published binary host can have one.
  Read by the mark alone, it would list LibreOffice as Base.
- **Never grant `/usr/bin/kdos` to pkexec.** A grant names a program and at most its first argument, so it
  would allow every subcommand. An action of the helper names its verb in `exec.argv1`, or it would match
  both verbs.
- **Cancel is closing the helper's standard input.** The helper is root, so Discover cannot signal it. A
  helper started with `/dev/null` as its input cancels at once.
- **Read pkexec's 126 and 127 as its own answer only before the helper's first line.** After that they are
  the helper's failures.
- **A box named `deb.<package>` is a Debian application, with each `+` as `_`, and `appimage.<id>` is an
  AppImage.** kdos-appbox makes the names, and the backend reads them back.
  [kdos-appimage](#port-kdos-appimage) installs the second kind.
- **The tests need Qt's test library and run in the development container only**, through
  `testing/plasmatest.sh`.
