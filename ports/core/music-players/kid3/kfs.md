## About

Kid3 edits the tags of audio files, the title, artist and similar details stored inside each file.
It handles ID3v1 and v2 in MP3, Vorbis comments in Ogg, Opus and FLAC, MP4 atoms, APE and more. It
works on one file or a whole folder at a time, builds file names from tags and tags from file
names, and looks tracks up in MusicBrainz, Discogs and AcoustID.

It reads and writes tags through [taglib](#port-taglib), [flac](#port-flac) and
[libvorbis](#port-libvorbis).

## Flags

- `-D WITH_APPS="KDE;CLI"` — builds two front ends: the KDE Frameworks program `kid3` and the
  command-line `kid3-cli`. Upstream's other front ends, the plain-Qt `kid3-qt` and the QML one
  meant for Android, are the same editor again.
- `-D BUILD_WITH_QT6=ON` — chooses Qt 6. Without it the build takes Qt 5 when both are installed.
- `-D WITH_LIBDIR=lib/kid3` — puts the private libraries and plug-ins under `/usr/lib/kid3`, where
  the programs look for them.
- `-D WITH_MP4V2=OFF` — handles MP4 tags through TagLib, which reads them, rather than through
  mp4v2, which is not a port.
- `-D WITH_CHROMAPRINT=ON` — with `-D WITH_FFMPEG=ON`: builds the AcoustID fingerprint import.
  It works through [chromaprint](#port-chromaprint) and decodes the audio with
  [ffmpeg](#port-ffmpeg).
- `-D WITH_READLINE=ON` — gives `kid3-cli` line editing and history.
- `-D WITH_DBUS=ON` — builds the D-Bus interface that a script uses to drive a running Kid3.
