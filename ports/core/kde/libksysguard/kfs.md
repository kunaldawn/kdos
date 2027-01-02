## About

libksysguard is the process list, the sensors and the charts behind System Monitor and the monitor
widgets. KDevelop uses its process list too.

## Flags

- `-Wl,--strip-debug` — upstream compiles the KAuth helper with `-ggdb`, after the tree's flags, so
  only the linker can drop it.
- `-D ENABLE_KAUTH_HELPER=ON` — build the helper that ends or renices another user's process, after an
  administrator's password.
- `-D CMAKE_DISABLE_FIND_PACKAGE_libpcap=ON` — no network use per application: the plugin needs a file
  capability, which a kpkg package cannot carry.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_UDev=ON` — stop without libudev; upstream then drops the GPU plugin.

## Notes

Without the two patches System Monitor's Applications page stays empty. A KDOS login has no
`user@<uid>.service`, where upstream starts looking, and a box's processes are one level below its
scope; see [System Monitor](../../../../docs/kdos/04-programs/plasma-shell.md#system-monitor).

The build does not check for the QML modules the charts import. They come from
[kquickcharts](#port-kquickcharts), [kirigami](#port-kirigami), [kitemmodels](#port-kitemmodels),
[kdeclarative](#port-kdeclarative), [knewstuff](#port-knewstuff) and
[qt6-qt5compat](#port-qt6-qt5compat). Keep all six in `depends`.
