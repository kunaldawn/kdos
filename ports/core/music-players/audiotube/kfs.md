## About

AudioTube plays songs, albums and playlists from YouTube Music and keeps a local library of
favourites. It asks [python3-ytmusicapi](#port-python3-ytmusicapi) for the catalogue and
[yt-dlp](#port-yt-dlp) for the streams, through Python inside the program.

## Flags

- `-D pybind11_DIR` — The CMake files of [python3-pybind11](#port-python3-pybind11) are inside its
  Python module, which prints where.

## Notes

Without `yt-dlp-config.patch` most songs do not play. yt-dlp must run YouTube's JavaScript, allows
only Deno by default, and reads the setting for [quickjs-ng](#port-quickjs-ng) from a file that
AudioTube would not open.

[qt6-qtmultimedia](#port-qt6-qtmultimedia) must have its GStreamer backend, or the configure stops.

Keep [python3-ytmusicapi](#port-python3-ytmusicapi) at the version `TESTED_YTMUSICAPI_VERSION` in
`src/ytmusic.h` names. With any other, the program shows a warning at every start. Move both in one
change.

A change at YouTube breaks the two Python modules until they are bumped.
