## About

Kasts is KDE's podcast player. It follows feeds, downloads episodes and resumes each one where it
stopped. Nothing is fetched until you refresh.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_LIBVLC=ON` — Requires [vlc](#port-vlc), the default playback
  backend. Upstream drops it in silence.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6BreezeIcons=ON` — Requires [breeze-icons](#port-breeze-icons),
  so the window has its icons under any theme.

## Notes

No switch can require [gstreamer](#port-gstreamer), so the `grep` after the configure stops a build
that did not find it. That backend also needs [gst-plugins-base](#port-gst-plugins-base) and
[gst-plugins-good](#port-gst-plugins-good) at run time.
