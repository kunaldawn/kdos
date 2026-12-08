## About
[Quassel IRC]{.idx} is a client for IRC (Internet Relay Chat), a long-established protocol for
chat in channels. Quassel is split in two. A core stays connected to the networks and keeps the
backlog, the record of what was said. A client attaches to the core from wherever the user is.

The port builds all three programs that upstream offers:

- `quasselcore`, the core on its own;
- `quasselclient`, which connects to a core;
- `quassel`, the two in one process for a single machine.

It is a Qt 5 application.

## Flags
- `-D USE_CCACHE=OFF` — do not wrap the compiler in ccache, a tool that caches compiled output.
  Upstream does that by default when it finds ccache.
- `-D WANT_CORE=ON` — build the core. `-D WANT_QTCLIENT=ON` builds the client-only program and
  `-D WANT_MONO=ON` the monolithic one. All three are upstream's defaults, stated explicitly.
- `-D WITH_KDE=OFF` — no integration with the KDE Frameworks runtime. This is upstream's default,
  stated. That integration would otherwise bring spell checking, which comes from Sonnet on its
  own instead (below).
- `-D WITH_BUNDLED_ICONS=ON` — install the icons Quassel needs from the Breeze and Breeze Dark
  themes. Quassel carries them under `3rdparty/icons` and installs them into its own data
  directory, `/usr/share/quassel/icons`, where they cannot conflict with a system theme. Without
  them upstream warns that a Breeze or Oxygen theme must be installed. This is upstream's
  default. `-D WITH_OXYGEN_ICONS=OFF` leaves out the Oxygen set, also by default.
- `-D WITH_WEBENGINE=OFF` — no previews of links in the chat view. With `-D WITH_WEBKIT=OFF`
  there are none through the legacy WebKit either. Previews need Qt 5's WebEngine or WebKit
  module, and the tree carries neither. Upstream turns WebEngine on by default and uses it when
  found; WebKit is off by default.
- `-D WITH_LDAP=OFF` — no LDAP sign-in for core users. Upstream's default is on, which uses the
  library if it is present. The tree's [openldap](#port-openldap) links OpenSSL 4 while Quassel's
  Qt 5 links OpenSSL 3, so one process would load both.
- `-D EMBED_DATA=OFF` — install the icons and other data as files instead of compiling them into
  the binaries. This is upstream's default on Linux, stated.
- `-D CMAKE_DISABLE_FIND_PACKAGE_LibsnoreQt5=ON` — skip the search for the snorenotify
  notification framework, which the tree does not carry. Notifications go through D-Bus.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qca-qt5=ON` — make a missing [qca-qt5](#port-qca-qt5) a configure
  error. Upstream finds it quietly and marks it "Required for encryption support". That is the
  message encryption keyed per channel or nick (`/setkey`, `/keyx`), which would otherwise drop
  out without a word.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt5Multimedia=ON` — the same for Qt Multimedia, which plays the
  audio notifications.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt5DBus=ON` — the same for Qt D-Bus, needed for D-Bus
  notifications and the tray icon.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF5Sonnet=ON` — the same for [sonnet-qt5](#port-sonnet-qt5), the
  spell checker in the input line. Quassel looks for Sonnet only once it has found
  [extra-cmake-modules](#port-extra-cmake-modules), which comes into the build root as a dependency
  of sonnet-qt5. Without it the search is skipped and this switch has nothing to enforce.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_dbusmenu-qt5=ON` — the same for
  [libdbusmenu-qt5](#port-libdbusmenu-qt5), which gives the D-Bus tray icon its context menu.

## Notes
After the install, `build.sh` reads the dynamic section of every program and of the
`libquassel-*` libraries. The dynamic section is the part of a binary that lists the shared
libraries it loads. The build fails if any of them needs `libldap` or an OpenSSL 4 library
(`libssl.so.4`, `libcrypto.so.4`).

The reason is that Qt 5 is built against the [openssl3](#port-openssl3) slot. The loader of
musl, the C library KDOS uses, has one symbol namespace. With both `libcrypto` sonames in one
process, each would resolve the other's calls; see
[A second version beside the first](../../../../docs/kdos/05-developer/writing-ports.md#a-second-version-beside-the-first).

`build.sh` writes the two desktop entries that upstream installs, `quassel.desktop` and
`quasselclient.desktop`, over upstream's, each with its own `StartupWMClass`.
