## About

audiocd-kio lets you browse an audio CD in the file manager as if it were a folder of music
files. It is the `audiocd:/` KIO worker: a plugin that teaches KDE programs to open addresses
that start with `audiocd:/`.

An audio CD opened in Dolphin shows its tracks as WAV files. Beside them are folders that hold
the same tracks as FLAC, Ogg Vorbis, Opus and MP3. Copying a file out of one of those folders
rips and encodes that track, which means it reads the audio off the disc and converts it to that
format.

Track names come from CDDB, an online database of album and track names, through
[libkcddb](#port-libkcddb). A System Settings page sets the encoders' quality and the ripper's
error correction. A Solid action offers to open a disc when you insert one; Solid is the KDE
library that notices hardware as it appears.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_FLAC=ON` — With `-D CMAKE_REQUIRE_FIND_PACKAGE_OggVorbis=ON`:
  make [flac](#port-flac) and [libvorbis](#port-libvorbis) with [libogg](#port-libogg)
  requirements, so the configuration stops when one is missing. The two encoders link these
  libraries, and upstream leaves each encoder out without a word when its library is missing. The
  Ogg encoder also needs `vorbis_bitrate_addblock`, which the module checks for and every current
  libvorbis has.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Make [kdoctools](#port-kdoctools) a
  requirement. Upstream finds it as optional. Without it, upstream drops the handbooks of the
  worker and of the settings page.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. kpkg's
  English-only rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Silences the CMake warnings that are meant for the project's own developers.

## Notes

The disc is read by xiph's cdparanoia-III library from [cdparanoia](#port-cdparanoia). The
bundled `FindCdparanoia.cmake` looks for it as `cdda_interface.h`, `libcdda_interface` and
`libcdda_paranoia`. libcdio's paranoia installs other headers and names, so it does not satisfy
the search.

The configure step also prepares a copy of `cdda_interface.h` that compiles as C++. It passes the
header through `sed` into `cdda_interface.hpp` in the build directory. On the way it renames a
member called `private` and deletes the header's static `strerror_tr` table. cdparanoia's
`gcc.patch` already names that member `private_data`, so the rename matches nothing here. This is
upstream's own build step, and it leaves the installed header alone.

The MP3 and Opus encoders are not linked into the worker. They run [lame](#port-lame) and
`opusenc` from [opus-tools](#port-opus-tools) and pipe the audio to them. Both ports are in
`depends` so that the programs are present at run time, and each encoder's folder is hidden when
its program is not found. The WAV and CDA folders need neither.

The drive is `/dev/sr0` or another `/dev/sr*` node, and only a user allowed to open it can read the
disc.
