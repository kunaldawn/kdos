## About

Falkon is KDE's web browser. It is built on Qt WebEngine
([qt6-qtwebengine](#port-qt6-qtwebengine)), the Chromium engine packaged as a Qt module.

On KDOS it carries its KDE Frameworks integration plugin. The plugin:

- keeps passwords in KWallet, KDE's password store;
- opens the URL schemes of KIO, KDE's library for reaching files and network locations;
- reports downloads as KDE jobs;
- adds a *Share page* menu through Purpose, KDE's sharing framework.

Falkon on KDOS also carries its Python plugin support, through PySide6, the Python bindings for
Qt.

## Flags

- `-D BUILD_TESTING_ONLINE=OFF` — Builds none of the tests that need a network connection. This
  is upstream's default.
- `-D KF_SKIP_PO_PROCESSING=ON` — Makes `ki18n_install(po)` return at once, so none of the
  message catalogues (the translation files) in `po/` is compiled or installed. kpkg removes
  every non-English catalogue from the package anyway (see [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D BUILD_KEYRING=OFF` — Leaves out the GNOME Keyring password plugin. The plugin needs the
  `gnome-keyring-1` library, which is not a port. Passwords go to KWallet instead.
- `-D BUILD_PYTHON_SUPPORT=ON` — Builds support for Python plugins, through PySide6. It is on by
  default. Without the three PySide6 and Shiboken6 requirements in this list, a missing piece
  would make the support drop out; with them, it makes the configure fail.
- `-D NO_X11=OFF`, `-D DISABLE_DBUS=OFF` — Keep Falkon's X11 code and its support for D-Bus,
  the message bus that desktop programs talk to each other over. Both are upstream's defaults.
  The X11 code is a set of xcb calls that set the window's `WM_CLASS` and read and set its
  workspace (`_NET_WM_DESKTOP`). Falkon makes them only when Qt runs it on its `xcb` platform,
  under Xwayland, the X server that runs X11 programs in a Wayland session. This code is why
  [libxcb](#port-libxcb) and [xcb-util](#port-xcb-util) are in `depends`: with it on, configure
  requires both.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Wallet=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6KIO=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Crash=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6CoreAddons=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Purpose=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6JobWidgets=ON`
  — Make six frameworks required. Falkon looks for them as optional and builds the KDE
  Frameworks integration plugin only when all six are found. A missing one then costs the plugin
  and the configure carries on. It leaves a CMake warning (`Could not find a package
  configuration file provided by "KF6Wallet"`) and a line under `OPTIONAL packages have not been
  found` in the feature summary. Once they are required, a missing one stops the configure
  instead (see
  [a graphical application](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_PySide6=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_Shiboken6=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_Shiboken6Tools=ON` — Do the same for the Python plugin support,
  which is built only when PySide6, Shiboken6 and its tools are all found
  ([python3-pyside6](#port-python3-pyside6)).
