## About

FFmpeg records, converts and streams audio and video. The port installs two things:

- the `ffmpeg` and `ffprobe` programs, which you run in a terminal;
- the `libav*` libraries (codecs, formats, filters, devices, scaling and resampling), which other
  programs use. mpv, GStreamer's `gst-libav`, PipeWire, OBS Studio, Blender and most other media
  programs here are built on them.

A codec is a method for compressing audio or video and decoding it again. KDOS builds FFmpeg with
the full codec set: H.264, HEVC, VP8/VP9 and AV1 encode and decode, JPEG XL, MP3, Opus, Vorbis,
FLAC and LC3. With them come subtitle burn-in, HDR tone mapping, high-quality resampling,
time-stretch, OCR, QR codes, the OpenCL filters, DVD and Blu-ray input, and hardware acceleration
through VA-API and Vulkan. What a user gets from it is in
[Media, colour and time](../../../../docs/kdos/02-user-guide/administration.md#media-colour-and-time).

The binary and libraries are GPL-3.0-or-later. `LICENSE.notice`, beside the recipe, is the record
of that choice and of every component's licence. It is the notice to read if you redistribute
the package.

## Flags

- `-frandom-seed=ffmpeg` — With LTO, fixes the name GCC gives each object's `.gnu.lto_*` sections,
  which is otherwise random on every build, so two builds would differ. LTO is link-time
  optimisation: the compiler optimises the whole program when it links, not one file at a time.
  FFmpeg is one of the hot libraries the tree builds that way, and every one of them carries the
  seed (see [Every port](../../../../docs/kdos/05-developer/writing-ports.md#every-port)).
- `--enable-lto=auto` — Turns on link-time optimisation, through FFmpeg's own switch.
- `--disable-debug` — Compiles without `-g`, the compiler flag that adds debugging information.
  DWARF is the format of that information, and no port ships it.
- `--disable-stripping` — Installs the programs and libraries as linked, without running `strip`
  on them. `strip` removes symbols, the names a debugger shows, from a binary. A package carries
  what the port's flags compiled, and kpkg strips only the symbol table of the largest objects (see
  [What kpkg does around build.sh](../../../../docs/kdos/05-developer/writing-ports.md#what-kpkg-does-around-buildsh)).
- `--enable-shared`, `--enable-pic`, `--enable-pthreads` — Builds shared `libav*` libraries, as
  position-independent code (code that runs wherever it is loaded in memory), with POSIX threads.
- `--enable-gpl`, `--enable-version3` — Admits the components under the GPL licence: x264, x265,
  rubberband, vid.stab and the DVD pair require `--enable-gpl`. With `--enable-version3`,
  configure licenses the result as GPL version 3 or later. Leaving out the GPL components is the
  only way back to LGPL, and it costs H.264 and HEVC encoding.
- `--enable-gnutls` — Adds TLS, the encryption under the network protocols `https`, `tls` and
  `rtmps`, through [gnutls](#port-gnutls).
- `--enable-libx264`, `--enable-libx265`, `--enable-libvpx`, `--enable-libsvtav1`,
  `--enable-libdav1d`, `--enable-libopus`, `--enable-libvorbis`, `--enable-libmp3lame`,
  `--enable-liblc3`, `--enable-libjxl` — Links the external codecs: H.264 and HEVC encoding,
  VP8/VP9, AV1 encoding through SVT-AV1 and decoding through dav1d, Opus, Vorbis, MP3 encoding, LC3
  and JPEG XL. libaom and libopenjpeg are not enabled. libaom would be a second AV1 encoder beside
  SVT-AV1, and libopenjpeg a second JPEG 2000 encoder beside FFmpeg's native one.
- `--enable-libfreetype`, `--enable-libfontconfig`, `--enable-libharfbuzz`, `--enable-libfribidi`,
  `--enable-libass` — Adds text. The `drawtext` filter gets font lookup, shaping and bidirectional
  layout, and libass gives subtitle burn-in, which draws the subtitles into the picture.
- `--enable-libwebp`, `--enable-libxml2`, `--enable-bzlib`, `--enable-zlib`, `--enable-lzma`,
  `--enable-iconv` — Adds WebP; the XML the DASH and IMF demuxers read; bzip2, zlib and LZMA
  decompression inside containers and image formats; and character-set conversion of subtitles.
- `--enable-libplacebo`, `--enable-lcms2`, `--enable-libzimg` — Adds GPU rendering and tone
  mapping through `libplacebo`, ICC colour management, and the `zscale` filter.
- `--enable-librubberband`, `--enable-libsoxr` — Adds time-stretch and pitch-shift (`rubberband`),
  and high-quality resampling.
- `--enable-libtesseract`, `--enable-libqrencode`, `--enable-librsvg`, `--enable-libvidstab` —
  Adds the `ocr` filter; the `qrencode` filter and `qrencodesrc` source; SVG decoding; and the
  two-pass `vidstabdetect` and `vidstabtransform` stabiliser.
- `--enable-libbluray`, `--enable-libdvdnav`, `--enable-libdvdread` — Adds the `bluray:` protocol,
  and the `dvdvideo` demuxer, so `ffmpeg -f dvdvideo -i /dev/sr0` rips a title with its chapters.
- `--enable-libdrm`, `--enable-vaapi`, `--enable-v4l2-m2m` — Adds DRM frame sharing and `kmsgrab`,
  VA-API hardware decode and encode, and the kernel's V4L2 memory-to-memory codecs.
- `--enable-vulkan` — Adds the Vulkan hardware context, filters, encoders and decoders.
- `--glslc=glslang` — Names the SPIR-V compiler the Vulkan filters, encoders and hwaccels are
  compiled with, from [glslang](#port-glslang). When configure's probe for it fails, it only
  disables them and carries on. So after configure, `build.sh` checks `config_components.h` for
  the Vulkan FFV1 encoder and stops when it is missing.
- `--enable-opencl` — Adds the `*_opencl` filters (`tonemap`, `nlmeans`, `unsharp`, `overlay` and
  the rest), against [ocl-icd](#port-ocl-icd)'s loader. They run on Mesa's rusticl, which offers
  a device only for the drivers `RUSTICL_ENABLE` names. That variable is set in
  `/etc/profile.d/50-opencl.sh`; where it names no driver, `-init_hw_device opencl` fails with no
  device.
- `--enable-alsa` — Adds the ALSA capture and playback devices.
- `--enable-manpages`, `--disable-htmlpages`, `--disable-txtpages` — Installs the manual pages
  only.
- `--disable-sdl2` — Builds no SDL output device and, with it, no `ffplay`. sdl2-compat reaches
  back to FFmpeg through sdl3 and pipewire, so depending on it would be a dependency cycle: a
  loop of ports in which each needs the next built first.
- `--disable-vdpau`, `--disable-sndio`, `--disable-ffnvcodec`, `--disable-cuda-llvm`,
  `--disable-amf` — Turns off VDPAU, sndio, NVIDIA's NVENC/NVDEC and CUDA, and AMD's AMF, which
  have no port. Each is autodetected, and VDPAU's probe links libX11.
- `--disable-libxcb`, `--disable-xlib` — Builds neither the `x11grab` capture device nor the Xlib
  output device. Both are autodetected, and libxcb (installed in an earlier phase) and libX11
  (built in this one) are ports. Each is named off so that the result does not follow build order.

## Notes

FFmpeg's configure autodetects many libraries: it turns a feature on when it finds the library
installed. Every such library is named on or off here, so what ships does not depend on which
ports happen to be installed first.

FFmpeg's `--enable-libjack` is off unless named, and it stays off. pipewire links FFmpeg, so
FFmpeg cannot have PipeWire's JACK, and its `jack` capture device is not built (see
[JACK programs on the host](../../../../docs/kdos/03-architecture/session.md#jack-programs-on-the-host)).

Everything that links FFmpeg, among them pipewire and gst-libav, takes on its GPL with it.
