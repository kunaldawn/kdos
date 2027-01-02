## About
Kamoso is KDE's webcam program. It takes pictures, bursts and videos, and can add effects to them.
It reads the camera through [gstreamer](#port-gstreamer) and [pipewire](#port-pipewire).

## Notes
The camera picture needs `qml6glsink` from [gst-plugins-good](#port-gst-plugins-good). Without it
Kamoso opens a window with no picture.

`build.sh` writes its own desktop entry. `StartupWMClass` must stay `org.kde.kamoso`, the window's
name.
