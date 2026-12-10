## About

[SDRangel]{.idx} is a program for software-defined radio: a radio in which the computer does the
tuning, filtering and decoding in software. It receives, transmits and analyses signals, and it
is written with Qt 6.

Every radio, demodulator, modulator and tool is a plugin, a separate module that the program
loads, under `/usr/lib/sdrangel/plugins`. The plugins include decoders for ADS-B, AIS, APRS, FT8,
DAB, DATV, DSD, FreeDV, M17 and many more, a satellite and star tracker, and a map.

`sdrangel` is the graphical program. `sdrangelsrv` is the same engine as a headless server, one
with no window, which you drive over its REST API, an interface that other programs call over
HTTP.

## Flags

- `CXXFLAGS="$CXXFLAGS -DFLATBUFFERS_LOCALE_INDEPENDENT=0"` — Tells FlatBuffers, a library that
  packs data into a compact binary form, to use the plain `strtoll` and `strtoull` functions. The
  headers of [libsigmf](#port-libsigmf) include
  FlatBuffers' own, and those take `_XOPEN_VERSION 700` to mean that `strtoll_l` and
  `strtoull_l` exist. musl, the C library of KDOS, has neither, so the macro is set to `0`.
- `-DCMAKE_POLICY_DEFAULT_CMP0167=NEW` — Find Boost through the `BoostConfig.cmake` file that
  [boost](#port-boost) installs, and not through CMake's own `FindBoost` module.
- `-DARCH_OPT=$_march` — Sets the processor the code is compiled for. `ARCH_OPT` is passed
  straight to the compiler's `-march` option. Upstream's default is `native`, which ties the
  binary to the processor of the build machine. `build.sh` names the architecture's baseline
  instead: `x86-64`, or `armv8-a` on aarch64.
- `-DENABLE_QT6=ON` — Build against Qt 6. Upstream's default is Qt 5.
- `-DENABLE_EXTERNAL_LIBRARIES=OFF` — Use installed libraries only. In its `ON` and `AUTO` modes
  the build clones its helper libraries from git and builds them at configure time. With the
  switch off, each optional library is found from its port: [codec2](#port-codec2) (FreeDV, M17),
  [ffmpeg](#port-ffmpeg) (DATV receive), Opus, FLAC, zlib, [hidapi](#port-hidapi) (FUNcube),
  [cm256cc](#port-cm256cc) (the remote input, output, sink and source), [dsdcc](#port-dsdcc) and
  [mbelib](#port-mbelib) (DSD), [serialdv](#port-serialdv) (AMBE), [libdab](#port-libdab) and
  [faad2](#port-faad2) (DAB), [fdk-aac](#port-fdk-aac) (DRM audio, AAC and xHE-AAC),
  [sgp4](#port-sgp4) (satellite tracker), [aptdec](#port-aptdec) (APT), [cspice](#port-cspice)
  (star tracker), [ggmorse](#port-ggmorse) (Morse decoder), [libinmarsatc](#port-libinmarsatc)
  (Inmarsat-C), [rnnoise](#port-rnnoise) (denoiser), [libsigmf](#port-libsigmf) (SigMF file input
  and sink) and [opencv](#port-opencv) (ATV and DATV transmit).
- `-DENABLE_LIBUNWIND=ON` — Stack traces in the exception handlers, through the
  [libunwind-nongnu](#port-libunwind-nongnu) port. A stack trace is the list of function calls
  that were in progress at one moment.
- `-DDEBUG_OUTPUT=OFF`, `-DENABLE_PROFILER=OFF`, `-DBUNDLE=OFF` — No debug messages, no runtime
  profiler, and no self-contained distribution bundle. All three are upstream's defaults.
- `-DBUILD_GUI=ON`, `-DBUILD_SERVER=ON`, `-DBUILD_BENCH=OFF` — Build `sdrangel` and
  `sdrangelsrv`, but not the benchmark program.
- `-DBUILD_MCP_BRIDGE=OFF`, `-DBUILD_MCP_BUNDLE=OFF` — No `sdrangel-mcp-bridge` and no Claude
  Desktop extension bundle. Both are on upstream, and the bundle installs a `.mcpb` archive and a
  `tools.json` into `/usr/bin`. The MCP server feature plugin itself is built, and a client
  reaches it over its own HTTP endpoint.
- `-DRX_SAMPLE_24BIT=ON` — Process received samples internally at 24 bits, which is upstream's
  default. The Perseus input is built only with it.
- `-DVKFFT_BACKEND=1` — Selects the CUDA backend for vkFFT, upstream's default, rather than
  Vulkan. vkFFT computes Fourier transforms on the graphics processor (GPU), and CUDA is Nvidia's
  toolkit for GPU computing. CUDAToolkit is never looked up (see below), so no GPU FFT engine is
  built.
- `-DENABLE_AIRSPY=ON` — and the other `ENABLE_<radio>=ON` switches. Each one turns on the
  support for one kind of radio. Airspy, Airspy HF+, bladeRF, HackRF, RTL-SDR, LimeSuite, PlutoSDR
  through [libiio](#port-libiio), MiriSDR (which also drives the old SDRplay radios as the
  `sdrplay` input), Perseus, USRP through [uhd](#port-uhd), SoapySDR and FUNcube each use the
  library from their port. Fobos loads [libfobos](#port-libfobos) at run time. Metis and the
  Aaronia RTSA are reached over the network.
- `-DENABLE_SDRPLAY=OFF`, `-DENABLE_XTRX=OFF` — No SDRplay API 3 input and no XTRX input, because
  their libraries are not ports.
- `-DENABLE_PACK_MIRSDRAPI=OFF` — Do not include the closed `mirsdr-api` library, which upstream
  marks for personal use only.
- `-DCSPICE_INCLUDE_DIR=/usr/include/cspice` — Says where the cspice headers are. cspice keeps
  them in `/usr/include/cspice`, which the bundled find module does not search.
- `-DAPT_FOUND=ON`, `-DAPT_INCLUDE_DIR=/usr/include/apt`, `-DAPT_LIBRARIES=/usr/lib/libapt.so` —
  Hand the APT demodulator its library from [aptdec](#port-aptdec). The demodulator is built only
  when `APT_FOUND` is set, but the `FindAptDec.cmake` module reports what it finds as
  `AptDec_FOUND`, so without the three variables the demodulator is left out and the check at the
  end of `build.sh` fails. With `APT_FOUND` set the module skips its search, so the header directory
  and the library are named too.
- `-DCM256CC_DIR=/usr` — Search that installation for cm256cc directly. Without it, the bundled
  find module first asks pkg-config, the tool that reports what libraries are installed, for a
  minimum version of `libcm256cc`. The `libcm256cc.pc` that the [cm256cc](#port-cm256cc) port
  installs states a lower version than its release, so the check fails and cm256cc counts as
  missing.
- `-DCMAKE_DISABLE_FIND_PACKAGE_CUDAToolkit=ON` — Never look for CUDA, so the CUDA vkFFT engine
  is never built.
- `-DCMAKE_DISABLE_FIND_PACKAGE_Qt6WebEngineCore=ON` — with the same for `Qt6WebEngineQuick` and
  `Qt6WebEngineWidgets`: do not use Qt WebEngine, although
  [qt6-qtwebengine](#port-qt6-qtwebengine) is a port. Qt WebEngine serves only the sky map and
  the 3D view of the map feature, and the map keeps its 2D view without it.
- `-DENABLE_CCACHE=OFF` — Stops the build from looking for ccache, a cache of compiler results,
  and setting it as its compiler launcher itself, which upstream does by default. The tree's
  ccache arrives through `CMAKE_C_COMPILER_LAUNCHER` and `CMAKE_CXX_COMPILER_LAUNCHER` in the
  build environment.

## Notes

Four plugins are missing on x86-64. The remote input, remote sink, remote source and remote
output plugins are built only when the compiler has SSE3 or NEON, two sets of processor
instructions. `ARCH_OPT`'s x86-64 baseline defines no SSE3, so those four are built on aarch64
only.

The ACARS demodulator is missing on every architecture: it needs libacars, which is not a port.

The configuration drops a radio, decoder or tool whose library it does not find, and prints only
a status message. `build.sh` therefore ends with checks, so that losing the library behind a
plugin fails the build instead of dropping the plugin in silence. It checks that `sdrangel` and
`sdrangelsrv` are executable and that these plugins are in the package:

- the RTL-SDR, Airspy HF+, LimeSDR, PlutoSDR, old SDRplay, Perseus, USRP and Fobos inputs;
- the DSD, DAB, APT and Inmarsat demodulators;
- the SigMF file sink;
- the AMBE, Morse decoder, denoiser, star tracker and LimeRFE features;
- the ATV modulator.

Upstream's desktop entry, the file that lists the program in the application menu, has no
`StartupWMClass`. That key names the app id of the program's windows. With no organisation
domain set, Qt's Wayland app id is the executable's name, `sdrangel`, and the entry that
`build.sh` writes names it.
