## About

libfprint is the [fingerprint reader]{.idx} driver library of the fprint project. It talks to the
USB and SPI sensors it knows, captures and matches prints, and gives one API over all of them.

It does nothing by itself in KDOS. `fprintd`, the daemon that stores enrolled prints, links it.
`pam_fprintd` from that port is what `sudo`'s PAM stack consults before the password.

## Flags

- `-Dudev_rules=enabled`, `-Dudev_rules_dir=/usr/lib/udev/rules.d` — Install
  `70-libfprint-2.rules`, a rules file for udev, the service that sets up devices as they appear.
  The file binds the SPI sensors in the driver set, matched by their ACPI ids, to the kernel's
  `spidev` driver so the library can open them. The second flag names the file's directory, so
  it is not read from the `udevdir` variable of `udev.pc`. `enabled` installs the file whatever
  the driver set. At `auto` it is installed only when a driver in the set needs udev, which the
  default set's `elanspi` does.
- `-Dudev_hwdb=enabled`, `-Dudev_hwdb_dir=/usr/lib/udev/hwdb.d` — Install the hwdb (udev's
  hardware database) file that marks supported readers for USB autosuspend. Without it a reader
  is not autosuspended and holds the USB bus awake, so a laptop does not reach its deeper idle
  states. Upstream's own description says the entries are "included in systemd v248 and later",
  and on `auto` meson leaves the file out whenever `udev.pc` reports a version of 248 or more.
  systemd is the one place this system will never get them from, so the option is `enabled`,
  not left to a version comparison.
- `-Dintrospection=false` — Builds no GObject Introspection data. With it off, the driver tests
  are skipped, which is what the patch below concerns.
- `-Dgtk-examples=false`, `-Ddoc=false`, `-Dinstalled-tests=false` — Build no GTK example
  programs, no API reference and no installed tests.

## Patches

- `meson-foreach-dict.patch` — With introspection off, `tests/meson.build` walks the `drivers_tests` dictionary with one loop variable, and meson rejects that at setup with "Foreach expects exactly 2 variables". The patch gives the loop two variables, as the introspection branch of the same file already does.

## Notes

- **The driver set is upstream's default.** `-Ddrivers` is not given. Narrowing the set is a bet
  on which sensor a machine turns out to have. Losing the bet is silent: the reader is not
  detected, which looks like broken hardware.
- **The hwdb is text until the image step compiles it.** eudev, the udev that KDOS uses, reads
  only the compiled trie, `/etc/udev/hwdb.bin`. kpkg's hwdb trigger and the image build rebuild
  that file from every `hwdb.d`; see
  [Shared indexes](../../../../docs/kdos/05-developer/writing-ports.md#shared-indexes).
