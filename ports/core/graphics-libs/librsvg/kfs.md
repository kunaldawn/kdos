## About

librsvg renders SVG images. Its gdk-pixbuf loader lets every GTK program open one, and ffmpeg and
imv use the library. `rsvg-convert` turns an SVG into PNG, PDF or PS. It is written in Rust, with a
C API.

## Flags

- `-Dtriplet=x86_64-unknown-linux-musl` — name the musl target to cargo.
- `-Dvala=enabled` — the Vala binding, without which ports such as gnome-mines do not build.
- `-Ddocs=enabled` — the manual page, built with [python3-docutils](#port-python3-docutils); meson
  skips the API reference, because gi-docgen is not a port.
- `-Dpixbuf-loader=enabled` — the SVG loader for gdk-pixbuf; off by default.
- `-Davif=enabled` — decode AVIF images inside an SVG, through [dav1d](#port-dav1d).

## Notes

- Unpack the vendor bundle at the top of the source tree. cargo finds its `.cargo/config.toml` by
  walking up from where meson runs it.
- The install cannot write gdk-pixbuf's `loaders.cache` into a package. kpkg's trigger writes it
  when the package is installed; see
  [Shared indexes](../../../../docs/kdos/05-developer/writing-ports.md#shared-indexes).
