## About
This is one plug-in for [GStreamer](#port-gstreamer): `gtk4paintablesink`, which hands decoded
video to a GTK 4 program as something the program can paint in its own window. Fractal plays
videos and shows the camera through it.

The plug-in is part of the gst-plugins-rs project, which holds dozens of plug-ins written in Rust.
The port builds this one from the archive the project publishes for it on crates.io, because the
whole project needs more than a thousand Rust libraries, some of them only as Git checkouts, and
no program in the tree uses another of its plug-ins.

## Flags
- `--library-type=cdylib` — Builds the shared object GStreamer loads and no static archive.
- `--features waylandegl,dmabuf,gtk_v4_20,v1_28` — Takes frames as OpenGL textures over Wayland and
  as `dmabuf` buffers a graphics card already holds, so a decoded frame is not copied through main
  memory. The other two name the versions of GTK and GStreamer whose functions the plug-in may
  call. Without a feature for the display, the plug-in accepts only frames in main memory.

## Notes
- **It is loaded by name at run time.** No program links it, so a program that needs it lists it
  in `runtime =`. `gst-inspect-1.0 gtk4paintablesink` shows whether GStreamer finds it.
- **The build needs no network.** `gst-plugin-gtk4-vendor-<version>.tar.xz` is a vendor bundle
  holding every Rust library the plug-in depends on. See [Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).
