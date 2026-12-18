## About

Koko, named Photos in the menu, is KDE's Kirigami gallery (Kirigami is KDE's toolkit for
interfaces written in QML). It indexes the pictures and videos under the Pictures folder and
groups them by folder, by date and by the place they were taken. It plays slideshows and
videos, and it crops, rotates and resizes images through
[kquickimageeditor](#port-kquickimageeditor).

Places come from the photos' GPS tags, read with [exiv2](#port-exiv2). Koko matches them offline
against the GeoNames city and region tables, which ship in the tarball and are installed under
`/usr/share/koko`.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6PrintSupport=ON` — Requires Qt Print Support, which Koko
  uses for printing a picture. Upstream, the Koko project itself, asks for it as an optional
  component and leaves the print action out without it. The module is part of
  [qt6-qtbase](#port-qt6-qtbase). Made required, its absence stops the configure, the step that
  checks what is installed before anything is compiled.
- `-D CMAKE_DISABLE_FIND_PACKAGE_XCB=ON` — Builds no XCB code. XCB is a library for talking to
  an X11 display. That code reads the display's colour profile only when Koko runs on the X11
  platform plugin, which on KDOS it does not. With the search refused, headers that happen to be
  present cannot compile it in.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Video playback is the `QtMultimedia` QML module of [qt6-qtmultimedia](#port-qt6-qtmultimedia),
and the shortcut settings come from [kirigami-app-components](#port-kirigami-app-components).
The configure checks the latter and not the former.

Formats beyond Qt's own (AVIF, HEIF, PSD, RAW previews and the rest) are decoded by the Qt image
plugins of [kimageformats](#port-kimageformats), loaded at run time.

The desktop entry, the `.desktop` file that puts Koko in the menu, claims most image and video
types. Several entries can claim one type. Which program then opens a file of that type is decided
by the desktop's `mimeapps.list`, not by the order the entries were installed. Only a type that no
`mimeapps.list` names falls to whichever entry sorts first.

The unit tests are compiled whatever `BUILD_TESTING` says and are not installed.
