## About

Jellyfin Desktop plays films, series and music from a Jellyfin server. It shows the server's web
interface in a [Qt WebEngine](#port-qt6-qtwebengine) view and plays through [mpv](#port-mpv), so the
server can send most files without converting them.

## Flags

- `-D ENABLE_SDL2=ON`, `-D ENABLE_CEC=ON`, `-D ENABLE_LIRC=ON` — Game controllers, a television's
  remote over HDMI, and infrared remotes.
- `-D CMAKE_DISABLE_FIND_PACKAGE_X11=ON` — Leaves out the display-mode switcher, which under Wayland
  reaches only Xwayland.
- `-D MINIZIP_LIBRARY=OFF` — Leaves out the unpacker of downloadable codecs, which this build never
  fetches.

## Notes

- **`Failed to init component: display` at every start is expected**, with no display-mode switcher.
  The setting that matches the screen's refresh rate to the film does nothing.
- **Build only the `JellyfinDesktop` target.** The default one adds upstream's tests.
