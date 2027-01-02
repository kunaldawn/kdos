## About
[LabPlot]{.idx} is KDE's program for plotting and analysing scientific data. It reads files, sockets, serial
ports and MQTT, and it can show [cantor](#port-cantor) worksheets beside the plots.

## Flags
- `-D_GNU_SOURCE` — musl declares `exp10` only with it.
- `-D ENABLE_REPRODUCIBLE=ON` — Keeps the compile date out of the About window.
- `-D ENABLE_READSTAT=OFF` — ReadStat is not a port, and upstream would download it.
- `-D ENABLE_VECTOR_BLF=OFF` — It needs two libraries that are not ports.
- `-D LOCAL_QT_ADVANCED_DOCK_DOWNLOAD=OFF`, `-D LOCAL_QT_ADVANCED_DOCK_COPY=ON` — Uses the copy in the source.
- `-D QT_FIND_PRIVATE_MODULES=ON` — The panels and the XLSX reader need Qt's private headers.
- `-D EIGEN3_FOUND=ON` — This and the two after it are variables that [eigen](#port-eigen) does not set and
  LabPlot reads.
- `-D CMAKE_DISABLE_FIND_PACKAGE_KF6UserFeedback=ON` — No usage statistics.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_FFTW3=ON` — This and the others like it stop configure where upstream would
  drop a feature.

## Patches
- `musl-execinfo.patch` — Leaves out a debugging aid that needs glibc's `<execinfo.h>`. To offer upstream: education/labplot.
- `elapsed-timer-include.patch` — Adds a missing `#include <QElapsedTimer>`. To offer upstream: education/labplot.

## Notes
- **Do not require Cantor or NetCDF with a switch.** Their find modules misread it and then find nothing.
  `build.sh` looks for both in `build/build.ninja`.
- **LabPlot always runs under Xwayland.** It sets `QT_QPA_PLATFORM=xcb` itself, because its panels misbehave
  on Wayland.
- **The entry is ours.** It sets the window class, and claims only the file type that the package defines.
