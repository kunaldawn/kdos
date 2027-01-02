## About
[OBS Studio]{.idx} records the screen and streams it live. You build a scene from windows, cameras,
images and text, and mix the sound. It captures the screen through
[PipeWire](../../../../docs/kdos/03-architecture/session.md#screen-capture-and-the-clipboard).

## Flags
- `OBS_VERSION_OVERRIDE` — The version OBS reports. A tarball has no git data to read it from.
- `CMAKE_COMPILE_WARNING_AS_ERROR=OFF`, `-Wno-incompatible-pointer-types` — Do not stop on a warning
  from a newer compiler.
- `ENABLE_JACK=ON` — Off by default. The JACK library is [pipewire](#port-pipewire)'s.
- `ENABLE_BROWSER=OFF`, `ENABLE_WHATSNEW=OFF` — They need the Chromium Embedded Framework, which is
  not a port.
- `ENABLE_WEBSOCKET=OFF`, `ENABLE_WEBRTC=OFF`, `ENABLE_SNDIO=OFF`, `ENABLE_AJA=OFF`,
  `ENABLE_NVENC=OFF` — Their libraries are not ports.
- `ENABLE_DECKLINK=OFF` — A card works only with a closed driver.
- `ENABLE_QSV11=OFF` — Intel graphics encode through VA-API instead.
- `ENABLE_SERVICE_UPDATES=OFF` — Do not download the list of streaming services at each start.
- `ENABLE_LIBFDK=OFF` — Its licence cannot be mixed with the GPL.

## Notes
Keep the check that `obs-filters.so` links librnnoise. Without [rnnoise](#port-rnnoise) OBS builds
its own copy and only warns.

Upstream's desktop entry has the wrong `StartupWMClass`, so `build.sh` writes its own.

The `linux-capture` plugin sees only Xwayland windows. Use the PipeWire source.
