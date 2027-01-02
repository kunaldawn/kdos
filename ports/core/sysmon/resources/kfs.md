## About

Resources is a system monitor for GTK 4, beside [Plasma System Monitor](#port-plasma-systemmonitor).
Its entry is named `Resources (GNOME)` to tell the two apart.

## Flags

- `-Dprofile=default` — Upstream's default is a debug build with another application id.

## Patches

- `fix_amd_npu_libc_type.patch` — Gives the AMD NPU code `i32` ioctl numbers, which musl's `ioctl()` takes.

## Notes

- **The vendor bundle covers two lock files.** `lib/process_data` has its own, so keep `vendorsync`.
- **Unpack the bundle at the top of the source.** meson sets its own `CARGO_HOME`, and cargo finds
  `.cargo/config.toml` only by searching upward from the build directory.
- **`CARGO_NET_OFFLINE=true`** is needed, because meson does not pass `--offline`.
- **At run time** it calls `pkexec` and `dmidecode`, so [polkit](#port-polkit) and
  [dmidecode](#port-dmidecode) are in `depends`.
