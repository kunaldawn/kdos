## About

Angelfish is KDE's web browser for Plasma Mobile and the desktop. Its interface is written with
Kirigami, KDE's toolkit for interfaces that fit both phones and desktops, and it shows web pages
with [qt6-qtwebengine](#port-qt6-qtwebengine). It has tabs, bookmarks, history, a private mode,
an ad blocker and web apps.

A web app is a page you install so that it opens in a window of its own. Angelfish writes a
desktop entry (the small file that puts a program in the application menu) into the user's
`~/.local/share/applications`, and `angelfish-webapp` opens the page from that entry.

History and bookmarks are kept in SQLite, a database stored in a single file. Angelfish reaches
it through [futuresql](#port-futuresql) and [qcoro](#port-qcoro).

The ad blocker is a static library written in Rust, `angelfish-adblock`. It is built on Brave's
`adblock` crate (a crate is a Rust package) and is bridged to C++ with `cxx`. CMake builds it
through [corrosion](#port-corrosion), so the port carries a
[Rust vendor bundle](../../../../docs/kdos/05-developer/writing-ports.md#vendoring): an archive
of the crates it needs, so that the build does not download them.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Corrosion=ON` — Makes [corrosion](#port-corrosion) a
  requirement, so that configuring stops when it is missing. Upstream marks it only as
  recommended. Without it, upstream builds the browser with no ad blocker, and the only sign is
  one line in the configure summary.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6QQC2DesktopStyle=ON` — Makes
  [qqc2-desktop-style](#port-qqc2-desktop-style) a requirement. Upstream asks for it as an
  optional run-time component. `main.cpp` selects its `org.kde.desktop` style whenever
  `QT_QUICK_CONTROLS_STYLE` is unset, and without it the browser draws Qt's plain controls.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Qt6Feedback=ON` — Tells CMake not to look for Qt Feedback, the
  unmaintained haptics (vibration) module, which is not a port. Angelfish reaches its QML through
  a `Loader`, so leaving it out drops only vibration on touch. Refusing the search keeps a stray
  copy from being picked up.
- `-C target-feature=-crt-static` — Set in `RUSTFLAGS`. It builds the crate for musl's shared C
  library; musl is the C library KDOS uses. Rust's musl target otherwise links its C library
  statically, which means it copies the library into what it builds. The static library that
  Corrosion links into `angelfish` would carry that choice into a program that uses the shared
  one; see [rust](../../../../docs/kdos/05-developer/writing-ports.md#rust).
- `CARGO_NET_OFFLINE=true` — Keeps cargo, Rust's build tool, off the network. With the bundle's
  `.cargo/config.toml`, every crate resolves from `vendor/`. Corrosion runs cargo from
  `src/rs/adblock`, and cargo finds that configuration by walking up to the top of the tree,
  where `build.sh` unpacks the bundle.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The vendor bundle holds the 86 crates listed in the workspace `Cargo.lock` at the top of the
tarball. That workspace has one member, `src/rs/adblock`. `ports/fetch` makes the bundle with
`cargo vendor`.

The crates are linked into the program, so the recipe's `license` key names their licences too:
`adblock` is MPL-2.0, and the rest are MIT, Apache-2.0, Unicode-3.0 or Zlib. Upstream's
`Cargo.toml` builds the crate with `lto = true` and `panic = 'abort'` in its release profile.
The recipe leaves both as upstream chose them.

The ad blocker starts without filter lists, the lists of rules that say what to block. On first
use the browser asks before it downloads them. The lists are uBlock Origin's, EasyList,
EasyPrivacy and AdGuard's, which are the defaults in `angelfishsettings.kcfg`. The same
question also offers to turn the ad blocker off.

The desktop entry claims `text/html` and the `http` and `https` schemes, so Angelfish is offered
under Open With for them. The entry does not decide which browser opens them by default. KDOS's
shipped `kde-mimeapps.list` sets that, to [firefox-esr](#port-firefox-esr).

`main.cpp` sets the desktop file name `org.kde.angelfish`, so the Wayland app_id is the entry's
own name. The app_id is the name by which a window tells the desktop which program it belongs
to.

Two more dependencies serve the interface. [qt6-qt5compat](#port-qt6-qt5compat) provides the
`Qt5Compat.GraphicalEffects` QML module that the interface imports, and
[purpose](#port-purpose) provides its share menu.
