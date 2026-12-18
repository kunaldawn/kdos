## About

KPhotoAlbum organises a photo and video collection by what is in it. You tag each picture with
people, places, events and any category of your own, and a search combines them ("Anna, in Goa,
2024"). Tags live in one XML file beside the pictures, which stay where they are.

It is a KDE Frameworks program on Qt 6. Metadata, the details stored inside a picture file, comes
from [exiv2](#port-exiv2). RAW files, a camera's unprocessed pictures, open through
[libkdcraw](#port-libkdcraw), and pictures with GPS positions show on a [marble](#port-marble)
map.

## Flags

- `-D CMAKE_DISABLE_FIND_PACKAGE_Phonon4Qt6=ON` — With `-D CMAKE_DISABLE_FIND_PACKAGE_LIBVLC=ON`:
  stop the build looking for the Phonon and VLC libraries, so video plays through Qt Multimedia
  ([qt6-qtmultimedia](#port-qt6-qtmultimedia)) only. The build compiles a viewer for each backend
  it finds and lets the user choose. Qt Multimedia, which KPhotoAlbum requires anyway, plays what
  the other two would.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Purpose=ON` — With `-D CMAKE_REQUIRE_FIND_PACKAGE_KDcrawQt6=ON`
  and `-D CMAKE_REQUIRE_FIND_PACKAGE_Marble=ON`: require the libraries behind the share menu
  ([purpose](#port-purpose)), RAW images and the map. All three are optional upstream, in the
  KPhotoAlbum project itself. Made required, a missing one stops the configure, the step that
  checks what is installed before anything is compiled, instead of dropping the feature.
- `-D KF_SKIP_PO_PROCESSING=ON` — Compiles none of the translation catalogues, under the
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy).

## Notes

`open-raw.pl` is a Perl script behind a hidden desktop entry: a `.desktop` file that upstream
marks `NoDisplay=true`, which keeps it out of the application menu. The script opens a picture's
RAW original in the first RAW developer it finds from a fixed list of paths. Of those paths,
`/usr/bin/darktable` is the one a port installs. The entry is offered under Open With, and
`kde-mimeapps.list` keeps Gwenview the default for the image types it claims. [perl](#port-perl)
is in `depends` for the script.

Depending on `marble` puts Marble in `43_toolkits`, the phase of an application another port
depends on.
