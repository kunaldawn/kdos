## About
glycin loads pictures for GTK programs. It decodes each one in a separate process, a *loader*, that
runs inside a sandbox with no network and no files, so a picture made to exploit a decoder reaches
nothing of yours. The port installs:

- two C libraries, `libglycin-2` and `libglycin-gtk4-2`, which Rust programs use too;
- the loaders, under `/usr/libexec/glycin-loaders`, and the `.conf` files that say which loader
  reads which type;
- `glycin-thumbnailer`, which draws thumbnails for GNOME's file manager.

[Fractal](#port-fractal) shows every picture in a chat through it.

## Flags
- `-Dloaders=glycin-heif,glycin-image-rs,glycin-jxl,glycin-svg` — The four loaders built. They read
  HEIF and AVIF; PNG, JPEG, WebP, GIF, TIFF and the other formats of the Rust `image` library;
  JPEG XL; and SVG.
- `-Dcapi_docs=false` — Builds no HTML reference of the C interface, which would need gi-docgen.
- `-Dtests=false` — Builds no test programs. They need a sandbox inside the build.

## Notes
- **The sandbox is [bubblewrap](#port-bubblewrap)**, started for each decode, which is why it is in
  `runtime =`: no library of the package links it, and without it every picture fails to load.
- **`glycin-thumbnailer` runs its loader outside the sandbox.** It expects the file manager that starts
  it to provide one.
- **The build needs no network.** `glycin-vendor-<version>.tar.xz` is a vendor bundle holding every
  Rust library the port depends on. See [Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring). The build finds it through the
  `.cargo/config.toml` the bundle unpacks at the top of the source: Cargo looks for that file in
  each directory above the one it runs in.
