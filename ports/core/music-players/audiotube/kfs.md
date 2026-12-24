## About

AudioTube is a client for YouTube Music, with an interface built on Kirigami, KDE's toolkit for
QML interfaces. It searches the catalogue, streams songs, albums and playlists, and keeps a local
library of favourites and history.

The program is written in C++ and embeds Python through
[python3-pybind11](#port-python3-pybind11), a library that lets C++ and Python code call each
other. It calls [python3-ytmusicapi](#port-python3-ytmusicapi) for the catalogue and
[yt-dlp](#port-yt-dlp) for the stream addresses. Playback goes through Qt Multimedia.

## Flags

- `-D pybind11_DIR` — tells CMake where pybind11's CMake package is: the directory that
  `python3 -m pybind11 --cmakedir` prints. A CMake package is the set of files that tells a build
  how to use a library. [python3-pybind11](#port-python3-pybind11) is installed by pip as a Python
  module, and the module reports where its CMake files are. With this flag,
  `find_package(pybind11 REQUIRED)` finds the copy that module carries, as in the tree's other
  pybind11 consumers (`freecad`, `gnuradio`).
- `-D KF_SKIP_PO_PROCESSING=ON` — skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Patches

`yt-dlp-config.patch` gives AudioTube's downloader the JavaScript runtimes that yt-dlp's
configuration files name. YouTube hides most stream addresses behind JavaScript challenges, which
yt-dlp solves by running [python3-yt-dlp-ejs](#port-python3-yt-dlp-ejs)'s scripts in a JavaScript
engine it is allowed to use, and its built-in default allows only Deno, which is not a port.
`/etc/yt-dlp/config` allows [quickjs-ng](#port-quickjs-ng)'s `qjs` with `--js-runtimes quickjs`,
but AudioTube imports yt-dlp as a Python module, and a `YoutubeDL` built with no options reads no
configuration file. Unpatched, every song whose stream needs a challenge solved fails to play.
The patch reads the configuration files through `yt_dlp.parse_options`, as the `yt-dlp` command
does, and takes only `js_runtimes` and `remote_components` from them; the command's other
options, its output templates and post-processors among them, stay the command's. A
`~/.config/yt-dlp/config` of the user's own reaches AudioTube's runtimes as it reaches the
command's, and an `--ignore-config` in it skips `/etc/yt-dlp/config` for both.

## Notes

AudioTube plays only through Qt Multimedia's GStreamer backend. The configure step stops with
`QtMultimedia gstreamer backend not found` unless the `Qt6::QGstreamerMediaPlugin` target exists.
[qt6-qtmultimedia](#port-qt6-qtmultimedia) installs that target because it builds the GStreamer
backend beside the FFmpeg one. A qt6-qtmultimedia built with FFmpeg alone leaves this port unable
to configure.

[gstreamer](#port-gstreamer), [gst-plugins-base](#port-gst-plugins-base),
[gst-plugins-good](#port-gst-plugins-good) and [gst-plugins-bad](#port-gst-plugins-bad) are in
`depends` for the decoders and demuxers the streams need at run time.

The configure step imports `yt_dlp` and `ytmusicapi` with the build's Python. It fails if either
import fails, or if ytmusicapi is older than 1.10.2.

At every start, the program loads ytmusicapi and compares the module's version with
`TESTED_YTMUSICAPI_VERSION` in `src/ytmusic.h`. The string is fixed in the source and no build
option sets it. For any other version, newer ones included, the program does two things and then
carries on:

- `src/ytmusic.cpp` writes two lines to standard error, `Running with untested version of
  ytmusicapi` and the version it supports.
- `src/asyncytmusic.cpp` raises the program's error signal with the same message. The text goes
  to standard error, and `Main.qml` shows it in the window as a passive notification.

AudioTube 26.08.3 names 1.12.2 there, and [python3-ytmusicapi](#port-python3-ytmusicapi) is
held at that version, so neither report appears. When a Gear release names a newer version, that
port moves to it in the same change.

Both modules talk to an unofficial interface of a commercial service. A change on YouTube's side
breaks them until they are bumped; the program itself does not change.

Three more dependencies each have one job:

- [purpose](#port-purpose) provides the share menu.
- [qt6-qt5compat](#port-qt6-qt5compat) provides the `Qt5Compat.GraphicalEffects` QML module.
- [qqc2-desktop-style](#port-qqc2-desktop-style) is in `depends` because `main.cpp` selects its
  `org.kde.desktop` style when no other is set.

`KAboutData` gives the window the app_id `org.kde.audiotube`, the name of upstream's entry.
