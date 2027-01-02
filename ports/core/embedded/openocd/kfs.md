## About

OpenOCD debugs and flashes a chip through a JTAG or SWD adapter, and serves it to `gdb`.

## Flags

- `--enable-ftdi` — like every adapter here, named because the default drops a driver without a word when its library is missing.
- `--disable-internal-libjaylink` — links the [libjaylink](#port-libjaylink) port, not the copy in the source.
- `--disable-linuxgpiod` — the driver is written for libgpiod 1, and the port is version 2; `configure --help` does not show the switch.
- `--enable-jtag_vpi`, `--enable-remote-bitbang` — drivers for a simulated chip, off by default.
- `--with-capstone` — `arm disassemble` needs it.
- `--disable-doxygen-html` — no manual of the source code.

## Notes

- If you enable a driver here, add its USB IDs to `fs/etc/udev/rules.d/70-kdos-debug.rules` or
  `70-kdos-serial.rules`. Otherwise only root can open the adapter. The IDs are in upstream's
  `contrib/60-openocd.rules`.
- That file itself is not installed: it grants a `plugdev` group, which KDOS does not have.
