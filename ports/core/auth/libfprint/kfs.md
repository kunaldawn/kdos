## About

The [fingerprint reader]{.idx} drivers. [fprintd](#port-fprintd) uses them, and through it `sudo`
accepts a finger.

## Flags

- `-Dudev_rules=enabled` — At `auto`, the rules are installed only when a chosen driver needs them.
- `-Dudev_hwdb=enabled` — At `auto`, the file is left out when `udev.pc` reports 248 or more,
  because systemd would have it. Without it a reader is never suspended.
- `-Dudev_rules_dir=/usr/lib/udev/rules.d`, `-Dudev_hwdb_dir=/usr/lib/udev/hwdb.d` — Name the
  directories, not taken from `udev.pc`.

## Patches

- `meson-foreach-dict.patch` — Walks the `drivers_tests` dictionary with two loop variables; with introspection off, setup stops with "Foreach expects exactly 2 variables".

## Notes

Do not narrow `-Ddrivers`. A reader left out is not detected, which looks like broken hardware.
