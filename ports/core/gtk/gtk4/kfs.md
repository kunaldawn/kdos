## About
GTK 4 is the toolkit under [libadwaita](#port-libadwaita) and the newer GNOME applications. It installs
beside [gtk3](#port-gtk3). Only applications use it; the desktop
[is Qt](../../../../docs/kdos/01-philosophy/principles.md#applications-bring-their-own-toolkit).

## Flags
- `-Db_ndebug=if-release` — Drops the `assert()` calls in the bitmaps that every list view walks.
- `-Dprint-cups=enabled` — Stops without [cups](#port-cups); `auto` would drop it.
- `-Dbuild-demos=false`, `-Dbuild-testsuite=false` — Both are on by default.

## Notes
- **Vulkan needs `glslc`** from [shaderc](#port-shaderc), which compiles the shaders during the build.
- **Video needs `gstreamer-play-1.0`** from [gst-plugins-bad](#port-gst-plugins-bad).
