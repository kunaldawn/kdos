## About
Qt is a toolkit: a set of libraries a program uses to draw its windows, buttons and menus, and to
reach the network, databases and printers. [Qt 5]{.idx} is the previous major release of Qt. KDOS
keeps it for the ports that build against Qt 5 only.

`qt5-qtbase` is the first module of Qt 5. It holds:

- the libraries QtCore, QtGui, QtWidgets, QtNetwork, QtSql, QtDBus, QtOpenGL and QtPrintSupport;
- the build tools, among them `qmake`, the program that writes a Qt project's makefiles;
- the X11 platform plugin. A platform plugin is the part of Qt that talks to the display server,
  the program that puts windows on the screen.

The Wayland plugin is a separate port, [qt5-qtwayland](#port-qt5-qtwayland). Qt 5 installs
everything under `qt5` names, `/usr/lib/qt5`, `/usr/include/qt5` and `/usr/share/qt5`, so it sits
beside [qt6-qtbase](#port-qt6-qtbase) without sharing a path.

Qt 5's QtNetwork does not compile against OpenSSL 4, which is the tree's `openssl`. So this port
builds and links against the OpenSSL 3 runtime that [openssl3](#port-openssl3) installs (see
[A second version beside the first](../../../../docs/kdos/05-developer/writing-ports.md#a-second-version-beside-the-first)).

## Flags
- `./config` — OpenSSL's configure script, run in the OpenSSL source unpacked from the recipe's
  second source and followed by `make build_generated`. Together they generate OpenSSL 3's
  headers, `opensslv.h` and `configuration.h` among them, with the same configuration
  [openssl3](#port-openssl3) is built with, and build nothing else. The recipe needs them because
  `openssl3` installs no headers, and the tree's own headers are OpenSSL 4's.
- `CPATH` — an environment variable that lists extra directories the compiler searches for
  headers. It is set to that OpenSSL's `include` directory, so the compiler finds OpenSSL 3's
  headers ahead of the OpenSSL 4 headers in `/usr/include`.
- `OPENSSL_LIBS` — the libraries QtNetwork links for OpenSSL, given by path as
  `/usr/lib/libssl.so.3 /usr/lib/libcrypto.so.3`. This links QtNetwork to the OpenSSL 3 runtime;
  `-lssl` would find OpenSSL 4's `libssl.so`. Nothing else a Qt 5 process loads may bring
  OpenSSL 4 into it, because the loader of musl, the tree's C library, has one symbol namespace
  and the two `libcrypto` sonames (the names the libraries are loaded under) would resolve each
  other's calls.
- `-openssl-linked` — link OpenSSL at build time rather than load it at run time. With `-dtls`
  and `-ocsp`, QtNetwork also gets DTLS (TLS over datagram sockets) and OCSP stapling (a server's
  proof, sent with its certificate, that the certificate is not revoked).
- `-no-feature-gssapi` — no SPNEGO or Kerberos authentication in QtNetwork. It is off because
  [krb5](#port-krb5), the library that provides it, links OpenSSL 4.
- `-no-sql-psql` — no PostgreSQL driver, because `libpq` links OpenSSL 4. With `-no-sql-mysql`,
  `-no-sql-odbc`, `-no-sql-tds`, `-no-sql-db2`, `-no-sql-ibase`, `-no-sql-oci` and
  `-no-sql-sqlite2` the other database drivers are off too, so SQLite
  (`-sql-sqlite -system-sqlite`) is the one SQL driver.
- `-confirm-license` — with `-opensource`: accept the open-source licence without the interactive
  question.
- `-optimized-qmake` — upstream's other name for `-optimized-tools`: build `qmake` and the other
  host tools optimised even in a debug build. This build is `-release`, which optimises them
  already, so the switch changes nothing here; configure reports it as not useful in release mode.
- `-archdatadir /usr/lib/qt5` — with `-bindir`, `-libexecdir`, `-plugindir`, `-importdir`,
  `-qmldir`, `-headerdir`, `-datadir`, `-translationdir`, `-docdir` and `-examplesdir`: put every
  Qt 5 path under a `qt5` directory. `-sysconfdir /etc/xdg` is where `QSettings`, Qt's settings
  class, looks for system-wide settings.
- `-no-rpath` — no `RPATH` in Qt's libraries and tools, and none added by `qmake` to what it
  links. An `RPATH` is a library search path recorded inside a binary. None is needed, because
  every Qt library is in `/usr/lib`.
- `-no-pch` — no precompiled headers, which are headers compiled once and reused by later
  compiles.
- `-no-reduce-relocations` — do not link the Qt libraries with `-Bsymbolic-functions`, a linker
  option that binds a library's calls to its own functions when the library is linked. With it
  on, Qt's headers refuse to compile a program that is not built with `-fPIC`.
- `-no-separate-debug-info` — no split-off debug files. This is upstream's default, named.
- `-no-mimetype-database` — leave out Qt's built-in copy of the freedesktop.org MIME database,
  the table that maps a file to its type. Qt reads the system one instead, which
  [shared-mime-info](#port-shared-mime-info) installs.
- `-dbus-linked` — link QtDBus to libdbus at build time, rather than loading it at run time.
- `-system-doubleconversion` — with `-system-pcre`, `-system-zlib`, `-system-freetype`,
  `-system-harfbuzz`, `-system-libpng`, `-system-libjpeg` and `-system-sqlite`: use the tree's
  libraries rather than the copies in Qt's source.
- `-qt-libmd4c` — use the copy of md4c, the Markdown parser, in Qt's source, since md4c is not a
  port.
- `-no-journald` — with `-no-syslog`: Qt's log messages go to standard error. They do not go to
  the systemd journal, which KDOS does not have, or to syslog.
- `-no-libproxy` — no proxy lookup through [libproxy](#port-libproxy), which is not in `depends`,
  the recipe's list of the packages this one needs.
  `-system-proxies` keeps the proxy settings read from the environment, which is upstream's
  default.
- `-no-sctp` — no SCTP sockets. This is upstream's default, named.
- `-opengl desktop` — with `-egl` and `-vulkan`: build Qt's graphics support for desktop OpenGL,
  EGL and Vulkan.
- `-xcb` — the X11 platform plugin. `-xcb-xlib`, `-no-bundled-xcb-xinput`, `-xkbcommon`,
  `-feature-xkbcommon-x11`, `-feature-xcb-glx-plugin` and `-feature-xcb-egl-plugin` give it the
  system's XInput, keyboard handling through xkbcommon, and both its GLX and EGL OpenGL
  integrations. Each is named so that a missing library stops the configure.
- `-no-feature-xcb-sm` — no X session management through libSM; libSM is not in `depends`.
- `-no-eglfs` — with `-no-gbm`, `-no-kms`, `-no-linuxfb`, `-no-directfb` and `-no-feature-vnc`:
  build none of the platform plugins that draw without a window system or serve the screen over
  VNC. Qt 6 is built the same way (see
  [How Qt 6 is built](../../../../docs/kdos/05-developer/writing-ports.md#how-qt-6-is-built)).
- `-libudev` — with `-evdev`, `-libinput` and `-mtdev`: input device support, named. `-no-tslib`
  leaves out tslib, which is not a port.
- `-feature-accessibility-atspi-bridge` — the AT-SPI bridge. AT-SPI is the interface through
  which a screen reader reads a program's windows, and without the bridge no Qt 5 program is
  visible to a screen reader.
- `-no-gtk` — no GTK 3 platform theme. Qt 5 applications take the desktop's colours from the
  qt5ct files `kdos theme` writes.
- `EXTRA_LFLAGS="$LDFLAGS"` — on the `make` line: pass the tree's link flags to the bootstrap
  build of `qmake`. That build's makefile reads this variable and leaves it undefined. Without it
  `qmake` would be linked without `BIND_NOW`, the setting that makes the loader resolve every
  symbol when the program starts.

## Patches
- `qt5-base-cflags.patch` — makes the GCC mkspecs (qmake's per-compiler files of build settings) take their release compile and link flags from the environment's `CPPFLAGS`, `CFLAGS`, `CXXFLAGS` and `LDFLAGS`, and their debug flags from `DEBUG_CFLAGS` and `DEBUG_CXXFLAGS`, when those are set. They fall back to upstream's optimisation flag, `-g` and `-Wl,-O1` only when the variables are empty. Qt, and every `qmake` project built in the tree's environment, then compile with the tree's flags.
- `lfs64.patch` — makes Qt's POSIX platform header map its file calls to the plain names, `stat`, `open`, `lseek`, `mmap` and the rest, rather than their `*64` forms. musl's `off_t`, the type that holds a position in a file, is 64 bits already, and musl declares the `*64` names only under `_LARGEFILE64_SOURCE`, so code that includes the header would otherwise fail to compile.
- `egl-x11.patch` — replaces the body of the configure test for EGL on X11 with `return 0;`. The original test opens an X display and creates a window. The patched test passes whenever `EGL/egl.h` and `X11/Xlib.h` compile and link together, and the X11 plugin is built with its EGL integration.
- `qt-musl-iconv-no-bom.patch` — makes QtCore's iconv codec, which converts text between encodings, treat a Linux system without glibc as it treats FreeBSD. It names the byte order in the UTF-16 encoding, `UTF-16LE` here, rather than hand iconv a byte order mark to read it from.

## Notes
After the install, `build.sh` links every tool in `/usr/lib/qt5/bin` into `/usr/bin` with a
`-qt5` suffix, such as `moc-qt5` and `uic-qt5`. A name with an extension takes the suffix before
the extension, so `syncqt.pl` becomes `syncqt-qt5.pl`. `build.sh` links `qmake` under its plain
name as well, since Qt 6 puts only `qmake6` in `/usr/bin`.

The installed `qmake` needs one more step. Its bootstrap makefile puts `-g`, the compiler flag
that adds debug information, on every compile line. It takes its other compile flags from the
mkspec's plain assignments rather than from the tree's `CFLAGS`. So `build.sh` runs
`strip --strip-debug` on the installed `qmake`, and fails the build if the file still carries
`.debug_info`.
