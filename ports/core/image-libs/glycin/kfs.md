## About
glycin loads pictures for GTK programs. A separate process decodes each one in a sandbox without
network or files, so a malicious picture reaches nothing. [Fractal](#port-fractal) shows every
picture through it.

## Flags
- `-Dloaders=glycin-heif,glycin-image-rs,glycin-jxl,glycin-svg` — Read HEIF, AVIF, JPEG XL, SVG and
  the formats of the Rust `image` library.
- `-Dcapi_docs=false` — Build no C reference, which needs gi-docgen.
- `-Dtests=false` — The tests need a sandbox inside the build.

## Notes
Keep [bubblewrap](#port-bubblewrap) in `runtime =`. No library links it, and without it no picture
loads.

`glycin-thumbnailer` runs its loader outside the sandbox, and expects the file manager to provide
one.

Cargo finds the vendor bundle through `.cargo/config.toml`, which the bundle unpacks at the top of
the source.
