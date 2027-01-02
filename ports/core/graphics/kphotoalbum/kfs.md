## About

KPhotoAlbum organises pictures and videos by people, places and events. The tags are in one XML file
beside the pictures.

## Flags

- `-D CMAKE_DISABLE_FIND_PACKAGE_Phonon4Qt6=ON`, `-D CMAKE_DISABLE_FIND_PACKAGE_LIBVLC=ON` — Video
  plays through Qt Multimedia only.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Purpose=ON` — With its two like, stops the build when sharing,
  RAW files or the map would drop out.

## Notes

[perl](#port-perl) is a run-time dependency, for `open-raw.pl`.
