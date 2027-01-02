## About

audiocd-kio shows an audio CD in Dolphin as folders of WAV, FLAC, Ogg Vorbis, Opus and MP3 files.
Copying a file out rips and encodes the track.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_FLAC=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_OggVorbis=ON` — stop when the
  library is missing; upstream then drops the format and says nothing.

## Notes

It needs xiph's [cdparanoia](#port-cdparanoia); the library of libcdio has other headers and names.

[lame](#port-lame) and [opus-tools](#port-opus-tools) are run, not linked. Without one, its folder is
hidden.
