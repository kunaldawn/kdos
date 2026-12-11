## About

Dragon Media Backend is KDE's audio playback library for music players: it decodes whatever
[ffmpeg](#port-ffmpeg) decodes, reads local files and anything KIO can open, plays audio CDs
through [libcdio](#port-libcdio), carries the ICY metadata of internet radio, keeps its volume in
step with the desktop's per-application volume, and computes spectrum data for visualisations with
[kissfft](#port-kissfft). [Elisa](#port-elisa) plays through it. Output goes through a plugin,
loaded from `/usr/lib/qt6/plugins/DragonMediaBackend/AudioSink`: PipeWire, PulseAudio or SDL. A
QML module, `org.kde.dragonmediabackend`, exposes the player to Qt Quick.

## Flags

- `-D BUILD_EXAMPLES=OFF` — No example players. Off is upstream's default, named.
- `-D Fetch=OFF` — Never download a dependency. With it on, the configure fetches SDL, KISS FFT
  and QCoro from their Git repositories through CMake's FetchContent when they are not installed
  and builds them inside this library; off, upstream's default, a missing one stops the configure,
  which is what an offline build needs.

## Notes

KDE publishes the 0.90 series under `unstable/` on download.kde.org, as the beta of its 1.0
release; Elisa in KDE Gear 26.12 requires 0.90.0 or newer, so the tree takes the newest 0.90
release.

The PipeWire, PulseAudio and audio CD parts are pkg-config checks with no switch: each is built
when its library is found and left out silently otherwise, so [pipewire](#port-pipewire),
[libpulse](#port-libpulse) and [libcdio](#port-libcdio) are all in `depends`. SDL 3
([sdl3](#port-sdl3)) is the one output the configure requires, and it is used for audio alone.

The library is C++23 and uses `std::stop_token` and `std::jthread`; GCC's libstdc++ has both, so
the configure's fallback to Clang's `-fexperimental-library` is never taken.
