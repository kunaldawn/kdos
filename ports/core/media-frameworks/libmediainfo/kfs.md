## About

MediaInfoLib is a library that tells you what is inside a media file. It reads the file's
container (the wrapper format that holds the audio and video together) and every track in it, and
reports the codec, profile, bit depth, frame rate, channel layout, duration and tags. In KDOS it is
the library behind [mediainfo](#port-mediainfo).

Its CMake build lives in `Project/CMake`, which is where `build.sh` runs it.

## Flags

- `-DBUILD_ZENLIB=0` — With `-DBUILD_ZLIB=0`, links the [libzen](#port-libzen) and zlib ports
  instead of the copies the build can compile. This is upstream's default on every system but
  Windows, and the recipe states it explicitly.
- `-DCURL_NO_CURL_CMAKE=ON` — Sends FindCURL, the CMake module that looks for curl, straight to
  pkg-config, the tool that reports where an installed library is. FindCURL's first step asks for
  a `CURLConfig.cmake`, which curl does not install here. With curl required, that miss would stop
  the configure; see
  [A graphical application](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application).
- `-DCMAKE_REQUIRE_FIND_PACKAGE_CURL=ON` — Makes libcurl a requirement, so the configure stops when
  it is missing. A build that finds no libcurl links none, and to read URLs the library loads
  `libcurl` with `dlopen` while the program runs.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_PkgConfig=ON` — Makes pkg-config a requirement. Without
  pkg-config the build installs no `libmediainfo.pc`, the file a pkg-config user reads to find
  this library. The CMake package file, `MediaInfoLibConfig.cmake`, which mediainfo's own build
  finds, is installed either way.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_TinyXML=ON` — Makes the [tinyxml2](#port-tinyxml2) port a
  requirement. Without that port the build compiles the copy in `Source/ThirdParty/tinyxml2` into
  the library.

## Patches

- `musl-size_t.patch` — includes `<stddef.h>` (`<cstddef>` in C++) in the Unix branch of `MediaInfoDLL.h`. That header names the type `size_t` throughout and declares it nowhere. With glibc, `<dlfcn.h>` brings the declaration in; with musl, the C library KDOS uses, it does not, so every program that includes the header fails on its first prototype. The header is installed for other programs to use, so no flag on this build would reach them.
