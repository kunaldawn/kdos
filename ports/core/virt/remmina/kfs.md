## About
[Remmina]{.idx} is a remote desktop client: a program for seeing and controlling another
computer's screen, or opening a terminal on it, over a network. It is written with GTK 3.

Each protocol it speaks is a plugin:

- RDP through [FreeRDP](#port-freerdp) 3;
- VNC through [libvncserver](#port-libvncserver)'s client library;
- SPICE through [spice-gtk](#port-spice-gtk);
- SSH and SFTP through [libssh](#port-libssh) with a [VTE](#port-vte3) terminal.

Saved passwords go through libsecret.

## Flags
- `-lintl` — Added to `LDFLAGS`, the flags given to the linker, so that every link includes
  [libintl](#port-libintl). Remmina compiles against the GNU `libintl.h` that the gettext port
  installs, which renames each gettext call to `libintl_gettext` and its relatives. musl's libc
  does not define those names, only libintl does, and Remmina's link lines never name the library
  (see
  [Gettext on musl](../../../../docs/kdos/05-developer/build-troubleshooting.md#gettext-on-musl)).
- `-D WITH_FREERDP3=ON` — Build the RDP plugin against FreeRDP 3, the major version of the port.
  Upstream's default is FreeRDP 2.
- `-D WITH_NEWS=OFF` — With `-D WITH_STATS=OFF` and `-D WITH_TIP=OFF`: no news check, no usage
  statistics sent and no tip of the day. Each of the three reaches remmina.org.
- `-D WITH_WWW=OFF` — Leave out the WWW plugin, which opens a web page as a connection through
  WebKitGTK. Upstream's default is on.
- `-D WITH_KF5WALLET=OFF` — With `-D WITH_GVNC=OFF`, `-D WITH_X2GO=OFF`, `-D WITH_NX=OFF`,
  `-D WITH_XDMCP=OFF`, `-D WITH_ST=OFF` and `-D WITH_PYTHONLIBS=OFF`: build none of the optional
  plugins for KWallet, the gtk-vnc VNC client, X2Go, NX, XDMCP, the Simple Terminal, or Python
  plugins. The libvncserver plugin is the VNC client here.
- `-D WITH_VTE=ON` — With `-D WITH_MANPAGES=ON`: build the VTE terminal for SSH connections, and
  the manual page. Both are upstream's defaults, which the recipe writes out.
- `-D WITH_TRANSLATIONS=OFF` — Build no message catalogues, the files that hold the program's
  text in other languages.
- `-D WITH_KIOSK_SESSION=OFF` — Install no kiosk session files: an X session entry under
  `xsessions` and a GNOME session that run Remmina alone. This is upstream's default, written
  out. KDOS has no X11 session and no GNOME session, so nothing here would run them.
- `-D WITH_ICON_CACHE=OFF` — With `-D WITH_UPDATE_DESKTOP_DB=OFF`: refresh no cache during
  `cmake --install`. The desktop-database step runs `update-desktop-database` on the build root's
  own `/usr/share/applications`, ignoring `DESTDIR`, the staging directory the package is
  installed into. The icon-cache step does nothing under `DESTDIR`. kpkg's triggers regenerate
  both on the installed system.
- `-D HAVE_LIBAPPINDICATOR=ON` — Build the tray icon. It is an Ayatana AppIndicator through
  [libayatana-appindicator](#port-libayatana-appindicator), which the panel's tray hosts as a
  StatusNotifierItem. This is upstream's default, written out. Remmina searches for the library
  as required.
- `-D WITH_AVAHI=OFF` — Leave out host discovery. It needs `avahi-ui-gtk3`, which the
  [avahi](#port-avahi) port does not build. This switch, not `CMAKE_DISABLE_FIND_PACKAGE`, is what
  turns it off, because Remmina searches for every suggested package as required.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_WinPR=ON` — and the same for `FreeRDP`, `FreeRDP-Client`,
  `SharedMimeInfo`, `LIBSSH`, `LIBVNCSERVER`, `Spice`, `Libsecret`, `VTE`, `GCRYPT` and `Cups`:
  turn each `find_package`, CMake's search for a library, into a required one. The RDP plugin's
  three packages are searched without `REQUIRED`, and the plugin is dropped without an error when FreeRDP
  is missing. With the list, an absent library stops configure with an error for every plugin and
  feature this recipe expects.
- `-D VERSION=$version` — With `-D prefix=/usr`, `-D exec_prefix=/usr`, `-D libdir=/usr/lib` and
  `-D includedir=/usr/include`: supply the values `data/remmina.pc.in` substitutes. Remmina sets
  none of these variables itself, so without them `remmina.pc` comes out with empty paths and no
  version. The `grep` after the install stops the build if `includedir` is not `/usr/include`.

## Patches
- `vnc-link-gnutls.patch` — Adds `gnutls` to the libraries the VNC plugin, `remmina-plugin-vnc`, links in `plugins/vnc/CMakeLists.txt`.

## Notes
On Plasma, Remmina asks KWin which monitor comes first through `kde-output-order-v1`, a Wayland
protocol from [plasma-wayland-protocols](#port-plasma-wayland-protocols), and takes that
monitor's geometry for the connection window. The configure step finds the protocol's XML file
and generates its client code with `wayland-scanner` from [wayland](#port-wayland), so both are
in `depends`. Without the XML file the support is left out with only a status message.
