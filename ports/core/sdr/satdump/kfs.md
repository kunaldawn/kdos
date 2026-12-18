## About

[SatDump]{.idx} turns the radio signals of weather and science satellites into images and
calibrated products. It receives, demodulates and decodes their downlinks (NOAA and MetOp HRPT
and APT, Meteor LRPT, GOES, FengYun, and many more). A downlink is the transmission a satellite
sends to the ground.

It runs live from a radio or from a recording, and it comes as two programs:

- `satdump-ui` is the OpenGL interface, drawn through GLFW and Dear ImGui;
- `satdump` is the command-line pipeline runner.

Each satellite family, radio and audio sink is a plugin, a separate library the program loads,
under `/usr/lib/satdump/plugins`.

## Flags

- `CXXFLAGS="$CXXFLAGS -Wno-template-body -DSOL_NO_LUA_HPP=1"` — two fixes for the bundled sol2,
  the C++ binding of the Lua that SatDump compiles in. The first: sol2 has a template member that
  names a member its class does not have. GCC checks template bodies that are never instantiated
  and rejects it unless `-Wtemplate-body` is off. The second: SatDump puts the headers of its
  bundled Lua first on the include path, but sol2 includes `<lua.hpp>`, which the bundle lacks.
  The system [lua](#port-lua)'s copy is found in its place and pulls in the system release's
  `lua.h`, which sol2 rejects. `SOL_NO_LUA_HPP` makes sol2 include `lua.h`, `lualib.h` and
  `lauxlib.h` itself, all three from the bundle.
- `-DBUILD_GUI=ON`, `-DBUILD_GLES=OFF` — Build `satdump-ui`, and build it on desktop OpenGL
  rather than OpenGL ES.
- `-DBUILD_TOOLS=OFF` — Builds no developer tool programs. This is upstream's default.
- `-DBUILD_ZIQ=ON`, `-DBUILD_ZIQ2=OFF` — Let SatDump read and write its compressed ZIQ baseband
  format, a recording of the raw radio signal, with [zstd](#port-zstd). The work-in-progress ZIQ2
  is left out.
- `-DBUILD_OPENCL=ON`, `-DBUILD_OPENMP=ON` — Turn on GPU acceleration through OpenCL, linked
  against the [ocl-icd](#port-ocl-icd) loader, and OpenMP on the CPU. When the loader finds no
  OpenCL device, SatDump runs the accelerated steps on the CPU instead.
- `-DBUILD_DOCS=OFF` — Builds no Doxygen documentation.
- `-DENABLE_INSTALL=ON` — Generates the install target. This is upstream's default.
- `-DPLUGINS_ALL=ON` — Builds every satellite decoder plugin.
- `-DPLUGIN_SCRIPTING=OFF`, `-DPLUGIN_BOCHUM_SUPPORT=OFF`, `-DPLUGIN_BITVIEW_APP=OFF`,
  `-DPLUGIN_GVAR_EXTENDED=OFF` — Leave out the experimental scripting plugin, the Bochum-specific
  plugin, the work-in-progress BitView application and the GVAR Extended plugin. `PLUGINS_ALL`
  covers none of them.
- `-DPLUGIN_RTLSDR_SDR_SUPPORT=ON` — and the other radio sources set `ON`: these build the
  plugin for each radio by name. The hardware ones are RTL-SDR, Airspy, HackRF, bladeRF, MiriSDR
  and RFNM, Airspy HF+, LimeSDR, PlutoSDR (through [libiio](#port-libiio) and
  [libad9361](#port-libad9361)) and USRP (through [uhd](#port-uhd)). The network sources are
  rtl_tcp, SpyServer, the SDR++ server, a raw network stream, and SatDump's own remote source.
- `-DPLUGIN_SDRPLAY_SDR_SUPPORT=OFF`, `-DPLUGIN_AARONIA_SDR_SUPPORT=OFF` — Leave out SDRplay and
  Aaronia radios, which need vendor libraries that are not ports.
- `-DPLUGIN_SOAPY_SDR_SUPPORT=OFF`, `-DPLUGIN_SDDC_SDR_SUPPORT=OFF`,
  `-DPLUGIN_RTAUDIO_SDR_SUPPORT=OFF` — Build no SoapySDR source, which upstream marks "not
  recommended", no SDDC (RX666, RX888) source, and no RtAudio input source. All three are
  upstream's defaults.
- `-DPLUGIN_PORTAUDIO_SINK=ON`, `-DPLUGIN_RTAUDIO_SINK=OFF`, `-DPLUGIN_AAUDIO_SINK=OFF` — Send
  audio out through [portaudio](#port-portaudio), which PipeWire answers. AAudio is Android's
  audio interface.
- `-DCMAKE_DISABLE_FIND_PACKAGE_Armadillo=ON` — Stops configure from ever looking up Armadillo,
  which `src-core` uses when it finds it. Armadillo is not a port.

## Patches

- `satdump-app-id.patch` — sets GLFW's `GLFW_WAYLAND_APP_ID` and `GLFW_X11_CLASS_NAME` hints to `satdump` before both window creations in `src-ui/main.cpp`, the first and the OpenGL 2.1 fallback. These hints give the window the name the desktop matches to a desktop entry. Unless asked, GLFW gives a window no Wayland app id and an X11 class of its title, which carries the version; the desktop entry's `StartupWMClass` names `satdump`.
- `satdump-dvb-generic.patch` — adds a second build of the DVB plugin for processors without SSE4.1. The DVB plugin compiles its decoders with `-msse4.1` and, on a CPU without SSE4.1, declines to load, so DVB-S and DVB-S2 would be missing on a baseline x86-64 machine. No flag avoids that short of dropping SSE4.1 for the `simd_sse41` plugin as well, since the one cache variable of `FindSSE41` serves both. The second build, `libdvb_support_generic`, compiles the same sources without the flag and registers the DVB modules only on a CPU the SSE4.1 build refuses.
- `satdump-ctime.patch` — includes `<ctime>` in `src-core/common/calibration.h`, which declares a function taking a `time_t`. Neither `<map>` nor `<math.h>` is required to declare that type.
- `satdump-calibration-constants.patch` — turns the macros `c1`, `c2` and `e_num` of `calibration.h` into `constexpr double` constants. `volk_common.h` of [libvolk](#port-libvolk), included after it, names its own locals `c1` and `c2`, and the macros turn those declarations into numbers. A local may shadow a constant, so the constants do not break them.

## Notes

SatDump opens its plugins with `dlopen` and no `RTLD_GLOBAL`. A plugin's symbols, the names of
its functions and data, are then not shared with the plugins loaded after it, so the two DVB
builds' symbols never bind to each other.

The radio drivers come from two places. The drivers of RTL-SDR, Airspy, HackRF, bladeRF, Airspy
HF+ and LimeSDR come from their ports. The MiriSDR and RFNM sources carry their own drivers over
[libusb](#port-libusb).

A radio source's plugin is built only when `find_library` finds its library. Otherwise it is
skipped with only a message. A switch set `ON` therefore does not by itself guarantee the
plugin; the check at the end of `build.sh` does.

Upstream's desktop entry, the file that lists the program in the application menu, names its
icon by absolute path and its window class by the title. `build.sh` scales the large `icon.png`
logo to 48, 64, 128 and 256 pixels with ImageMagick and writes an entry of its own.

`build.sh` ends by checking that both programs and a list of plugins are in the package. The
plugins are the RTL-SDR, HackRF, Airspy HF+, LimeSDR, PlutoSDR and USRP sources, the PortAudio
sink, the Meteor decoder and both DVB builds.
