## About

FreeDV is digital voice for HF amateur radio, the shortwave bands, over a sound card. It encodes
speech into the RADE, 700D, 700E and 1600 modes, keys the transmitter through
[hamlib](#port-hamlib), and decodes the received signal back to speech. The graphical interface
is built on [wxwidgets](#port-wxwidgets) with GTK 3.

The modem and codec code is a separate project, freedv-backend, and this port builds it too.
freedv-backend in turn builds three more things: RADE (the machine-learning voice mode), its own
Opus with the FARGAN vocoder, and RNNoise for noise suppression.

## Flags

- `-DFETCHCONTENT_FULLY_DISCONNECTED=ON` — Never let CMake's FetchContent, the module that
  downloads a dependency during the configure, go to the network.
  `-DFETCHCONTENT_SOURCE_DIR_FREEDV_BACKEND` points freedv-backend, which the configure always
  pulls in through FetchContent, at its unpacked later source (a `source` line after the first
  in the recipe). The other FetchContent dependencies (PortAudio, wxWidgets, libsamplerate,
  LibreSSL) are fallbacks, which the switches below and the libraries in `depends` keep from
  being declared at all.
- `-DRADE_C_URL="$_rade_src"` — One of the variables `backend-local-sources.patch` adds; the
  others are `-DOPUS_URL` and `-DRNNOISE_URL`. With them, the RADE, Opus and RNNoise
  ExternalProjects (sub-builds that CMake runs for another project's source) build from the
  unpacked later sources named here instead of cloning a branch head or downloading an archive.
- `-DUSE_NATIVE_AUDIO=TRUE` — Use FreeDV's own PulseAudio engine instead of PortAudio. PipeWire
  answers it through its PulseAudio server (see [Audio](../../../../docs/kdos/03-architecture/session.md#audio)).
  It is upstream's default.
- `-DUSE_STATIC_DEPS=FALSE` — Link the system libraries instead of downloading and building
  static ones. With `-DUSE_STATIC_LIBRESSL=FALSE` and `-DDISABLE_TLS_SUPPORT=FALSE`, the TLS
  connection to FreeDV Reporter uses the [openssl](#port-openssl) port instead of a static
  LibreSSL. With [libsamplerate](#port-libsamplerate) and [libebur128](#port-libebur128) in
  `depends`, the backend builds none of its static fallbacks.
- `-DBOOTSTRAP_WXWIDGETS=FALSE` — Use the [wxwidgets](#port-wxwidgets) port instead of
  downloading and building a static wxWidgets.
- `-DUNITTEST=OFF` — Build no unit test programs. `-DBUILD_BACKEND_UNITTESTS=OFF` does the same
  for the backend.
- `X86_AVX2_CFLAGS="-mavx -mfma -mavx2 -Wno-error=incompatible-pointer-types"` — Opus's configure
  compiles its AVX2 sources, the ones written for that set of processor instructions, with the
  flags in this variable. The value is Opus's default with
  `-Wno-error=incompatible-pointer-types` added, which turns that diagnostic, an error by default
  in GCC, into a warning in those files.
- `CXXFLAGS="$CXXFLAGS -Wno-error=array-bounds"` — FreeDV compiles its own sources with `-Werror`,
  which makes every warning an error. GCC 16 inlines `wxBufferedDC`'s destructor, from
  [wxwidgets](#port-wxwidgets)'s `wx/dcbuffer.h`, into the plot code that frees a `wxMemoryDC`
  through a `std::unique_ptr`, and then warns that the destructor reads past the `wxMemoryDC` it
  can see. The plot never holds a `wxBufferedDC` there, so the warning is false; the flag keeps it
  a warning.
- `LDFLAGS="$LDFLAGS -Wl,--strip-debug"` — Have the linker drop debug sections from everything
  it links.

## Patches

- `rade-opus-no-model-download.patch` — In RADE, configure its Opus with `autoreconf -isf` instead of `autogen.sh`. `autogen.sh` downloads the model weights from media.xiph.org, and the port supplies them itself.

## Notes

Nothing is fetched at build time. Every tree that upstream would download is a later source in
the recipe. The two model weight archives (`opus_data-*`, `rnnoise_data-*`) unpack into
`$SRC_ROOT`. Before the configure, `build.sh` copies `dnn/` from there into the Opus tree and
`src/rnnoise_data*` into the RNNoise tree. Each commit and weight hash is a helper in the
recipe.

The generator, the build tool CMake writes files for, is CMake's default, Unix Makefiles, and
never Ninja. The Opus and RNNoise ExternalProjects build with a literal `$(MAKE)`, which Ninja
cannot run.

RADE is a shared library that the backend builds, and upstream installs it only in its macOS
bundle. `freedv` links it by soname, the library name recorded in the program, so it must be
present when the program starts. `build.sh` therefore copies `librade.so*` from the build tree
into `/usr/lib`. The `test` lines at the end fail the build if the library, the program or the
icon is missing.

The desktop entry replaces upstream's so that it carries `StartupWMClass=freedv`, the key the
desktop uses to match a window to its entry. wxGTK names the GTK program after the command, so
that is the Wayland app id.
