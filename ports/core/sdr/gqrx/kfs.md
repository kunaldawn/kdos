## About

Gqrx is a software-defined radio receiver: a program that does the work of a radio set in
software, using the raw signal a radio device hands to the computer. It tunes and demodulates AM,
FM and SSB, which means it recovers the sound from the radio signal. While it does, it shows a
live spectrum and waterfall (signal strength against frequency, and the same picture scrolling
over time).

It is a Qt 6 program built on [GNU Radio](#port-gnuradio). It reaches the radio hardware through
[gr-osmosdr](#port-gr-osmosdr), which in turn drives RTL-SDR, Airspy, HackRF, bladeRF, USRP and
anything [SoapySDR](#port-soapysdr) supports.

## Flags

- `-DCMAKE_POLICY_DEFAULT_CMP0167=NEW` — makes every `find_package(Boost)` in the configure read
  Boost's own config package instead of CMake's old FindBoost module. That includes the calls
  GNU Radio's installed CMake package makes. The module looks for a `libboost_system` library
  file, and Boost.System is header-only, so the search through it fails.
  [gnuradio](#port-gnuradio) sets the same policy for the same reason.
- `-DFORCE_QT6=ON` — requires Qt 6. Without it, configure tries Qt 6 quietly and falls back to
  Qt 5 when Qt 6 is not found, which would build against a different toolkit than `depends`
  names.
- `-DLINUX_AUDIO_BACKEND=Pulseaudio` — plays demodulated audio through the PulseAudio API
  ([libpulse](#port-libpulse)), which PipeWire serves on KDOS (see
  [Audio](../../../../docs/kdos/03-architecture/session.md#audio)). The other choices are
  PortAudio and GNU Radio's own audio sink. Pulseaudio is also upstream's default.
- `-DCUSTOM_AIRSPY_KERNELS=OFF` — leaves out what upstream calls "non-standard Airspy
  optimizations". With it on (upstream's default), gqrx sets the source's bandwidth to its
  decimation rate whenever the input device string contains `airspy`.
  [gr-osmosdr](#port-gr-osmosdr)'s Airspy source answers by loading one of its built-in IQ
  conversion filter kernels into the radio. With it off, the radio keeps its own filter.
- `-DCCACHE=OFF` — stops gqrx from choosing a compiler cache by itself. Its configure looks for a
  `ccache` program and, when it finds one, sets it as the compiler launcher, the program each
  compile is run through. Presetting the cache variable to `OFF` stops that search. Whether a
  compile goes through [ccache](#port-ccache) is then left to the `CMAKE_C_COMPILER_LAUNCHER`
  and `CMAKE_CXX_COMPILER_LAUNCHER` the build environment sets.

## Notes

Upstream's build does not install its manual page, `resources/gqrx.1`, so `build.sh` installs
it.

Upstream installs a `dk.gqrx.gqrx.desktop`, the desktop entry that lists the program in the
application menu, and the recipe writes its own over it. The entry has to name the app id, the
name a window gives so the desktop can match it to its entry. gqrx sets no desktop file name, so
Qt's Wayland plugin makes the app id from the reversed organisation domain (`gqrx.dk`) and the
executable's name: `dk.gqrx.gqrx`. The entry repeats that value in `StartupWMClass`.

`build.sh` also rasterises the SVG icon to PNGs from 32 to 256 pixels (see
[Desktop entries belong to the port](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port)).
