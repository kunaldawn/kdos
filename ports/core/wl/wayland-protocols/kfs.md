## About

A Wayland protocol is a description of the messages that a program and the compositor exchange.
The compositor is the program that draws the screen and places the windows. wayland-protocols is
the set of extensions to the Wayland protocol that is maintained beside the core protocol. It
holds `xdg-shell`, which every desktop window is, and the rest of the stable, staging and unstable
extensions (`text-input`, `linux-dmabuf`, `presentation-time`, `fractional-scale`, `tablet` and
many more).

Each protocol is written as an XML file, and the package is mostly those files, under
`/usr/share/wayland-protocols`. A pkg-config file, `wayland-protocols.pc`, tells a consumer where
that is through its `pkgdatadir` variable. A consumer runs [wayland](#port-wayland)'s
`wayland-scanner`, which turns a protocol's XML into C code, over the files it needs during its
own build.

The port generates one thing itself: a header of enumerations (named constants) per protocol,
`/usr/include/wayland-protocols/<protocol>-enum.h`. It makes these with
`wayland-scanner enum-header` whenever the scanner is installed, and in KDOS it always is.

In KDOS it is a build dependency of most programs that speak an extension:
[KWin](#port-kwin) on the server side, the Wayland backends of GTK 3, GTK 4 and SDL 3, Mesa, and [Xwayland](#port-xwayland).
Qt's Wayland platform and GLFW carry their own copies of the XML they use and do not depend on it.

## Flags

- `-Dtests=false` — Builds none of upstream's checks, which run every protocol through
  `wayland-scanner --strict` and compile the scanner's output. With tests on, configure requires
  `wayland-scanner`. With them off, it uses the scanner for the enumeration headers when it finds
  one, and carries on without it otherwise.

## Notes

The scanner checks each protocol file it reads against the Wayland DTD, the document that says how
a protocol's XML has to be laid out. The enumeration-header run does not pass `--strict`, so a file
that fails that check prints a warning and this build carries on. Only XML that the scanner cannot
parse stops it. The `--strict` runs, which turn the warning into an error, belong to the tests that
`-Dtests=false` leaves out.

A program built against an older copy of these files does not see a protocol added later, and a
newer protocol version in the XML does nothing until the compositor implements it. The version
that matters at run time is the one [KWin](#port-kwin) advertises, not the one installed here.
