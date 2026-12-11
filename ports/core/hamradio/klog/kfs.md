## About

KLog is a logbook for amateur radio: it logs each contact made on the air. It also:

- tracks DXCC, an award for confirmed contacts with 100 or more countries, and other awards;
- imports and exports ADIF, the file format logging programs exchange logs in;
- exchanges confirmations with LoTW and eQSL, two online services that confirm contacts;
- shows a DX cluster, a feed of stations other operators report hearing.

KLog is built against Qt 6, the toolkit that draws its windows. It reads the radio's frequency and
mode through [hamlib](#port-hamlib).

## Flags

- `-DKLOG_COVERAGE=OFF` — Build without test coverage instrumentation, which is extra code that
  records which lines the tests run. Upstream turns it on by default.

## Patches

- `no-update-check.patch` — Make `checkNewVersions` default to false in `src/mainwindow.cpp`, both at start-up and when the settings are read, and leave its check box in `src/setuppages/setuppagemisc.cpp` unticked by default. Without the patch, KLog asks GitHub's API for its latest release at every start. The box on the settings page still turns the check on.

## Notes

Upstream installs its icon as an SVG under hicolor's `scalable` directory and as a single
256-pixel PNG under `/usr/share/pixmaps`. `build.sh` adds hicolor PNGs at the sizes in its loop,
rasterised from `src/klog.svg`.

`build.sh` also writes the desktop entry, the file that puts a program in the application menu,
over upstream's, which names no window class. The desktop uses the window class to match an open
window to its entry. Qt builds the Wayland app id from the reversed organisation domain,
`klog.xyz`, and the executable's name, so the entry's `StartupWMClass` is `xyz.klog.klog`.
