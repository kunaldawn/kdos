## About

Kamoso is KDE's webcam booth: a program that takes pictures, bursts and videos with a camera and
can apply effects to them. It reads the camera through [gstreamer](#port-gstreamer) and
[pipewire](#port-pipewire), and shares what you take through [purpose](#port-purpose).

## Flags

- `-D BUILD_DOC=ON` — Builds the handbook, Kamoso's manual, through
  [kdoctools](#port-kdoctools). This is upstream's default, and the recipe passes it by name.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`, because the
  image is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D PATCHED_GSTREAMER=OFF` — Asks for GStreamer 1.26.3 or later, the first release with the
  camera-source change Kamoso relies on. The other setting accepts an older GStreamer that
  carries that change as a patch. This is upstream's default, and the recipe passes it by name;
  [gstreamer](#port-gstreamer) is newer.

## Notes

The desktop entry, the file that puts Kamoso in the application menu, is KDOS's own and is
written over upstream's. Its `StartupWMClass` is `org.kde.kamoso`. That is the desktop file name
KAboutData sets and the window's Wayland app_id, the name the window gives the desktop, so the
task manager can match the window to its entry.
