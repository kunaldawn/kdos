## About

MediaInfoLib reports what is in a media file: the container, the tracks, their codecs and their
tags. [mediainfo](#port-mediainfo) is the program on top of it. The CMake project is in
`Project/CMake`.

## Flags

- `-DCURL_NO_CURL_CMAKE=ON` — do not look for a `CURLConfig.cmake`, which the tree's curl does not
  install; as curl is required, configure would stop.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_CURL=ON` — otherwise the library is loaded at run time and not
  linked.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_PkgConfig=ON` — without pkg-config no `libmediainfo.pc` is
  installed.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_TinyXML=ON` — otherwise the copy in the source is compiled in.

## Patches

- `musl-size_t.patch` — Includes `<stddef.h>` in the installed `MediaInfoDLL.h`, which uses `size_t`; on musl no other header brings it in, and programs that include the header fail to compile.
