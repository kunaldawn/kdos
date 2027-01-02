# Flag glossary

This appendix explains the switches that recur from recipe to recipe: those that ten or more recipes
pass, and a few rarer ones that show a rule. A package page that passes one of them without comment
means what is said here. If the port has another reason, its own note says so.

The [package lint](glossary.md#package-lint), "the lint" below, is the check kpkg makes of every
package. `testing/preflight.sh` checks the recipes. Options that only name a file or a directory to
work in are left out.

## configure (autotools)

`--prefix=/usr`
:   Install under `/usr`. The lint refuses anything in `usr/local`.

`--sysconfdir=/etc`
:   Read and install configuration in `/etc`. Autoconf's default under `--prefix=/usr` is `/usr/etc`,
    and the program would ignore the file the image ships in `/etc`. The lint refuses `/usr/etc`, in a
    path or inside a program.

`--localstatedir=/var`
:   Keep run-time state in `/var`, not `/usr/var`, which the lint refuses.

`--libdir=/usr/lib`
:   Install libraries in `/usr/lib`. `/usr/lib64` is only a link to it, and the lint refuses a package
    that installs through the link.

`--libexecdir=/usr/lib`
:   Put the programs that a package runs itself under `/usr/lib`, not `/usr/libexec`.

`--sbindir=/usr/sbin`, `--mandir=/usr/share/man`
:   Put administrators' programs in `/usr/sbin` and manual pages in `/usr/share/man`. Both are
    autoconf's defaults.

`--disable-static`
:   Build no `.a` archive beside the shared library. kpkg does not delete one, so without this it would
    be in the package.

`--enable-shared`
:   Build shared libraries, where a project's own default is static.

`--disable-nls`
:   Build no message catalogues. KDOS ships English only and kpkg removes the others anyway; see
    [Size and language policy](../../kdos/05-developer/writing-ports.md#size-and-language-policy). It
    is also the first thing to try for an `undefined reference to libintl_gettext`; see
    [Gettext on musl](../../kdos/05-developer/build-troubleshooting.md#gettext-on-musl).

`--enable-nls`
:   Turn gettext on. In [libintl](#port-libintl) this is what builds the library.

`--disable-rpath`
:   Write no `RPATH` of `/usr/lib` into the programs. The loader looks there by itself, and the lint
    warns about the entry.

`--disable-werror`
:   Do not stop on a compiler warning. musl's headers raise some that glibc's do not; see
    [An upstream -Werror](../../kdos/05-developer/build-troubleshooting.md#an-upstream--werror).

`--disable-debug`
:   Make the release build. A port never ships a debug build; see
    [Every port](../../kdos/05-developer/writing-ports.md#every-port).

`--disable-tests`, `--disable-examples`
:   Build neither the test suite nor the examples. Neither is installed.

`--disable-gtk-doc`, `--disable-docs`, `--disable-doc`
:   Build no API reference. kpkg removes HTML and PDF under `/usr/share/doc` only, so for gtk-doc, which
    installs in `/usr/share/gtk-doc/html`, this switch is what keeps it out. A switch for manual pages
    stays on: [they are kept](../../kdos/05-developer/writing-ports.md#manual-pages).

`--disable-python`
:   Build no Python bindings.

`--with-zlib`, `--with-zstd`, `--with-openssl`, `--with-readline`, `--with-jpeg`, `--with-png`
:   Build with that library. It is named so that the package follows the recipe, and not whatever was
    installed when it was built.

`--with-system-zlib`
:   Use the `zlib` port, not the copy in the source tree.

`--enable-alsa`, `--enable-dbus`
:   Build the ALSA output and the D-Bus interface, named as for `--with-zlib`. The Mozilla programs take
    these as `ac_add_options` lines in `mozconfig`.

`--enable-introspection`
:   Write GObject introspection data, as for meson's `-Dintrospection=enabled`.

`--enable-threads`, `--enable-ipv6`
:   Build thread support and IPv6 support, named as for `--with-zlib`.

`--without-x`
:   Build no X11 code. The session is Wayland; a port that keeps its X11 path runs it under Xwayland.

`--without-selinux`, `--without-systemd`
:   Leave out SELinux and systemd support. KDOS has neither; see
    [No systemd](../../kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager).

`--without-xmlto`, `--without-fop`, `--without-xsltproc`
:   Do not build the X.org libraries' specifications as HTML, PDF and text.

## meson

`--prefix=/usr`, `--sysconfdir=/etc`, `--libexecdir=/usr/lib`
:   As for configure.

`--libdir=lib`
:   Install libraries in `/usr/lib`. meson would choose `lib64` wherever `/usr/lib64` is a real
    directory, which the lint refuses.

`--buildtype=release`
:   Build optimised and without debug information. meson's default is `-g -O0`, and kpkg strips no
    debug information. `testing/preflight.sh` fails a `meson setup` without a buildtype. Unlike CMake's
    Release, it leaves `assert()` on.

`--wrap-mode=nodownload`
:   Fail at setup, by name, on a subproject whose source is missing, instead of trying to download it.
    The tree's `meson` wrapper adds this when a recipe does not.

`-C build`, `--no-rebuild`
:   Work in the directory `build`; install what was built without running ninja again.

`-Dtests=false`, `-Dtests=disabled`
:   Build no tests. An option is one of two types: a boolean takes `true` or `false`, and a feature
    takes `enabled`, `disabled` or `auto`. meson stops on a value of the wrong type. The source's option
    file says which it is, and `testing/preflight.sh` checks every `-D` against it.

`-Ddocs=false`, `-Ddocs=disabled`, `-Dgtk_doc=false`, `-Dbuild-documentation=false`
:   Build no HTML or API reference, as for `--disable-gtk-doc`.

`-Dman=true`, `-Dman-pages=enabled`
:   Build the manual pages. A port installs every one that upstream has.

`-Dexamples=false`
:   Build no examples.

`-Dintrospection=enabled`, `-Dintrospection=true`
:   Write the `.gir` and `.typelib` files through which Python, JavaScript and others call the library.

`-Dvapi=true`
:   Write the `.vapi` file that Vala programs need.

`-Djpeg=enabled`
:   Build JPEG support, and stop if the library is missing. `auto` would leave it out without a word.
    Recipes set every feature option in this way; see
    [A graphical application](../../kdos/05-developer/writing-ports.md#a-graphical-application).

`-Dsystemd=disabled`, `-Dsystemd=false`
:   Leave out systemd support. The spelling follows the option's type, as for `-Dtests`.

`-Ddefault_library=shared`
:   Build shared libraries only, over a project's own default.

`-Dmaintainer-mode=false`, `-Dwarnings=min`, `-Dbuild-deprecated-api=true`
:   For the C++ bindings such as [glibmm](#port-glibmm). Do not regenerate the sources, keep warnings
    low, and keep the deprecated functions, which older programs still call.

## CMake

The KDE recipes write a space after `-D`. It means the same.

`-DCMAKE_INSTALL_PREFIX=/usr`
:   Install under `/usr`.

`-DCMAKE_BUILD_TYPE=Release`
:   Build optimised and without debug information. It adds `-O3 -DNDEBUG` after the exported flags, so a
    CMake port is built at `-O3` with `assert()` off. See
    [cmake](../../kdos/05-developer/writing-ports.md#cmake).

`-DCMAKE_INSTALL_LIBDIR=lib`
:   Install libraries in `/usr/lib`. The tree's CMake is patched to do so, but a project can set its own
    default.

`-DCMAKE_POLICY_VERSION_MINIMUM=3.5`
:   Accept a project written for a CMake older than 3.5, which CMake otherwise refuses.

`-G Ninja`, `-S`, `-B`, `--build`, `--install`
:   Generate a Ninja build from the source directory `-S` in the build directory `-B`. `cmake --build`
    then builds it, and `DESTDIR=$PKG cmake --install` installs it in the
    [staging tree](glossary.md#staging-tree).

`-Wno-dev`
:   Hide the warnings meant for the project's own developers.

`-DBUILD_SHARED_LIBS=ON`, `-DBUILD_STATIC_LIBS=OFF`
:   Build shared libraries, which are not CMake's default, and no static ones beside them.

`-DBUILD_TESTING=OFF`
:   Build no tests. `-DBUILD_TESTS=OFF`, `-DENABLE_TESTS=OFF`, `-DENABLE_TESTING=OFF` and
    `-DWITH_TESTS=OFF` are other projects' names for the same.

`-DBUILD_EXAMPLES=OFF`, `-DQT_BUILD_TESTS=OFF`, `-DQT_BUILD_EXAMPLES=OFF`
:   Build no examples, and for a Qt module no tests.

`-DLLVM_INCLUDE_TESTS=OFF`
:   Leave out LLVM's tests. Every port built from the [llvm](#port-llvm) source passes it.

`-DCMAKE_SKIP_INSTALL_RPATH=ON`, `-DCMAKE_SKIP_RPATH=ON`
:   Install the programs without an `RPATH`, as for `--disable-rpath`.

`-DCMAKE_C_FLAGS_RELEASE="$CFLAGS -DNDEBUG"`, `-DCMAKE_CXX_FLAGS_RELEASE="$CXXFLAGS -DNDEBUG"`
:   Build at the tree's optimisation level instead of Release's `-O3`, with assertions still off.

`-DKDE_INSTALL_LIBDIR=lib`, `-DKDE_INSTALL_USE_QT_SYS_PATHS=ON`
:   Install a KDE project's libraries in `/usr/lib`, where it would choose `lib64`, and its plugins and
    QML modules in Qt's directories.

`-DKF_SKIP_PO_PROCESSING=ON`
:   Build none of a KDE project's translations, which kpkg would remove, as for `--disable-nls`. It does
    not reach the translated handbooks; kpkg removes those.

`-DCMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON`
:   Stop when [kdoctools](#port-kdoctools) is missing. Without this, the application would be built
    without its handbook. Recipes pin other optional dependencies the same way, such as
    `-DCMAKE_REQUIRE_FIND_PACKAGE_PlasmaActivities=ON`, and use
    `CMAKE_DISABLE_FIND_PACKAGE_<Name>` for one that must not be picked up.

`-DCMAKE_DISABLE_FIND_PACKAGE_7Zip=ON`
:   Compress a KDE game's pictures with gzip, whether or not [7zip](#port-7zip) happens to be installed.

`-DCMAKE_DISABLE_FIND_PACKAGE_KF6UserFeedback=ON`
:   Build without KUserFeedback, which would send usage reports. It is not a port.

`-DUSE_DBUS=ON`
:   Keep the D-Bus interface that opens a file in the window already running. It is the default on
    Linux.

`-DBUILD_WITH_QT6=ON`
:   Build against Qt 6, where a project that supports both would choose Qt 5.

`-DBUILD_PYTHON_BINDINGS=OFF`
:   Build no Python module of a KDE library. It is on by default, and needs Shiboken6 and PySide6.

`-DBUILD_QCH=OFF`, `-DBUILD_DOCUMENTATION=OFF`, `-DCMAKE_DISABLE_FIND_PACKAGE_Doxygen=ON`
:   Build no API documentation: the first for Qt Help, the last by hiding Doxygen from the project.

`-DUSE_MOLD_LINKER=OFF`
:   Use the toolchain's linker. Some KDE projects switch to `mold` when it is installed.

`-DCMAKE_POLICY_DEFAULT_CMP0167=NEW`
:   Find [boost](#port-boost) by its own files. CMake's old module looks for a `libboost_system`, which
    Boost does not have, and reports Boost missing.

`-DBUILD_DOC=ON`
:   Build the documentation, which for a KDE application is its handbook. It is the usual default, named
    so that the handbook cannot drop out.

`-DBUILD_DESIGNERPLUGIN=OFF`
:   Build no plugin for Qt Designer, which would need [qt6-qttools](#port-qt6-qttools).

`-DWITH_X11=ON`
:   Build the X11 half of a KDE library beside the Wayland one. A program with only an X11 path then
    runs under Xwayland.

`-DUSE_CCACHE=OFF`
:   Turn off a project's own use of ccache. The tree has
    [its own](../../kdos/05-developer/how-kdos-is-built.md#the-compiler-cache).

## cargo

`--release`
:   Build the optimised profile. The phase turns debug information off in it.

`--frozen`, `--offline`, `CARGO_NET_OFFLINE=true`
:   Build what `Cargo.lock` names, from the [vendor bundle](glossary.md#vendor-bundle), and stay off the
    network. The variable is for a build in which pip or CMake runs cargo.

`RUSTFLAGS="-C target-feature=-crt-static"`
:   Link the program dynamically. Rust links statically on musl, and a crate that binds a system library
    then fails to link, or carries a copy of it that no update reaches. `testing/preflight.sh` fails a
    cargo recipe without this. See [rust](../../kdos/05-developer/writing-ports.md#rust).

`--features`
:   Turn on features beyond the crate's defaults.

## go

`CGO_ENABLED=0`
:   Build without C code, for a program that uses no C library.

`-mod=vendor`
:   Take the modules from the `vendor/` directory of the vendor bundle.

`-ldflags "-s -w"`
:   Link without a symbol table or debug information, which kpkg does not strip.
    `testing/preflight.sh` fails a `go build` without both. See
    [go](../../kdos/05-developer/writing-ports.md#go).

`-X <package>.<variable>=<value>`
:   Set a string in the program, mostly its version. Put it in the same `-ldflags` as `-s -w`, because
    a second `-ldflags` replaces the first.

## pip

`--no-index`, `--find-links=vendor`
:   Look for packages only in the `vendor` directory of the vendor bundle.

`--no-deps`
:   Install only what is named. The dependencies are ports, or named from the bundle; see
    [The three Python keys](../../kdos/05-developer/writing-ports.md#the-three-python-keys).

`--no-build-isolation`
:   Build with the build backends installed as ports. Without it, pip installs them from the bundle
    first.

`--ignore-installed`
:   Do not look for an installed copy. Without this, a rebuild would uninstall the copy in the live tree.
    `testing/preflight.sh` refuses a `pip install --root` without it.

`--root=$PKG`, `--prefix=/usr`
:   Install into the staging tree, under `/usr`.

## The compiler and linker flags

The build exports [the release flags](../../kdos/05-developer/writing-ports.md#the-release-flags) in
`CFLAGS`, `CXXFLAGS` and `LDFLAGS`. A recipe adds to them and never replaces them, which would drop the
tree's flags.

`-Wno-error`
:   Cancel an earlier `-Werror`, as for `--disable-werror`.

`${CFLAGS/-O2/-O3}`
:   Raise `-O2` to `-O3`, for a port whose own default is `-O3`. meson puts the exported flags after its
    own, so there only this form works.

`-g0`
:   Cancel a `-g` that comes before the exported flags. No port ships debug information.

`-Wl,--strip-debug`
:   Drop debug information at the link, where no compiler flag reaches it.

`${CFLAGS/-std=gnu11/}`
:   Take out `-std=gnu11`, for a build that hands `CFLAGS` to its C++ compiler or names its own C
    standard. If its C files still need GNU C11, put the standard in `CC`; see
    [C flags handed to the C++ compiler](../../kdos/05-developer/build-troubleshooting.md#c-flags-handed-to-the-c-compiler).

`-D_GNU_SOURCE`
:   Make the headers declare the GNU extensions. musl hides some, such as `exp10`, without it, and no
    `-std=` option defines it; see
    [A source written for C23](../../kdos/05-developer/build-troubleshooting.md#a-source-written-for-c23).

`-D_LARGEFILE64_SOURCE`
:   Make musl define `stat64`, `off64_t` and the other `*64` names; see
    [A glibc-only call on musl](../../kdos/05-developer/build-troubleshooting.md#a-glibc-only-call-on-musl).

`-include <header>`
:   Compile every file as if it began by including that header, for a source that forgets to, often
    `cstdint`, `time.h` or `sys/types.h`.

## make

`-j1`
:   Run one job at a time, mostly for an install whose rules fail when several run at once; see
    [A parallel install race](../../kdos/05-developer/build-troubleshooting.md#a-parallel-install-race).

## See also

- [Canonical build shapes](build-shapes.md): where these switches sit in a recipe
- [Reading a package page](../00-front/reading-a-package-page.md): where a port's own switches are explained
- [Build troubleshooting](../../kdos/05-developer/build-troubleshooting.md): what fails when a switch is left out

<!-- book-nav -->
---

*Part XVII. Appendices, chapter 455.* Previous: [454. Canonical build shapes](build-shapes.md) · [Contents](../README.md) · Next: [456. Build times](sbu.md)
