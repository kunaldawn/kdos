## About

[Skanlite]{.idx} is KDE's image-scanning program. It previews a page, lets you select an
area, and saves the scan as an image.

It drives the scanner through [libksane](#port-libksane) and [ksanecore](#port-ksanecore) over
SANE, the scanner access layer. So it can use any scanner that
[sane-backends](#port-sane-backends) or [sane-airscan](#port-sane-airscan) can reach, including a
network scanner that speaks eSCL or WSD, two protocols for scanning over a network without a
vendor driver.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Build and install no interface translations. The packager
  removes every non-English catalogue and translated handbook in any case (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so the switch only saves build time.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Stop the build unless KDE's documentation
  tools are found. Upstream looks them up as optional. With them the handbook is built and Help
  opens a local copy; without them it is left out with only a CMake warning.

## Notes

Upstream installs its icon, `sc-apps-org.kde.skanlite.svg`, as the scalable hicolor icon
`org.kde.skanlite`, which Plasma draws as it is.

`build.sh` replaces upstream's desktop entry, the file that puts the program in the application
menu. The reason is the app id, the name a Wayland window reports so that the desktop can match
it to its menu entry. `KAboutData` sets the desktop file name, so the Wayland app id is
`org.kde.skanlite`, not upstream's `skanlite`, and the new entry names it in `StartupWMClass`.
