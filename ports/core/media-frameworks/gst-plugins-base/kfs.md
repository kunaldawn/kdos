## About

These are the basic GStreamer plugins and the libraries that every other set builds on, on top of
[gstreamer](#port-gstreamer): playbin, conversion, Ogg, Vorbis, Opus, Theora, text overlays, ALSA
and OpenGL.

## Flags

- `-Dx11=disabled`, `-Dxshm=disabled`, `-Dxvideo=disabled`, `-Dxi=disabled` — no X11 video output.
- `-Dqt5=disabled` — only examples need it, and Qt 5 is built later.
- `-Dgl_platform=egl`, `-Dgl_winsys=wayland,egl,surfaceless,gbm` — OpenGL through EGL without GLX,
  so that the library never needs X11.
- `-Dgl_api=opengl,gles2` — desktop OpenGL and OpenGL ES.
- `-Dorc-compiler=disabled` — use the generated C files in the source.
- `-Dtremor=disabled`, `-Dlibvisual=disabled` — not ports.

## Notes

- All GStreamer ports must pass the same `--libexecdir=/usr/lib`. The `.pc` files report it as the
  place of `gst-plugin-scanner`.
- [gst-plugins-bad](#port-gst-plugins-bad)'s introspection data includes this port's, so keep
  `-Dintrospection=enabled`.
- [cdparanoia](#port-cdparanoia) has no pkg-config file. The setup looks for its two libraries by
  name and for its headers in `/usr/include` itself.
