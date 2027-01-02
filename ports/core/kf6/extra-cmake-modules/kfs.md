## About

Extra CMake Modules ([ECM]{.idx}) is KDE's collection of CMake modules. Every KDE library and
application needs it to configure, and so do other Qt programs such as fcitx5 and flameshot.

## Flags

- `-D BUILD_MAN_DOCS=ON` — Builds `ecm(7)` and its pages, with Sphinx.
- `-D BUILD_HTML_DOCS=OFF`, `-D BUILD_QTHELP_DOCS=OFF` — Builds neither the HTML nor the Qt Help
  reference.

## Notes

Without `sphinx-build` CMake turns the manual pages off and goes on, so `build.sh` checks for
`ecm.7`.

ECM chooses `lib64` by itself, whatever `CMAKE_INSTALL_LIBDIR` says. That is why every KDE recipe
passes `-DKDE_INSTALL_LIBDIR=lib`.
