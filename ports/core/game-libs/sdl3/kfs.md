## About

SDL 3 gives games a window, graphics, sound and input. It holds the drivers for SDL 2 programs too,
which reach it through [sdl2-compat](#port-sdl2-compat). Its one video driver is Wayland; sound goes
to PipeWire, then PulseAudio, then ALSA.

## Flags

- `-DSDL_TEST_LIBRARY=OFF` — Builds no `SDL3_test`.
- `-DSDL_RPATH=OFF` — Keeps an `-rpath` out of `sdl3.pc`, which every program linked through it
  would carry and the lint warns about.
- `-DSDL_X11=OFF` — Every SDL program has the Wayland path. `SDL_VIDEODRIVER=x11` opens no window.
- `-DSDL_KMSDRM=OFF` — A program drawing straight to the display would take it from KWin. Outside
  KWin, SDL reports "No available video device".
- `-DSDL_JACK=ON` — [pipewire](#port-pipewire) installs `jack.pc`; see
  [JACK programs on the host](../../../../docs/kdos/03-architecture/session.md#jack-programs-on-the-host).
- `-DSDL_SNDIO=OFF`, `-DSDL_IBUS=OFF` — Neither is a port. Input methods go through fcitx over
  D-Bus.
- `-DSDL_HIDAPI_LIBUSB=ON` — Reaches the controllers with no usable hidraw node, such as the
  GameCube adapter.
- `-DSDL_INSTALL_DOCS=ON` — Installs the manual pages, which need [perl](#port-perl).

## Notes

SDL opens most libraries at run time and its probes skip a missing one in silence. Keep each in
`depends`, [libusb](#port-libusb) and [liburing](#port-liburing) included, or the feature drops out
of the build.

`SDL2COMPAT_X11` in sdl2-compat stays off for as long as `SDL_X11` does here.
