## About
[TeXstudio]{.idx} is a Qt 6 editor for LaTeX, with completion, spelling and a PDF viewer that follows
the source. It runs the compilers of [texlive](#port-texlive).

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Hunspell=ON` — without [hunspell](#port-hunspell), upstream compiles
  its own copy and says nothing.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_QuaZip-Qt6=ON` — the same for [quazip](#port-quazip).
- `-D CMAKE_DISABLE_FIND_PACKAGE_QTermWidget=ON` — the terminal panel's library is not a port.
- `-D TEXSTUDIO_ENABLE_MEDIAPLAYER=ON` — plays videos embedded in a PDF.

## Patches
- `no-update-check.patch` — turns the check for a new release off by default; the preference stays.

## Notes
Without `poppler-qt6`, upstream builds an editor with no PDF viewer and reports no error. `build.sh`
reads `CMakeCache.txt` and stops.

The HTML manual stays in the package, because the Help menu opens it. kpkg's
[HTML prune](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy) has an
exception for it.
