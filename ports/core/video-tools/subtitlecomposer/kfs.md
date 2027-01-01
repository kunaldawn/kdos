## About
[Subtitle Composer]{.idx} is KDE's subtitle editor. It shows the video, its waveform and the list of
lines together, so that a line can be timed against the sound. It reads and writes SubRip, SubStation
Alpha, WebVTT, MicroDVD and other text formats, reads the picture subtitles of DVDs and Blu-ray discs
and turns them into text, splits, joins and shifts lines, checks for errors, and keeps a translation
beside the original.

## Flags
- `-D QT_MAJOR_VERSION=6` — Builds with Qt 6 and KDE Frameworks 6. The default is 5.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_ICU=ON` — Stops the build when [ICU](#port-icu) is not found. Without
  it a file in an older text encoding cannot be detected and opens as wrong characters.
- `-D CMAKE_DISABLE_FIND_PACKAGE_PocketSphinx=ON` — Leaves out speech recognition, whose library,
  PocketSphinx, is not a port.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations, because the image is
  English only.

## Notes
- **The MIME types are the recipe's own.** Upstream's file ties `*.txt` to MicroDVD subtitles, which
  puts every plain text file in doubt between a text editor and this program, and it repeats types
  [shared-mime-info](#port-shared-mime-info) defines. The recipe's file adds the two types that
  database lacks: a DVD's subtitle index, known by its first line alone, and a Blu-ray disc's
  subtitles.
- **The menu entry is the recipe's own.** Upstream's claims MP4, Matroska and MPEG video, which
  belong to the video players. This one claims subtitle files, and its `StartupWMClass` is the
  Wayland app_id the window gives the desktop.
