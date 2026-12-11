## About
[RKWard]{.idx} is a KDE front end to the [R](#port-R) statistics language. It gives you a console,
a script editor, a spreadsheet-like data editor, menu-driven dialogs for common analyses, and an
output window for results, plots and R Markdown previews. R itself runs in a separate backend
process, `rkward.rbackend`, which the window talks to.

## Flags
- `-D FORCE_WITH_QWEBENGINE=ON` — builds the HTML renderer of the output, help and preview windows
  on QtWebEngine alone and makes Qt6WebEngineWidgets a required package, so a missing QtWebEngine
  stops the configure at the package check. Without the switch upstream builds whichever of the
  QtWebEngine and QtWebView renderers it finds, and stops only when it finds neither.
- `-D FORCE_WITH_QWEBVIEW=OFF` — builds no QtWebView renderer, so the QtWebEngine one is the only
  renderer in the package. It is upstream's default, named outright.
- `-D DLOPEN_RLIB=ON` — the backend opens `libR.so` with `dlopen()`, the call that loads a shared
  library while a program runs, rather than linking it. The backend therefore follows the R that
  is installed. It is upstream's default, named outright.
- `-D R_EXECUTABLE=/usr/bin/R` — names the R program. The configure runs it to find `R_HOME`, R's
  include directory and its library, and the same path is compiled into RKWard to start R with.
  Upstream otherwise searches the `PATH`.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KDSingleApplication-qt6=ON` — stops the configure if
  [kdsingleapplication](#port-kdsingleapplication) is missing. Upstream otherwise falls back to
  the copy under `3rdparty/` and links it statically, which puts that copy inside the program.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Crash=ON` — makes KCrash, an optional component upstream,
  required, so the crash handler is always linked.

## Notes
The build packs RKWard's own R packages, `rkward` and `rkwardtests`, into tarballs under
`/usr/share/rkward/rpackages`. RKWard installs them from there when it runs:

- On start RKWard copies the tarballs into `.rkward_packages` under its files directory
  (`~/.rkward` unless the settings name another).
- The backend installs them with `install.packages()` into a library of its own there,
  `.rkward_packages/<R version>`. It does so whenever loading `rkward` from that library fails or
  finds a different RKWard version: on first start and after an upgrade.

`build.sh` fails if the `rkward.tgz` tarball or the `rkward` program is missing from the package.

The desktop entry, the file that lists a program in the application menu, is KDOS's own.
`build.sh` writes it over upstream's to add `StartupWMClass=org.kde.rkward`, the Wayland app id
KAboutData sets (see
[`kdos appid`](../../../../docs/kdos/04-programs/kdos-command.md#kdos-appid)). Every MIME type the
entry claims is defined by the XML files the port installs; a MIME type is a label for a kind of
file.
