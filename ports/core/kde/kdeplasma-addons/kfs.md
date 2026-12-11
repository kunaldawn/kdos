## About

kdeplasma-addons is the second half of Plasma's widget set. It is a collection of additions to
the desktop:

- widgets: the weather, timer, notes, colour picker, quick launch, Konsole and Kate profile, user
  switcher and fifteen-puzzle widgets among others;
- runners for [KRunner](../../../../docs/kdos/06-reference/glossary.md#krunner), Plasma's search
  line: the unit converter, character, colour, date, dictionary and spell-check runners;
- the picture-of-the-day and other wallpapers;
- the cover, flip and big-icons window switchers;
- the desktop cube effect;
- the alternate and astronomical calendar plugins.

It also carries `kameleon`, the [kded](../../../../docs/kdos/06-reference/glossary.md#kded)
module that colours a keyboard's LEDs with the accent colour.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_ICU=ON` — Makes [icu](#port-icu), the Unicode library, a
  requirement, so the configure stops when it is missing. Upstream builds the alternate calendar
  plugin's Chinese, Indian, Hebrew, Islamic and Persian calendars from ICU only when it is found,
  and leaves only the systems `QCalendar` knows otherwise.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Qt6WebEngineQuick=ON` — Leaves out the dictionary and web
  browser widgets. They are the two Qt WebEngine pages, and upstream builds them whenever Qt
  WebEngine's Quick module is found. The installation medium carries this package with the
  session, and linking either widget would put [qt6-qtwebengine](#port-qt6-qtwebengine), a
  quarter of a gigabyte, on it (see
  [The base image](../../../../docs/kdos/03-architecture/packaging.md#the-base-image)). The
  dictionary runner in KRunner is not a WebEngine page and is built.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Quick3D=ON` — Makes [qt6-qtquick3d](#port-qt6-qtquick3d) a
  requirement. The desktop cube effect is QML that imports Qt Quick 3D at run time, and upstream
  looks for it only to report it.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6KirigamiAddons=ON` — Makes
  [kirigami-addons](#port-kirigami-addons) a requirement, because the user switcher imports it at
  run time.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6ItemModels=ON` — Makes [kitemmodels](#port-kitemmodels) a
  requirement, because the dictionary, Kate sessions and Konsole profiles widgets import it at run
  time.
- `CARGO_HOME="$SRC_ROOT/.cargo"` — Keeps the registry and cache of cargo, Rust's build tool, in
  the work directory. The build then writes nothing to the builder's home and starts from the
  same empty state on every machine.
- `RUSTFLAGS="-C target-feature=-crt-static"` — Links the Rust helper against
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS builds with,
  dynamically. The musl target links statically unless told otherwise; see
  [rust](../../../../docs/kdos/05-developer/writing-ports.md#rust).
- `CARGO_NET_OFFLINE=true` — Keeps cargo off the network, so a crate (a Rust package) missing
  from the bundle fails the build by name instead of being fetched.

## Patches

`potd-default-provider.patch` makes the Picture of the Day wallpaper start on Bing's picture instead
of NASA's Astronomy Picture of the Day. The APOD provider reads `https://apod.nasa.gov/apod/`, which
redirects to a page with none of the `image/` links it parses, so it can only report an error, and
`build.sh` deletes it (below). A wallpaper left at the `apod` default would then name a provider
that does not exist and show nothing. The default is a value in the package's `main.xml`, which no
build switch or configuration file of the system's sets. KDOS's own; to be offered upstream with the
provider's removal or repair.

## Notes

`build.sh` deletes two things the build has no switch for:

- The Comic Strip widget (`org.kde.plasma.comic.so`, its `plasma_comic` package structure and
  `comic.knsrc`). It installs no comic source of its own and gets every one through KNewStuff,
  KDE's downloader for add-ons. The system-wide `ghns=false` restriction turns KNewStuff off (see
  [Offline by construction](../../../../docs/kdos/01-philosophy/principles.md#offline-by-construction)),
  so on KDOS the widget could only ever say that no comics are installed.
- The APOD provider, `plasma_potd_apodprovider.so`. It can only fail, as the patch above says.
  The wallpaper lists the providers it finds, so Astronomy Picture of the Day is not among them.

`kameleon` drives two kinds of keyboard:

- Keyboards whose LEDs the kernel exposes under `/sys/class/leds` are written through a KAuth
  helper, `kameleonhelper`. KAuth is the KDE framework that runs a small helper program as root
  for one privileged action.
- QMK keyboards that speak the VIA protocol are written by `kameleon-qmk-helper`. It is a Rust
  program built through [corrosion](#port-corrosion) from `kdeds/kameleon/qmk/kameleon-qmk-helper`.
  It runs as root on the system bus (`org.kde.kameleon.qmk.helper`, started by D-Bus activation)
  and talks to the keyboard's HID device.

Corrosion's `find_package(Corrosion REQUIRED)` has no switch, so the Rust toolchain is a build
requirement of the whole port.

The helper's 100 crates come from a
[vendor bundle](../../../../docs/kdos/06-reference/glossary.md#vendor-bundle),
`kdeplasma-addons-vendor-<version>.tar.xz`, so the build needs no network. The bundle has to sit
beside the helper, not at the top of the source:

- `vendordir = kdeds/kameleon/qmk/kameleon-qmk-helper` makes `ports/fetch` run `cargo vendor`
  beside the helper's own `Cargo.toml` and `Cargo.lock`.
- `build.sh` unpacks the bundle into the same directory. Corrosion runs cargo with the manifest's
  directory as its working directory, and cargo finds the bundle's `.cargo/config.toml` by
  walking up from there (see
  [Where the bundle goes](../../../../docs/kdos/05-developer/writing-ports.md#where-the-bundle-goes)).

The bundle's `sha256 =` line is its identity, so a version bump means a new bundle and
`ports/publish kdeplasma-addons`.

The helper reaches the `hidapi` crate through `qmk-via-api`. The `hidapi` crate is built with its
default `linux-static-hidraw` feature, so it compiles its own copy of hidapi's hidraw backend
(hidapi 0.15.0, in crate 2.6.7) into the helper and links [eudev](#port-eudev)'s libudev. It does
not use the [hidapi](#port-hidapi) port, and its copy is updated only with the bundle. It is a
bundled copy in the sense of
[Bundled copies](../../../../docs/kdos/03-architecture/packaging.md#bundled-copies).

Several parts need other ports at run time:

- The window switchers and the cube are KWin packages that import `org.kde.kwin`, and the clock
  and user-switcher widgets import modules of [plasma-workspace](#port-plasma-workspace). Both
  ports are in `depends` for run time.
- The cover and flip switchers and the picture-of-the-day wallpaper's chooser import
  `Qt5Compat.GraphicalEffects` from [qt6-qt5compat](#port-qt6-qt5compat). The configure does not
  look for it, and without it those three fail to load.

The configure looks for Purpose quietly, but nothing this package builds links or imports it, so
it is not in `depends`.

Two of the widgets reach the network, and only once somebody adds one: the weather widget asks
its forecast providers, and the picture-of-the-day wallpaper downloads an image a day.
