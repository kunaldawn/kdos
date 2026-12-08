## About

[HPLIP]{.idx} is HP's printing and scanning software for Linux. You need it for an HP printer or
scanner that needs HP's own driver.

This port ships only the parts that print and scan:

- the `hpcups` CUPS filter. CUPS is the printing system, and a filter is the program that turns a
  print job into the data one kind of printer understands;
- the `hp` CUPS backend for USB and network printers. A backend is the program that carries the
  finished job to the device;
- the printer descriptions, both as a CUPS driver file and as PPDs. A PPD is a file that tells
  CUPS what one printer model can do;
- the `hpaio` SANE backend. SANE is the scanner access layer, and its backends are the drivers
  for each family of scanners.

The Qt toolbox, fax support and the `hp-*` Python tools are either not built or removed after the
install. One of those tools is `hp-plugin`, which downloads HP's closed plugin, and the system
does not carry it.

## Flags

- `save_CFLAGS="$CFLAGS"` — set in configure's environment, to keep the tree's compiler flags.
  `configure.in` replaces `CFLAGS` with Python's include flags for its `Python.h` check and then
  restores it from `$save_CFLAGS`, a variable it never sets. Without this the tree's `CFLAGS`
  would be emptied for the whole build.
- `GNUMAKEFLAGS="CFLAGS=-std=c++11"` — set in configure's environment, for a helper that
  configure builds. Configure runs `createPPD.sh`, which builds the C++ program `Dat2drv` with
  `make -f Makefile_dat2drv`, and that makefile passes `CFLAGS` to `g++`. `GNUMAKEFLAGS` is a
  variable GNU make reads extra arguments from, so this gives that `make` a `CFLAGS` that names a
  C++ standard, where the tree's `CFLAGS` name a C one. `MAKEFLAGS` cannot carry it, because
  every Autoconf `configure` empties `MAKEFLAGS` first. See
  [C flags handed to the C++ compiler](../../../../docs/kdos/05-developer/build-troubleshooting.md#c-flags-handed-to-the-c-compiler).
- `--disable-doc-build` — Build no HTML documentation.
- `--disable-gui-build`, `--disable-qt3`, `--disable-qt4`, `--disable-qt5` — Build no HP Device
  Manager and no other Qt tools.
- `--disable-fax-build` — Build no fax support.
- `--disable-imageProcessor-build` — Keep `libImageProcessor` out of the build. It is a prebuilt
  closed object in the tarball, and with the switch on, `hpcups` links it.
- `--enable-network-build` — Build the network half of `hpmud`, the `hp:/net` backend and network
  scanning through `hpaio`. It links [net-snmp](#port-net-snmp) for device status and
  [avahi](#port-avahi)'s client library for mDNS discovery, which is how devices announce
  themselves on the local network. Configure stops without either.
- `--enable-scan-build`, `--enable-dbus-build`, `--enable-hpcups-install` — Build the `hpaio`
  SANE backend, D-Bus support, and the `hpcups` filter. All three are upstream's defaults.
- `--disable-class-driver` — Build the full HPLIP driver set rather than the class driver alone.
  This is upstream's default.
- `--enable-cups-drv-install`, `--enable-cups-ppd-install` — Install the printer descriptions in
  both forms: the dynamic `.drv` description that CUPS generates PPDs from, and the static,
  gzipped PPDs.

## Patches

- `fix-memmove.patch` — uses `memmove` instead of `memcpy` where `io/hpmud/musb.c` strips the two length bytes from a device id. The source and destination of that copy overlap, which `memcpy` does not allow.
- `disable_upgrade.patch` — makes `upgrade.py` print an error and exit before it does anything. Its message names `apk`, the package manager of the distribution the patch comes from; on KDOS the package is updated through `kpkg`.
- `no-empty-glob.patch` — makes `createPPD.sh` skip a glob (a file name pattern) that matched nothing, instead of running `gzip` on the literal pattern.
- `types-musl.patch` — defines `__S64_TYPE` and `__U64_TYPE` from the word size when the C library is not glibc, and drops OrbliteScan's `SInt64`, `UInt64`, `int64_t` and `uint64_t` typedefs in `LinuxCommon.h`. Those macros are glibc's internal names, and musl, the C library KDOS uses, does not provide them.
- `add-cast.patch` — adds the `(void **)` cast that the `bb_orblite_open` call in `orblite.c` needs to match its declaration.
- `add-const-to-cast.patch` — writes the `const SANE_Device ***` cast for `orblite_get_devices` in `hpaio.c`, and `const SANE_Char* const*` in place of `SANE_Char**` in the casts of the Orblite option tables, to match the types those members are declared with.
- `add-missing-prototypes.patch` — declares `_releaseCupsInstance`, `addCupsPrinter`, `delCupsPrinter`, `setDefaultCupsPrinter` and `controlCupsPrinter` in `protocol/hp_ipp.h`.
- `add-missing-type-to-variable-decl.patch` — writes `static int column` in `prnt/hpps/pserror.c`, which declared it with no type.
- `dont-return-value-from-void-func.patch` — rewrites `sane_hpaio_cancel`, a `void` function, as an `if`/`else if` chain that calls each backend's cancel function instead of returning its result.
- `fix-func-decl-missing-arg.patch` — gives `bb_is_paper_in_adf` its `struct ledm_session *` parameter in `scan/sane/ledmi.h`, where it was declared with an empty parameter list.
- `use-correct-macro.patch` — uses `DBG` instead of the undefined `_DBG` in `orblite.c`.
- `hplip-no-urlopener.patch` — the opener classes in `base/device.py` derive from `urllib.request.URLopener`; the patch makes them plain classes and calls their `open_hp` method directly. The standard library of the tree's Python has no `URLopener`, so without the patch the module fails at import.

The header, prototype, type, cast, macro and `void`-return patches correct C that GCC rejects as
an error by default.

## Notes

After the install, `build.sh` removes the parts KDOS does not ship:

- `/usr/bin` (the `hp-*` tools) and their manual pages;
- the udev rules, and the HAL and systemd files;
- the desktop entries and the XDG autostart entry;
- the `pstotiff` filter;
- the documentation.

It also removes `/etc/sane.d`. The `dll.conf` in that directory lists the SANE backends to load,
and it belongs to [sane-backends](#port-sane-backends), so this port must not install its own
copy. Instead it enables `hpaio` through a file of its own, `/etc/sane.d/dll.d/hpaio`.

The tarball carries prebuilt closed objects: `libImageProcessor` and the `hbpl1-*` and `lj-*`
printer plugins. None of them may reach the package, so `build.sh` fails the build if a file by
any of those names is in `$PKG`, the directory the package is assembled in. It also checks that
`HPLIP.conf`, the quirks file for [ipp-usb](#port-ipp-usb), is there.

`make install` runs with `-j1`, which means one job at a time. That overrides the tree's parallel
`MAKEFLAGS` for that one step; see
[A parallel install race](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-parallel-install-race).
