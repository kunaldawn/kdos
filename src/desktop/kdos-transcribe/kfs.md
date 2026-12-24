## About

`kdos-transcribe` adds a **Transcribe** entry to the right-click menu of Dolphin and of every KDE
file dialog, for audio and video files. Choosing it turns the speech in a recording into text.

The entry runs `kdos speech transcribe --notify -- <files>`. That command uses
[whisper.cpp](#port-whisper.cpp) to write what is said in each file into a `.txt` file beside it,
and shows a notification when it is done. Nothing leaves the machine.

The port is one plugin, `/usr/lib/qt6/plugins/kf6/kfileitemaction/kdostranscribe.so`. A plugin is
a small library that a program loads while it runs to gain a feature.

The entry appears only while it can work, which means all of these hold:

- `whisper-cli` is on the `PATH`, the list of directories searched for programs, and `kdos` is
  installed;
- every selected item is a local audio or video file;
- a speech model, the data file the recogniser needs, is where `kdos speech` looks for one. That
  is the file `$KDOS_WHISPER_MODEL` names, if it names a file; otherwise the first `ggml-*.bin` in
  `~/.local/share/whisper.cpp/models`; otherwise the first in each system data directory's
  `whisper.cpp/models`, where [whisper-model-base-en](#port-whisper-model-base-en) puts its model.

## Flags

- `-S "$PORT_SRC"` — Tells CMake where the source code is: the port's own directory. A port that
  is KDOS's own code has no tarball to unpack, so `$SRC` is empty and only the build tree is made
  there.
- `-D KDE_INSTALL_USE_QT_SYS_PATHS=ON` — Installs the plugin into Qt's own plugin directory,
  `/usr/lib/qt6/plugins/kf6/kfileitemaction`. That is where KIO, KDE's file-handling library,
  looks for file-item actions.
- `-D BUILD_TESTING=OFF` — Builds no tests into the package. The QtTest suite in `tests/` is run
  by `make plasmatest` in the development container, not by the image build.
- `-D CMAKE_INSTALL_PREFIX=/usr`, `-D KDE_INSTALL_LIBDIR=lib`, `-D CMAKE_BUILD_TYPE=Release` —
  Set the tree's prefix (the directory everything installs under) and its library directory, and
  ask for an optimised build. Without the library setting ECM, KDE's set of CMake helpers, would
  put libraries under `lib64`.

## Notes

Transcribe is a file-item action plugin rather than a service menu. A service menu is a desktop
file that KIO lists whenever it is installed. KIO 6 has no condition that hides one while a
program or a file is missing. The plugin decides each time the menu opens, so the entry is absent
on a machine with no model.

The plugin's metadata names the file type `application/octet-stream`, which every audio and video
type inherits. The plugin itself narrows that to `audio/` and `video/` types.

The file names go to `kdos` as separate arguments after `--`, so a name that starts with `-` is
never read as an option.
