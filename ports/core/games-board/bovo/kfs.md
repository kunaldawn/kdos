## About

Bovo is KDE's version of Gomoku, the game of five in a row. You play on a grid drawn to look like
pen and paper, against a computer opponent. You choose how strong the opponent is, and it also
gives hints. At the first start, two computer players play each other as a demonstration.

The computer player runs in a worker thread, a second line of execution inside the program,
through Qt Concurrent.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, the files that show
  the menus and messages in other languages. KDOS's English-only rule applies to every package
  and would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
  `kdoctools_install()` still builds the handbook in every translated language, and kpkg's
  language rule removes `/usr/share/doc/HTML/<lang>/` from the package.
- `-D CMAKE_DISABLE_FIND_PACKAGE_7Zip=ON` — Tells CMake not to look for 7-Zip, so the build
  compresses the theme SVGs (vector images) to SVGZ with gzip. Upstream's
  `cmake/InternalMacros.cmake` uses 7-Zip's `7zz` whenever it finds one and otherwise requires
  gzip. [7zip](#port-7zip) is built in an earlier phase, so without the switch the package would
  follow whatever the build root holds. gzip runs with `-n`, which writes no file name or time
  stamp into the SVGZ files.

## Notes

KDE's compiler settings switch off C++ exceptions, the language's way of reporting an error to
the calling code. Upstream turns them back on for Bovo (`kde_enable_exceptions()`), because the
computer player's board code throws them.

The window's Wayland app_id, the name by which the desktop tells which application a window
belongs to, is `org.kde.bovo`. `KAboutData` builds that desktop file name from the component name
and its organisation domain, `kde.org`. The desktop entry, the file that puts Bovo in the
application menu, has the same file name, and upstream's entry sets no `StartupWMClass`. The task
manager therefore pairs the window with its entry without a patch.
