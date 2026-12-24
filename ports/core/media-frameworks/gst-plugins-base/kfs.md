## About

gst-plugins-base is the base plugin set of GStreamer, the media framework programs use to play,
record and convert audio and video. It is built on [gstreamer](#port-gstreamer), the core, and
has two parts:

- The libraries every other plugin set builds on: `gstreamer-audio`, `-video`, `-pbutils`, `-tag`,
  `-rtp`, `-rtsp`, `-sdp`, `-app`, `-allocators` and the OpenGL integration library
  `gstreamer-gl`.
- The elements most pipelines need. An element is one processing step, and a pipeline is a chain
  of them. This set has playbin and decodebin, audio and video conversion and scaling, Ogg, Vorbis,
  Opus and Theora, Pango text overlays, ALSA, and the OpenGL elements.

It draws through Wayland, EGL and DRM only.

## Flags

- `--libexecdir=/usr/lib` — The directory for helper programs, which every GStreamer port in the
  tree passes. Here it sets two paths. One is the `pluginscannerdir` the `.pc` files report,
  `/usr/lib/gstreamer-1.0`, where the core installs `gst-plugin-scanner`. The other is the path
  compiled into `gstreamer-pbutils` for the missing-plugin installer,
  `/usr/lib/gst-install-plugins-helper`.
- `-Dintrospection=enabled` — Installs the `GstAudio`, `GstVideo`, `GstPbutils`, `GstGL` and
  sibling GIRs, the files that describe a library's functions so that other languages can call
  them. gst-plugins-bad's GIRs include them.
- `-Ddoc=disabled`, `-Dexamples=disabled`, `-Dtests=disabled` — Builds no documentation, examples
  or tests.
- `-Dnls=disabled` — Builds and installs no translated messages. KDOS ships English only
  (see [the size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Dx11=disabled`, `-Dxshm=disabled`, `-Dxvideo=disabled`, `-Dxi=disabled` — Builds no
  `ximagesink` or `xvimagesink`, and no X11 support in the libraries or the OpenGL library. On
  `auto`, each would follow whether [libX11](#port-libX11), libXext, libXv and libXi happened to
  be in the root when this port was built. None of them is in `depends`.
- `-Dqt5=disabled` — Builds no Qt 5 QML examples. Qt 5 is built in a later phase, `43_toolkits`.
- `-Dgl=enabled` — Builds `gstreamer-gl` and the OpenGL plugin (`glimagesink`, `glupload`,
  `glcolorconvert` and the other `gl*` elements).
- `-Dgl_api=opengl,gles2` — Supports desktop OpenGL and OpenGL ES 2 and later, from
  [libglvnd](#port-libglvnd) and [mesa](#port-mesa).
- `-Dgl_platform=egl` — Uses EGL only and no GLX, so the GL library never needs X11. EGL and GLX
  are two ways of connecting OpenGL to a display; GLX is the X11 one.
- `-Dgl_winsys=wayland,egl,surfaceless,gbm` — Lists the window systems the GL library can open a
  context on: a Wayland surface, a bare EGL display, a surfaceless context for offscreen work, and
  GBM on a DRM device with no compositor.
- `-Dgl-jpeg=enabled`, `-Dgl-png=enabled`, `-Dgl-graphene=enabled` — Builds the GL elements that
  need a library: `gldifferencematte` (libpng), `gloverlay` (libpng and libjpeg), and
  `gltransformation` and `glvideoflip` ([graphene](#port-graphene)).
- `-Ddrm=enabled` — Builds against [libdrm](#port-libdrm), the library for the kernel's graphics
  interface. That gives the DRM dumb-buffer allocator in `gstreamer-allocators`, and the DRM
  format modifiers the GL library uses to import and export DMA-bufs through EGL.
- `-Dalsa=enabled`, `-Dogg=enabled`, `-Dvorbis=enabled`, `-Dopus=enabled`, `-Dtheora=enabled`,
  `-Dpango=enabled` — Builds ALSA input and output; Ogg demuxing and muxing (taking a file's
  streams apart and putting them together); Vorbis, Opus and Theora; and the Pango text overlays.
  `enabled` makes each library a requirement rather than a probe, so a missing one stops the
  setup.
- `-Diso-codes=enabled` — Takes the language names in `gstreamer-tag` from
  [iso-codes](#port-iso-codes).
- `-Dorc=enabled` — Builds the SIMD inner loops with ORC, through [orc](#port-orc). SIMD
  instructions let the processor work on several values at once.
- `-Dorc-compiler=disabled` — Uses the pre-generated C that the tarball carries for each ORC file,
  instead of regenerating it with `orcc`.
- `-Dcdparanoia=enabled` — Builds the `cdparanoia` plugin, whose one element, `cdparanoiasrc`,
  reads the tracks of an audio CD with [cdparanoia](#port-cdparanoia)'s verified reads. That port
  ships no pkg-config file, so the setup finds `libcdda_paranoia` and `libcdda_interface` by name
  and their headers directly in `/usr/include`. `enabled` stops the setup if either library is
  missing.
- `-Dtremor=disabled`, `-Dlibvisual=disabled` — Builds no Tremor (the integer Vorbis decoder) or
  libvisual (visualisations) plugin. Neither is a port.
