## About
[Subtitle Composer]{.idx} is KDE's subtitle editor. It shows the video, its waveform and the lines
together, so that you can time a line against the sound. It reads and writes SubRip, SubStation
Alpha, WebVTT and other formats, and turns the picture subtitles of discs into text.

## Flags
- `-D QT_MAJOR_VERSION=6` — The default is 5.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_ICU=ON` — Stop when [ICU](#port-icu) is missing. Without it a file
  in an older text encoding opens as wrong characters.
- `-D CMAKE_DISABLE_FIND_PACKAGE_PocketSphinx=ON` — Leave out speech recognition, whose library is
  not a port.

## Notes
`build.sh` writes its own file types. Upstream's file claims every `*.txt` and repeats types that
[shared-mime-info](#port-shared-mime-info) defines.

It also writes its own desktop entry, because upstream's claims video files.
