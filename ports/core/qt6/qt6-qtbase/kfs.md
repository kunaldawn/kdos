## About
[Qt 6]{.idx} is a C++ application toolkit: the library a program uses to draw its windows, buttons
and menus and to reach the network, files and databases. KDE's applications, and many others in
the tree, are written in it.

`qt6-qtbase` is its first module. It holds:

- the libraries QtCore, QtGui, QtWidgets, QtNetwork, QtSql, QtDBus, QtOpenGL, QtPrintSupport and
  QtConcurrent;
- the build tools (`moc`, `rcc`, `uic`, `qmake6`);
- the platform plugins that put a window on a screen.

Every other `qt6-*` port builds on it and inherits its install layout. It is the desktop's toolkit
as well: Plasma, KDE Frameworks and KDOS's own desktop code are Qt 6, while KDOS's system programs,
its root daemons and the `libk*` libraries link no toolkit (see
[The desktop is KDE Plasma](../../../../docs/kdos/01-philosophy/principles.md#the-desktop-is-kde-plasma)).

What this recipe decides for the whole Qt 6 set, and why, is in
[How Qt 6 is built](../../../../docs/kdos/05-developer/writing-ports.md#how-qt-6-is-built). The
bullets below go through the same decisions one switch at a time.

## Flags
- `-DINSTALL_BINDIR=lib/qt6/bin` — with the other `INSTALL_` paths, sets where Qt 6 is installed:
  its tools in `/usr/lib/qt6/bin`, its plugins, QML and mkspecs under `/usr/lib/qt6`, its headers
  in `/usr/include/qt6` and its data in `/usr/share/qt6`. Qt 5's files then sit beside them under
  `qt5` names. Every other Qt 6 module reads these paths from this one.
- `-DINSTALL_PUBLICBINDIR=bin` — links each user-facing tool into `/usr/bin` with a `6` suffix,
  such as `qmake6`, so it does not take a Qt 5 tool's name.
- `-DINSTALL_SYSCONFDIR=/etc/xdg` — where `QSettings`, Qt's class for stored settings, looks for
  system-wide settings files.
- `-DQT_DISABLE_RPATH=ON` — with `-DFEATURE_rpath=OFF`: no `RPATH` in Qt's own libraries and
  tools, and none added by `qmake6` to what it links. An `RPATH` is a list of directories, stored
  in a binary, where the loader looks for the libraries that binary needs. Every Qt library is in
  `/usr/lib`, so an entry would only add a lookup, and the
  [package lint](../../../../docs/kfs/17-appendices/glossary.md#package-lint) warns on each.
- `-DQT_QPA_PLATFORMS="wayland;xcb"` — the build's default platform plugins. The first, Wayland,
  is compiled in as the default platform. With no `QT_QPA_PLATFORM` set, Qt tries Wayland when
  `WAYLAND_DISPLAY` is set or `XDG_SESSION_TYPE` is `wayland`. It tries the X11 plugin, which runs
  under Xwayland, when `DISPLAY` is set. Wayland comes first. The session sets `QT_QPA_PLATFORM`
  to the same list, so X11 is used only by a program that asks for it or when Wayland cannot
  start.
- `-DINPUT_opengl=desktop` — with `-DFEATURE_opengl_desktop=ON`: desktop OpenGL through
  [libglvnd](#port-libglvnd), rather than OpenGL ES 2.
- `-DINPUT_publicsuffix=qt` — uses the copy of the Public Suffix List compiled into QtNetwork.
  `QNetworkCookieJar` checks a cookie's domain against that list. Upstream's Linux default also
  looks for a system copy at run time, `publicsuffix/public_suffix_list.dafsa` under the XDG data
  directories, and no port installs one.
- `-DFEATURE_relocatable=OFF` — Qt finds its plugins and data at the fixed paths it was configured
  with, not relative to wherever `libQt6Core` is loaded from.
- `-DFEATURE_reduce_relocations=OFF` — no `-Bsymbolic-functions` link of the Qt libraries. With
  the feature on, Qt's headers stop the compile of every program that is not built with `-fPIC`,
  so a PIE executable built as `-fPIE` would fail.
- `-DFEATURE_wayland=ON` — with `xcb`, `xlib`, `xcb_xlib`, `xkbcommon`, `xkbcommon_x11`,
  `system_xcb_xinput`, `xcb_glx_plugin`, `xcb_egl_plugin`, `opengl`, `egl`, `egl_x11`, `gbm`, `kms`
  and `vulkan`: the Wayland and X11 platform plugins and their OpenGL, EGL and Vulkan integration.
  Each is named so that a missing library stops the configure instead of dropping the backend.
- `-DFEATURE_xcb_sm=OFF` — no X session management through libSM in the X11 plugin. Upstream
  builds it whenever libSM is found, and libSM is not in `depends`.
- `-DFEATURE_eglfs=OFF` — with `-DFEATURE_linuxfb=OFF`, `-DFEATURE_vnc=OFF`,
  `-DFEATURE_vkkhrdisplay=OFF` and `-DFEATURE_directfb=OFF`: none of the platform plugins that
  draw without a window system, straight to the card or the framebuffer, or serve the screen over
  VNC. Every Qt program on this desktop runs under the compositor, through the Wayland plugin or
  through the X11 one under Xwayland.
- `-DFEATURE_tslib=OFF` — no touchscreen input through tslib, which is not a port.
- `-DFEATURE_libinput=ON` — with `mtdev`, `evdev` and `libudev`: Qt's input device support through
  [libinput](#port-libinput), [mtdev](#port-mtdev) and [eudev](#port-eudev). They are named so
  that the configure stops on a missing library.
- `-DFEATURE_accessibility_atspi_bridge=ON` — the AT-SPI bridge through
  [at-spi2-core](#port-at-spi2-core). Without it no Qt program is visible to a screen reader.
- `-DFEATURE_dbus_linked=ON` — links QtDBus to libdbus at build time, rather than loading it with
  `dlopen` at run time.
- `-DFEATURE_openssl_linked=ON` — links QtNetwork to [openssl](#port-openssl) at build time,
  rather than loading `libssl` by name at run time.
- `-DFEATURE_gssapi=ON` — SPNEGO and Kerberos authentication in QtNetwork, through
  [krb5](#port-krb5).
- `-DFEATURE_liburing=ON` — io_uring through [liburing](#port-liburing) for QtCore's asynchronous
  file I/O. This is upstream's Linux default, named.
- `-DFEATURE_system_freetype=ON` — and the other `system_` switches set on: link the tree's
  FreeType, HarfBuzz, libpng, libjpeg-turbo, zlib, PCRE2, double-conversion and SQLite rather than
  the copies in Qt's source.
- `-DFEATURE_system_libb2=OFF` — with `-DFEATURE_system_textmarkdownreader=OFF`: use the copies of
  BLAKE2 and md4c in Qt's source, since neither library is a port.
- `-DFEATURE_libproxy=OFF` — no proxy lookup through [libproxy](#port-libproxy), which is not in
  `depends`. The feature is off by upstream's default.
- `-DFEATURE_journald=OFF` — no logging to the systemd journal, because KDOS has no systemd (see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).
- `-DFEATURE_gtk3=OFF` — no GTK 3 platform theme. The session themes Qt through
  `QT_QPA_PLATFORMTHEME=kde` instead.
- `-DFEATURE_sctp=OFF` — with `-DFEATURE_jemalloc=OFF` and `-DFEATURE_lttng=OFF`: no SCTP sockets,
  no jemalloc allocator and no LTTng tracepoints. Each is off by upstream's default.
- `-DFEATURE_sql_sqlite=ON` — with `-DFEATURE_sql_psql=ON`: the SQLite and PostgreSQL drivers of
  QtSql, through [sqlite](#port-sqlite) and [postgresql](#port-postgresql)'s `libpq`. The MySQL,
  ODBC, InterBase, Oracle, DB2 and Mimer drivers are switched off.

## Patches
- `musl-lfs64.patch` — makes Qt's POSIX platform header map its file calls to the plain names, `stat`, `open`, `lseek`, `mmap` and the rest, rather than their `*64` forms. In musl, the C library KDOS is built on, `off_t` is 64 bits already, and musl declares the `*64` names only under `_LARGEFILE64_SOURCE`, so code that includes the header would otherwise fail to compile.
- `musl-dns-resolver.patch` — makes QtNetwork's DNS lookups call `res_mkquery()` and `res_send()`, which musl has. Upstream calls `res_nmkquery()` and `res_nsend()`, which take a resolver state and which musl does not have. The patch changes the configure test that decides whether `libresolv` is usable to match. It also adds a small header, `resolv_compat.h`, giving `res_ninit()` and `res_nclose()` over musl's global resolver state.
- `no-source-tree.patch` — writes an empty `QT_SOURCE_TREE` into the installed `QtBuildInternalsExtra.cmake`. Upstream records the path of the source tree there, which in a package is the build directory under `/var/cache/kpkg`.

## Notes
`openurl-local-file.patch` is what opens a local HTML page at a section from a Qt program. Two
things rely on it: the Help button of a KDOS settings page, through
[kguiaddons](#port-kguiaddons)' `help:` handler, and any `Qt.openUrlExternally()` of a `file:` URL
with a fragment, the part of a URL after `#` that names a place in the page. Without the patch the
desktop portal is asked, refuses a `file:` URI, and nothing opens. Every port that links Qt
rebuilds on a change to it.

`print-default-filename.patch` gives the print dialog's Print to File field a file name on
Wayland, as upstream does only under the X11 plugin. Without it the field holds a bare directory,
and pressing Print answers that the path is a directory.

`build.sh` ends by checking that no file under `/usr/lib/cmake` in the package names
`/var/cache/kpkg`. A build path that reached the installed CMake files would be read by every Qt
module built afterwards, and would point at a directory that does not exist on the target.

Every other `qt6-*` module but [qt6-qtwebengine](#port-qt6-qtwebengine) and
[qt6-qtwebview](#port-qt6-qtwebview), which follows it, is at this port's version. Each builds
against this port's private headers, which change from one Qt release to the next, so the set is
moved and rebuilt together.
