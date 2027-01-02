## About

This [GStreamer](#port-gstreamer) plug-in, `gtk4paintablesink`, lets a GTK 4 program paint video in
its own window. Fractal plays videos and shows the camera through it. The port builds it from its
own crate, because the whole gst-plugins-rs project needs over a thousand Rust libraries.

## Flags

- `--library-type=cdylib` — build the shared object only, no static archive.
- `--features waylandegl,dmabuf,gtk_v4_20,v1_28` — take frames from the graphics card without a copy
  through main memory, and use the functions of GTK 4.20 and GStreamer 1.28.

## Notes

No program links the plug-in, so a port that needs it must name it in `runtime =`.
`gst-inspect-1.0 gtk4paintablesink` shows whether GStreamer finds it.
