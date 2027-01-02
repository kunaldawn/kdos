## About

Kid3 edits the tags of audio files, one or a folder at a time, and looks tracks up in MusicBrainz
and Discogs.

## Flags

- `-D WITH_APPS="KDE;CLI"` — Builds `kid3` and `kid3-cli`. Upstream's other front ends are the same
  editor.
- `-D WITH_LIBDIR=lib/kid3` — Keeps the private libraries out of `/usr/lib`.
- `-D WITH_MP4V2=OFF` — TagLib reads MP4 tags; mp4v2 is not a port.
