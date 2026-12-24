## About

vpl-gpu-rt is Intel's oneVPL GPU runtime, `libmfx-gen.so.1.2`: the [Quick Sync Video]{.idx}
implementation that a oneVPL dispatcher loads for Intel graphics from Tiger Lake on: Tiger Lake,
Rocket Lake, Alder Lake and Raptor Lake, Meteor Lake and Arrow Lake, Lunar Lake, Panther Lake, and
the Arc cards from DG1 through Alchemist to Battlemage.
It decodes, encodes and scales video on the GPU's fixed-function media engines, reached through
[libva](#port-libva) and the `iHD` driver of [intel-media-driver](#port-intel-media-driver), which
the recipe names in `runtime`: without that driver the runtime finds no device. Older Intel
graphics are served by VA-API alone.

Two dispatchers load it: [libvpl](#port-libvpl), and the copy GStreamer's `qsv` plugin in
[gst-plugins-bad](#port-gst-plugins-bad) compiles in, so the `qsvh264enc`, `qsvh265enc`,
`qsvav1enc` and the other `qsv*` elements work once this port and intel-media-driver are installed.
Neither is on the installation medium: `sudo kdos update install vpl-gpu-rt` and then
`sudo kdos update install intel-media-driver` add them.

## Flags

- `-DBUILD_TOOLS=OFF` — Build none of upstream's sample and test tools; the package is the runtime
  and its pkg-config file.
- `-DBUILD_TESTS=OFF` — Build no unit tests or mocks, which compile a bundled googletest.
- `-DMFX_ENABLE_KERNELS=ON` — With `-DBUILD_KERNELS=OFF`: compile in the prebuilt GPU kernels
  (the `isa` arrays under `_studio/mfx_lib/ext/genx`) that the scene-change analysis, the motion
  estimation of the H.264 encoder and the motion-compensated temporal filter run on the GPU.
  Rebuilding them from their C for Metal sources needs Intel's `cmc` and IGC's `GenX_IR`, which are
  not ports; with the kernels off, every one of those features is off. They are code for another
  processor, exempt from building here; see
  [What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source).
- `-DMFX_ENABLE_AENC=OFF` — Leave out the AENC encoding-tools extension, upstream's default, named.
  It links `contrib/aenc/libaenc.a`, a static library the tarball ships prebuilt for the host, which
  nothing here compiles, so it never reaches the package.
- `-DMFX_SYSTEM=Linux` — The system name the library carries in its build-information string.
  Upstream takes it from `lsb_release -i` and, where that program is missing, builds the string
  from `CMAKE_SYSTEM_VERSION`, which is the build machine's running kernel; named, the string
  depends on the tree alone.

## Notes

The library is installed as `/usr/lib/libmfx-gen.so.1.2.<n>` with its encoding-tools module under
`/usr/lib/libmfx-gen/`, and the dispatchers find it through the loader's default path, so it
needs no configuration file. `vainfo` from [libva-utils](#port-libva-utils) shows whether `iHD`
loads, which is the first thing to check when a `qsv` element reports no device.
