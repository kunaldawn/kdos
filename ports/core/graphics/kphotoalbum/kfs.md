## About

KPhotoAlbum organises a photo and video collection by what is in it: each picture is tagged
with people, places, events and any category of your own, and a search combines them ("Anna,
in Goa, 2024"). Tags live in one XML file beside the pictures, which stay where they are. It is a
KDE Frameworks program on Qt 6; metadata comes from [exiv2](#port-exiv2), RAW files open through
[libkdcraw](#port-libkdcraw), and pictures with GPS positions show on a [marble](#port-marble)
map.

## Flags

- `-D CMAKE_DISABLE_FIND_PACKAGE_Phonon4Qt6=ON` — With `-D CMAKE_DISABLE_FIND_PACKAGE_LIBVLC=ON`:
  play video through Qt Multimedia ([qt6-qtmultimedia](#port-qt6-qtmultimedia)) only. The build
  compiles a viewer for each backend it finds and lets the user choose; Qt Multimedia, which
  KPhotoAlbum requires anyway, plays what the other two would.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Purpose=ON` — With `-D CMAKE_REQUIRE_FIND_PACKAGE_KDcrawQt6=ON`
  and `-D CMAKE_REQUIRE_FIND_PACKAGE_Marble=ON`: the share menu ([purpose](#port-purpose)), RAW
  images and the map are optional upstream; required, a missing one stops the configure instead
  of dropping the feature.
- `-D KF_SKIP_PO_PROCESSING=ON` — compile none of the translation catalogues, under the
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy).

## Notes

`open-raw.pl`, a Perl script behind a hidden desktop entry, opens a picture's RAW original in the
first RAW developer it finds from a fixed list of paths, of which `/usr/bin/darktable` is the one
a port installs; it is offered under Open With, and `kde-mimeapps.list` keeps Gwenview the
default for the image types it claims. [perl](#port-perl) is in `depends` for it.

Depending on `marble` puts Marble in `43_toolkits`, the phase of an application another port
depends on.
