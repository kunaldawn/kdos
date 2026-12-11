## About

Stellarium is a planetarium. It draws the sky as it looks from any place on Earth at any time,
to the eye, through binoculars or through a telescope. It shows the stars, planets and deep-sky
objects, and the sky cultures of many peoples.

It is a Qt 6 program with OpenGL rendering and a set of plugins built into it. Among them are
telescope control, satellites, oculars and a lens distortion estimator.

## Flags

- `-D STELLARIUM_RELEASE_BUILD=1` — Build as an official release, so the version is the public
  one. It has no patch number taken from the day of the year, and the build asks git for no
  branch and commit; an unpacked tarball has no repository for git to read. It is the default
  upstream, meaning in the Stellarium project itself, and the recipe names it so it cannot change.
- `-D ENABLE_CCACHE=0` — Do not wrap the compiler in ccache, a tool that keeps the results of
  earlier compilations, when it is found. Upstream's default is to use it.
- `-D ENABLE_PODIR=0` — Do not compile the translation files under `po/`. kpkg removes every
  non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D ENABLE_SHOWMYSKY=0` — No ShowMySky atmosphere model. Upstream's default is on. With it
  on, the build looks for the library and, failing that, has CPM fetch and build it. CPM is the
  CMake script Stellarium's build uses to download and build a library the system lacks. ShowMySky
  is not a port. (A port is a package KDOS builds from a recipe of its own.)
- `-D ENABLE_QTWEBENGINE=0` — Never link Qt WebEngine, the Qt module that embeds a web browser
  engine. Its one user is the Online Queries plugin, which links it whenever it finds it.
  [qt6-qtwebengine](#port-qt6-qtwebengine) is a port but not in `depends`, so with that plugin
  built the result would depend on whether it happened to be installed.
- `-D USE_PLUGIN_ONLINEQUERIES=0` — Leave out the Online Queries plugin, which upstream builds by
  default. It looks the selected object up on web services and shows the page in a WebEngine view,
  or in the system web browser when built without WebEngine.
- `-D ENABLE_GPS=1`, `-D CMAKE_REQUIRE_FIND_PACKAGE_GPS=ON` — Take the location from a GPS
  receiver. On Linux Stellarium queries [gpsd](#port-gpsd) through `libgps` when it finds it, and
  otherwise reads NMEA, the text format GPS receivers send, from a serial device. Requiring the
  package stops the configure when `libgps` is missing, instead of quietly building the serial
  fallback alone.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_exiv2=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_NLopt=ON` — The Lens
  Distortion Estimator plugin reads photographs' metadata with [exiv2](#port-exiv2) and fits its
  model with [nlopt](#port-nlopt). The build looks for exiv2 as optional, and for NLopt through
  CPM, which would fetch NLopt from GitHub when the system has none. Required, both must be the
  system's.
- `-D ENABLE_MEDIA=1`, `-D ENABLE_SPEECH=1` — Video and sound through Qt Multimedia, and speech
  output through Qt TextToSpeech. Both are on by default; the recipe names them so they cannot
  drop out.
- `-D ENABLE_XLSX=1`, `-D CPM_QXlsxQt6_SOURCE="$SRC_ROOT/QXlsx-$_qxlsx"` — Export tables from the
  Astronomical Calculations window and the Satellites plugin to Excel files with QXlsx. QXlsx is
  not a port, and Stellarium builds it in through CPM when it finds no system copy. The
  `CPM_<name>_SOURCE` variable makes CPM use the copy this recipe fetched instead of downloading
  one.
- `-D ENABLE_INDI=1`, `-D PREFER_SYSTEM_INDILIB=0`, `-D CPM_indiclient_SOURCE="$SRC_ROOT/indi-$_indi"`
  — Telescope Control can drive a mount through an INDI server. INDI is not a port, so
  Stellarium builds the INDI client library from the INDI source this recipe fetched. With
  `PREFER_SYSTEM_INDILIB=0` it never links a `libindiclient` it happens to find instead.
- `-D CPM_md4c_SOURCE="$SRC_ROOT/md4c-release-$_md4c"` — Build md4c in from the fetched source.
  md4c is the Markdown parser Stellarium turns the sky cultures' descriptions into HTML with, and
  it is not a port either.
- `-D FETCHCONTENT_FULLY_DISCONNECTED=ON` — Keep the configure off the network. CPM is built on
  CMake's FetchContent. Disconnected, FetchContent downloads and updates nothing and uses the
  source directories it is given.
- `-D ENABLE_TESTING=0` — No unit tests; upstream's default.

## Notes

The recipe fetches three extra sources: QXlsx, INDI and md4c. They are the versions Stellarium's
own CMake names in its `CPMAddPackage` and `CPMFindPackage` calls, with the same SHA-256 sums. A
Stellarium bump therefore has to move `_qxlsx`, `_indi` and `_md4c` to whatever the new release
names.

The three do not unpack the same way. kpkg unpacks a later tarball into `$SRC_ROOT` by itself,
which is where md4c comes from. A zip is not a tarball and is only copied into `$SRC`, so
`build.sh` unpacks the QXlsx and INDI zips into `$SRC_ROOT` with `cmake -E tar`.

After the install, `build.sh` changes two things.

It replaces four of the font faces upstream ships in `/usr/share/stellarium/data` (Noto Sans, Noto
Sans Mono, DejaVu Sans and DejaVu Sans Mono) with links to the same faces from
[noto-fonts](#port-noto-fonts) and [ttf-dejavu](#port-ttf-dejavu). The fifth,
`NotoSansSC-Regular.otf`, ships as upstream built it (see
[what is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source)).

It writes its own entry over upstream's `org.stellarium.Stellarium.desktop`, under the same file
name, with `StartupWMClass=org.stellarium.Stellarium`, `TryExec` and search keywords. A `.desktop`
file, or desktop entry, lists a program in the application menu. The Wayland app id is the name a
window announces to the desktop. Stellarium's `src/main.cpp` sets the desktop file name
`org.stellarium.Stellarium`, and Qt gives the window that name as its app id. The entry's file
name and class equal it, capital S included, because the desktop finds a window's entry, and
with it the window's icon and name in the task bar, by its app id. The file name is also
the one Stellarium's metainfo, the file that describes it to Discover, names as the entry that
starts it. The entry keeps upstream's `Exec=stellarium --startup-script=%f` and drops its desktop
actions.
