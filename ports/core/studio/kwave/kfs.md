## About

Kwave is KDE's sound editor: it records, cuts and filters sound, and reads and writes WAV, FLAC,
MP3, Ogg Vorbis and Opus.

## Flags

- `-D WITH_OSS=OFF` — on by default.
- `-D WITH_MP3=ON` — reads with [libmad](#port-libmad) and [taglib](#port-taglib).

## Notes

- MP3 export runs the `lame` program. The build does not miss it, so keep [lame](#port-lame) in
  `depends`.
- `build.sh` writes its own desktop entry, without `MimeType`, so that Kwave is not offered for any
  file type.
