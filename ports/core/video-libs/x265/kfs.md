## About
The HEVC encoder that [ffmpeg](#port-ffmpeg) and GStreamer use, and the `x265` program. It is GPL-2.0-or-later,
which ffmpeg's `LICENSE.notice` records.

## Flags
- `-include cstdint` — The bundled json11 uses `uint8_t` without its header.
- `-frandom-seed=x265` — Makes an LTO build give the same bytes each time.
- `-DENABLE_ASSEMBLY=ON` — Stops the build when nasm is missing; otherwise the encoder is only slow.
- `-DENABLE_HDR10_PLUS=ON` — HDR10+ data. Each depth needs it compiled in.
- `-DENABLE_LIBNUMA=OFF` — Otherwise it is linked whenever it is installed.
- `-DEXPORT_C_API=OFF` — The 10-bit and 12-bit builds would clash with the 8-bit one.

## Notes
- x265 compiles one bit depth at a time. `build.sh` builds 12, 10 and 8 bits and links all three into one library,
  as upstream's `multilib.sh` does. With 8 bits alone, ffmpeg's `libx265` refuses every 10-bit format.
- The last link warns that `x265_analysis_distortion_data` breaks the one-definition rule. Expect it; the layout is
  the same at every depth.
- The installed `libx265.a` is removed, because it holds only the 8-bit encoder and refers to the other two.
