## About

[Impression]{.idx} writes a disk image to a USB drive or a memory card, to make a bootable drive.
It lists the removable drives it finds through [udisks2](#port-udisks2), and can also download an
image of a distribution to write.

A Windows installation ISO is not copied byte for byte, since it has no hybrid boot record (the
boot data that lets an ISO start from a USB drive as well as from a disc) and its `install.wim`
can exceed FAT32's 4 GiB file limit. Impression builds a bootable FAT32 drive instead. It reads
the ISO's UDF filesystem through libcdio's `libudf` and splits an oversized `install.wim` with
wimlib's `libwim`. Both libraries are linked from the system, which is why
[libcdio](#port-libcdio) and [wimlib](#port-wimlib) are in `depends`.

It is a GTK 4 and libadwaita application written in Rust. Its meson build runs cargo, Rust's build
tool, itself. Cargo takes the Rust libraries (crates) from the vendor bundle that is the second
`sha256 =` line (see [Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

## Flags

- `OPENSSL_NO_VENDOR=1` — Tell the `openssl-sys` crate to link the system [openssl](#port-openssl)
  and never compile a copy of its own, even where a crate asks for its `vendored` feature. The
  program needs OpenSSL because its HTTPS downloads go through `reqwest` with its `native-tls`
  feature, which is OpenSSL.
- `-Dprofile=default` — The release profile: meson passes `--release` to cargo, and the
  application id carries no `Devel` suffix. The other choice, `development`, builds cargo's debug
  profile. It is upstream's default, named.

## Notes

The vendor bundle is unpacked at the top of the source tree, beside `Cargo.toml`, not under
`build/`. Cargo finds the bundle's `.cargo/config.toml`, the file that points every crate at
`vendor/`, by searching upward from the directory it runs in, and meson runs cargo from inside
its build directory.

Meson also sets `CARGO_HOME` to `build/cargo-home` itself (`src/meson.build`). A `CARGO_HOME`
exported by the recipe would be overridden, so this recipe, unlike a plain cargo build, sets none.

The recipe has no `readelf` check that the program needs `libssl.so`, so a build that compiled
OpenSSL in would not stop.

`build.sh` renders the scalable icon to PNGs at 48, 64 and 128 pixels with `rsvg-convert` (see
[Desktop entries belong to the port](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port)
for how the session resolves an `Icon=`).

It also writes its own `io.gitlab.adhami3310.Impression.desktop` over the one meson installs. A
`.desktop` file is the desktop entry that describes a program to the menu. The replacement keeps
upstream's name, comment, `Exec`, categories and keywords, and adds `TryExec` and
`StartupWMClass`. It leaves out three of upstream's keys:

- `DBusActivatable=true`, so the launcher runs the program named in `Exec`;
- `X-GNOME-UsesNotifications`;
- the `MimeType=` list, which claims ISO, CD and raw disk images and xz files.
