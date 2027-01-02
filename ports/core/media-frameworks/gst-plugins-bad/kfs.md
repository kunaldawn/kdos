## About

These are the GStreamer plugins that upstream considers less mature, and libraries that others build
on: `gstreamer-play`, VA-API, Vulkan, Wayland and WebRTC. [gtk4](#port-gtk4) plays video through it,
and WebKitGTK, Qt Multimedia, Dino and Strawberry need it.

## Flags

- `-Dgpl=enabled` — allow the plugins with GPL libraries; without it `x265`, `faad` and `resindvd`
  stop configure.
- `-Dx11=disabled`, `-Dgtk3=disabled` — no X11 in the VNC source, and no GTK 3 Wayland sink.
- `-Dorc-compiler=disabled` — use the generated C files in the source.
- `-Dsctp-internal-usrsctp=enabled` — usrsctp is not a port.
- `-Dvulkan-windowing=wayland` — no X11 window system for Vulkan.
- `-Dhls-crypto=openssl` — otherwise the library found first is used.
- `-Daom=disabled` — svt-av1 is the AV1 encoder.
- `-Dbluez=disabled`, and the Bluetooth codecs after it — Bluetooth audio is
  [pipewire](#port-pipewire)'s.
- `-Dlibde265=disabled` — [gst-libav](#port-gst-libav) decodes HEVC.
- `-Davtp=disabled`, and the rest to `-Daja=disabled` — plugins whose library KDOS does not use
  here.

## Notes

- Name every plugin that links an outside library. On `auto` it follows what is installed, and a
  missing library gives a smaller package without an error.
- `nvcodec`, `qsv` and `hip` stay on `auto` on purpose: they link nothing and load the vendor's
  runtime when they run. Intel's is [vpl-gpu-rt](#port-vpl-gpu-rt).
- The introspection data includes that of [gstreamer](#port-gstreamer) and
  [gst-plugins-base](#port-gst-plugins-base), so both must be built with it.
