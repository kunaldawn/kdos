## About

Intel's [Quick Sync Video]{.idx} runtime, for graphics from Tiger Lake on. GStreamer's `qsv` elements load
it. It finds no device without [intel-media-driver](#port-intel-media-driver); when an element reports
none, run `vainfo` first.

## Flags

- `-DMFX_ENABLE_KERNELS=ON`, `-DBUILD_KERNELS=OFF` — uses Intel's prebuilt kernels for the card; the compiler for them is not a port.
- `-DMFX_ENABLE_AENC=OFF` — it would link a prebuilt library for the host.
- `-DMFX_SYSTEM=Linux` — otherwise the library records the kernel of the build machine.
