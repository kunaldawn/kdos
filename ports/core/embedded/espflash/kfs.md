## About

espflash is the esp-rs project's flasher for Espressif chips, written in Rust. A flasher writes a
program into a chip's flash, the memory that keeps its contents without power. You use espflash to
put your own program on an ESP32-family board and to watch what the board prints.

It is one program. It drives the chip's ROM bootloader, the small loader built into the chip, over
the chip's USB serial port, and with it can:

- write an application ELF or a binary into the chip's flash;
- read and erase flash;
- convert partition tables;
- show the device's serial output, with its `monitor` command.

It reaches the same bootloader as Espressif's Python reference tool,
[python3-esptool](#port-python3-esptool), without its Python dependencies.

Three kinds of code for the chip are compiled into the program as the source publishes them:

- the flasher stubs it uploads into the chip's RAM to speed up writing;
- the second-stage bootloaders it writes ahead of an application;
- the ROM ELF files `monitor` resolves backtrace addresses against.

Why KDOS carries these as published is in
[What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source).

## Flags

- `--bin espflash` — Builds only the `espflash` program from upstream's workspace, the set of
  packages one Rust source tree holds. The workspace also holds `cargo-espflash`, the same tool as a
  cargo subcommand for flashing a Rust project, and `xtask`, upstream's own maintenance tasks.
- `CARGO_NET_OFFLINE=true` — Sets cargo's `net.offline` through the environment, which is the same
  as `--offline` on the command line.

## Notes

This release supports the ESP32 and its C, H, P and S series. It does not support the ESP8266, which
python3-esptool flashes.

The serial port is opened through the `serialport` crate, a Rust library, with its default features
off, so no libudev is linked.

The `kdos` user reaches USB serial adapters through the `dialout` group, which
`fs/etc/udev/rules.d/70-kdos-serial.rules` gives each one.
