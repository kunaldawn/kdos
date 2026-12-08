## About

[LibreOffice]{.idx} is an office suite, a set of programs for everyday office work. Writer is the
word processor, Calc the spreadsheet, Impress makes presentations, Draw makes drawings, Math
typesets formulas and Base manages databases. All six share one runtime under
`/usr/lib/libreoffice`.

A toolkit is the library that draws an application's windows and controls. Like every application
on KDOS, LibreOffice is ported with the toolkits it is written for. This build carries three front
ends: the GTK 3 plugin, the Qt 6 plugin and the KDE Frameworks 6 plugin built on it, which a
Plasma session uses. See
[Applications bring their own toolkit](../../../../docs/kdos/01-philosophy/principles.md#applications-bring-their-own-toolkit).

Writer, Calc, Impress, Draw and Math are the programs the shipped file associations open office
documents in. The port is built from two sources: LibreOffice's own, and a
[vendor bundle](../../../../docs/kfs/17-appendices/glossary.md#vendor-bundle) of the libraries it
builds itself. LibreOffice is not on the installation medium; the `everyday` group installs it
with Thunderbird in one step.

## Flags

- `container=kdos-chroot` — An environment variable, not a configure flag. LibreOffice's top-level
  Makefile refuses to run as root unless `$container` is set, and the build runs as root inside the
  [chroot](../../../../docs/kfs/17-appendices/glossary.md#chroot).
- `PYTHON_CFLAGS=$(pkg-config --cflags python3-embed)` — Together with `PYTHON_LIBS`, exported
  before configure. They are the compile and link flags for embedding Python in pyuno,
  LibreOffice's bindings for the Python language. Unless both are set, configure asks Python's
  `distutils` module for them, and the Python standard library does not have that module.
- `--enable-release-build` — Mark the build as a release rather than a development build. Upstream
  notes that the choice is independent of symbols, debug information and optimisation.
- `--with-vendor=KDOS` — The vendor of the build.
- `--with-external-tar="$SRC_ROOT/externals"`, `--disable-fetch-external` — Look for the bundled
  third-party tarballs in `externals/`, which is where the vendor bundle unpacks, and never
  download one. A file missing from the bundle is then a build error.
- `--without-help` — Install no local help. F1 and the Help menu open the online help at
  help.libreoffice.org in the web browser instead. This is upstream's default, and the recipe
  states it. The local HTML help is 63 MiB installed and needs a third source, the help tarball.
- `--with-theme="breeze breeze_dark breeze_svg breeze_dark_svg colibre"` — Install only these icon
  themes, not upstream's twenty. In a Plasma session LibreOffice draws its toolbars with Breeze or
  Breeze Dark, following the colour scheme. Where no desktop names a theme it uses Colibre,
  upstream's own. The others are a choice under Tools, Options, View that few make, and each is a
  zipped icon set of 2 to 16 MiB, about 60 MiB for the fifteen left out.
- `--with-galleries=no`, `--with-templates=no` — Install no clip-art galleries and no document
  templates, which are 23 MiB installed. The Gallery sidebar opens empty, and Impress's Select a
  Template dialog has no templates to offer; a new presentation starts from the blank layout.
- `--without-java`, `--without-junit` — Build no Java components, and so none of the parts written
  in Java: the HSQLDB embedded database, the report builder, and the BeanShell and Rhino script
  providers. `--without-junit` drops the JUnit tests, which need Java anyway.
- `--without-doxygen`, `--disable-odk` — Build no Office Development Kit, the SDK that extensions
  are built against, and do not run Doxygen to generate its C and C++ documentation.
- `--without-lxml` — Run the `gla11y` accessibility check of the UI files without lxml, a Python
  XML library. The check then reports only widget classes and ids, and the build never makes a
  local copy of lxml.
- `--without-krb5`, `--without-gssapi` — Leave Kerberos 5 and GSSAPI authentication out of the
  modules that support it. configure enables both when it finds a usable system library.
- `--disable-online-update`, `--disable-extension-update` — LibreOffice does not check for updates
  to itself or update installed extensions. Software on KDOS is updated by `kpkg`.
- `--disable-breakpad` — Build no crash reporter.
- `--disable-libcmis` — Build no CMIS connectors, which open documents kept in remote document
  stores. libcmis is not a port.
- `--disable-sdremote`, `--disable-sdremote-bluetooth`, `--disable-avahi` — Build no Impress
  remote control server, neither over the network nor over Bluetooth, and no Avahi advertisement
  of it.
- `--disable-dconf` — Build no dconf configuration backend. Settings stay in LibreOffice's own
  registry in the user profile.
- `--disable-cpdb` — Build no Common Print Dialog Backends support; printing goes through CUPS.
  cpdb-libs is not a port.
- `--disable-skia` — Do not build Skia, a graphics library. The GTK 3 and Qt 6 plugins draw
  through cairo and Qt; only the plain X11 backend would use Skia.
- `--disable-eot` — Build no Embedded OpenType font support. Its library, libeot, is not a port.
- `--disable-coinmp`, `--enable-lpsolve` — Calc's Solver uses lp_solve, built from the bundle, and
  not the CoinMP solver.
- `--disable-firebird-sdbc`, `--disable-mariadb-sdbc`, `--enable-postgresql-sdbc` — Choose Base's
  database drivers. Base has no embedded database: Firebird is not proven on musl and not a port,
  and with Java off there is no HSQLDB either. Base connects to PostgreSQL, LDAP and file sources
  (dBase, CSV, spreadsheets); there is no MariaDB or MySQL driver.
- `--enable-ldap`, `--enable-cups`, `--enable-dbus`, `--enable-gio`, `--enable-randr`,
  `--enable-opengl`, `--enable-gstreamer-1-0` — Turn on, in order: LDAP address books and
  directory sources, printing through CUPS, the D-Bus features (screensaver control in a
  presentation, among them), GIO file access, RandR in the X11 code, OpenGL support, and media
  playback through GStreamer.
- `--enable-pdfimport`, `--enable-pdfium` — Open a PDF in Draw for editing, and build the PDFium
  copy from the bundle. LibreOffice uses PDFium to render PDFs and to verify PDF signatures.
  Without PDFium, upstream warns, signature verification is insecure.
- `--enable-python=system` — Build scripting and pyuno against the system
  [python3](#port-python3), not a Python built from the bundle.
- `--enable-gtk3`, `--enable-qt6`, `--enable-qt6-multimedia`, `--enable-kf6` — Build the three
  front ends, which LibreOffice calls VCL plugins, with media playback inside the Qt 6 plugin
  through Qt Multimedia. The KF6 plugin is the Qt 6 one with KDE Frameworks' file dialogs and
  settings. LibreOffice picks it by itself in a Plasma session, so Open and Save show the same
  dialog as every KDE application. It links [kcoreaddons](#port-kcoreaddons),
  [ki18n](#port-ki18n), [kconfig](#port-kconfig), [kwindowsystem](#port-kwindowsystem) and
  [kio](#port-kio); `configure` finds them by the `KF6/KIOFileWidgets/KFileWidget` header under
  `/usr/include`.
- `--disable-gtk4`, `--disable-qt5`, `--disable-kf5`, `--disable-gtk3-kde5` — Build no GTK 4
  plugin, no Qt 5 plugin, no plugin integrating with KDE Frameworks 5, and no GTK 3 plugin with
  KDE file dialogs.
- `--disable-introspection` — Generate no GObject introspection files.
- `--with-tls=nss` — Use [nss](#port-nss) for TLS and cryptography in LibreOffice's own code,
  which also restricts its use of OpenSSL. NSS is upstream's default.
- `--without-fonts` — Do not install the fonts LibreOffice bundles. The recipe depends on
  [font-liberation](#port-font-liberation), [font-carlito](#port-font-carlito) and
  [font-caladea](#port-font-caladea) instead, the metric-compatible faces documents most often ask
  for.
- `--without-myspell-dicts`, `--with-system-dicts` — Bundle no dictionaries and use the system's.
- `--with-external-dict-dir=/usr/share/hunspell`, `--with-external-hyph-dir=/usr/share/hyphen`,
  `--with-external-thes-dir=/usr/share/mythes` — Say where the system's dictionaries are: the
  spelling dictionaries of [hunspell-en](#port-hunspell-en), and the hyphenation patterns and
  thesauri directories of [hyphen](#port-hyphen) and [mythes](#port-mythes).
- `--with-system-zlib` — This and every other `--with-system-*` flag link the library the tree
  builds as a port, not the copy in the bundle. Each one is a port LibreOffice accepts at any
  release. `--with-system-zstd=yes` is the same switch with its value spelled out.
- `--without-system-boost` — This and every other `--without-system-*` flag build the library from
  the bundle. Most of these are not ports. Boost, abseil, poppler, mdds and orcus are, but
  LibreOffice pins their C++ APIs to the releases its `download.lst` names, so their bundled
  copies are used. Argon2, colamd and the ODBC headers also come from the bundle, although
  [argon2](#port-argon2), [suitesparse](#port-suitesparse) and [unixodbc](#port-unixodbc) are
  ports.
- `ENVCFLAGS=-D_LARGEFILE64_SOURCE` — Together with `ENVCFLAGSCXX`, exported after configure.
  gbuild, LibreOffice's build system, adds both to every library it compiles itself. The Linux
  configuration of the bundled CLucene, the search library of the help indexer, names `stat64`,
  `fstat64` and `lseek64`. With `_LARGEFILE64_SOURCE`, the headers of
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS builds with,
  define those three as the plain calls; without it CLucene does not compile. See
  [A glibc-only call on musl](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-glibc-only-call-on-musl).

## Patches

- `musl-libintl.patch` — Adds `-lintl` to the libraries that `unotools` links. The `libintl.h` of [gettext](#port-gettext) renames `bindtextdomain` to `libintl_bindtextdomain`, and musl does not define that name. `unotools` calls it, so it does not link without the library.
- `musl-stacksize.patch` — Replaces the platform test in `sal/osl/unx/thread.cxx` with `#if 1`, so `sal` sets the stack size of every thread it creates, 1 MiB in an optimised build. Upstream does that on Linux only in builds without runtime optimisations. Otherwise a thread gets the C library's default, which on musl is 128 KiB, and the parser and layout threads overflow it.
- `sfinae-probe-cxxflags.patch` — Corrects the `-Wsfinae-incomplete` probe in `configure`, which saves `$CFLAGS` and restores it as `$CXXFLAGS`. Without the patch every later C++ probe passes the tree's `-std=gnu11` to `g++` and, under `-Werror`, fails, and the C++20 probe stops configure.
- `externals-ldflags.patch` — Adds gbuild's external-project link flags, which begin with `$(LDFLAGS)`, to the link of six bundled libraries. For libetonyek, liblangtag, raptor, rasqal and redland it adds them to the `LDFLAGS` that their build recipes set to little more than the `$ORIGIN` run path. For lp_solve it adds them to the `CC` that the recipe passes its build script. Without the patch the six are linked without the tree's link flags, among them `-z now`, whose absence the [package lint](../../../../docs/kdos/03-architecture/packaging.md#the-package-lint) reports.

## Notes

The vendor bundle, `libreoffice-vendor-<version>.tar.xz`, holds every file that LibreOffice's
`download.lst` names, at the name and sha256 that file gives it. `build.sh` unpacks it into the
source root, where `--with-external-tar` finds it. The `--with-system-*` and `--without-system-*`
flags decide which of its tarballs are built, so moving a library from one list to the other
needs no new source.

No tool writes this bundle. On a version bump you rebuild it by hand from the new `download.lst`:

- take each `*_TARBALL` (or `*_JAR`, `*_TTF`) with its `*_SHA256SUM`;
- fetch it from `dev-www.libreoffice.org/src` or `/extern`;
- check it against its sum;
- place it under `externals/`;
- pack the result with the vendor tar flags of `ports/fetch` plus `--mode=go-w`.

See
[A bundle no tool writes](../../../../docs/kdos/05-developer/writing-ports.md#a-bundle-no-tool-writes).

`sfinae-probe-cxxflags.patch` changes the generated `configure` and not `configure.ac`, the file
`configure` is generated from. A `configure.ac` newer than the configuration makes the build rerun
`autogen.sh`, which would regenerate `configure` without the fix.

`make build` builds the product. Plain `make` would also run the unit tests.

`distro-pack-install` leaves its per-module file lists (`gid_Module_*`) as plain files at the top
of `DESTDIR`. They are meant for a distribution that splits the suite into several packages. Here
one package owns every path, and a file at the top of `$PKG` would be installed in `/`, so
`build.sh` deletes them.

The desktop entries in `/usr/share/applications` are installed as absolute links into
`/usr/lib/libreoffice/share/xdg`. They resolve on the installed system and dangle anywhere else,
so the preflight checks of an entry's name, icon and command would skip every one. `build.sh`
replaces each link with a copy of its target. It removes the link first, because toybox's `cp`
follows a link at the destination, and this one leads nowhere inside `$PKG`.

`build.sh` writes `share/registry/kdos.xcd`, a file of settings layered over the defaults and read
like any other `.xcd` in that directory. It turns off the donation and get-involved bars and the
what's-new bar and dialog after an upgrade, each of which opens a web page. It also turns off the
crash-report consent, since no reporter is built.
