## About

Resources is a GNOME system monitor written in Rust on GTK 4 and [libadwaita](#port-libadwaita).
It graphs CPU, memory, GPU, NPU, disks, network and battery, and lists and manages applications
and processes. The desktop's own monitor is [Plasma System Monitor](#port-plasma-systemmonitor);
Resources is the GTK one beside it. Its Rust crates, the libraries it depends on, come from a
vendor bundle, and meson drives the cargo build.

## Flags

- `-Dprofile=default` — Selects the release profile. Upstream's default, `development`, builds
  cargo in debug mode and gives the program the application id `net.nokyan.Resources.Devel`.
  `default` passes `--release` to cargo and keeps the plain id `net.nokyan.Resources`, which the
  desktop entry and its `StartupWMClass` name.

## Patches

- `fix_amd_npu_libc_type.patch` — Changes the return type of the `ioc()` and `iowr()` helpers in `src/utils/npu/amd.rs`, the AMD NPU query, from `libc::c_ulong` to `i32`. These helpers build ioctl request numbers, the codes a program passes to a device driver through `ioctl()`. The Rust `libc` crate declares musl's `ioctl()` with an `int` request, where glibc's takes an `unsigned long`, so the code does not compile on musl without the patch.

## Notes

The vendor bundle, `resources-vendor-<version>.tar.xz`, is an archive of the crates that
`ports/fetch` makes with `cargo vendor` (`vendoring = rust`, see
[vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)). It is checked against
its `sha256 =` line like any source.

The bundle has to cover two lock files, the lists of exact crate versions cargo works from. meson
builds the program with one `cargo build` of the top manifest. The `process_data` crate in
`lib/process_data`, which the program depends on by path, has a lock file of its own, read by the
`cargo test` target meson declares for it. `vendorsync` names that crate's `Cargo.toml`, so
`cargo vendor --sync` puts the crates of both lock files into the one bundle.

meson runs cargo with `CARGO_HOME` set inside the build tree, so cargo never reads a
`config.toml` from a cargo home. It finds the bundle's `.cargo/config.toml` instead by its upward
search from the build directory, which is why `build.sh` unpacks the bundle at the top of the
source tree. meson's `cargo build` passes neither `--offline` nor `--frozen`, so `build.sh` exports
`CARGO_NET_OFFLINE=true` to keep cargo off the network (see
[where the bundle goes](../../../../docs/kdos/05-developer/writing-ports.md#where-the-bundle-goes)).

Two actions run through `pkexec`, which [polkit](#port-polkit) answers: ending another user's
process, and reading memory-module details through `dmidecode`. polkit and dmidecode are both in
`depends`.

Upstream installs its icon as SVG only, so the recipe rasterises it to PNGs at 48, 64 and 128
pixels. meson installs upstream's `net.nokyan.Resources.desktop`, and the recipe writes over it
with an entry named `Resources (GNOME)`, which tells it apart from Plasma System Monitor in the
launcher.
