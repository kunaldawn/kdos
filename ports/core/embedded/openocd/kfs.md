## About

OpenOCD is an on-chip debugger. It reaches a microcontroller or an SoC (a system on a chip) through
a JTAG or SWD adapter, a small device that plugs into the chip's debug pins. Through the adapter it:

- halts the chip;
- reads and writes its registers and memory;
- sets breakpoints and single-steps it;
- programs its flash.

It serves all of that to `gdb` as a remote target.

Where `gdb` and the tracers debug a process, OpenOCD debugs a chip with no operating system. That is
the way to find out why a board does not boot far enough to print anything.

The port names every adapter driver it builds. What it supports is then decided by the recipe and
not by what the build root holds.

## Flags

- `--disable-werror` — Stops compiler warnings from being treated as errors. configure turns
  warnings into errors whenever GCC warnings are on, which is the default, so a warning a newer
  compiler adds would stop the build.
- `--enable-ftdi`, `--enable-stlink`, `--enable-ti-icdi`, `--enable-ulink`,
  `--enable-usb-blaster-2`, `--enable-ft232r`, `--enable-vsllink`, `--enable-xds110`,
  `--enable-cmsis-dap-v2`, `--enable-osbdm`, `--enable-opendous`, `--enable-armjtagew`,
  `--enable-rlink`, `--enable-usbprog`, `--enable-esp-usb-jtag` — Build the drivers that talk to
  their adapter through [libusb](#port-libusb). configure defaults each adapter to `auto`, which
  builds the driver when its library is found and drops it without a word when not. Named `yes`, a
  missing library is a configure error, so the set of drivers does not depend on what else the build
  root holds.
- `--enable-cmsis-dap`, `--enable-nulink` — Build the HID drivers, CMSIS-DAP v1 and Nuvoton's
  Nu-Link, through [hidapi](#port-hidapi). `--enable-kitprog`, Cypress KitProg, needs both hidapi
  and libusb.
- `--enable-usb-blaster`, `--enable-presto`, `--enable-openjtag` — Build the drivers that use
  [libftdi](#port-libftdi): Altera's USB-Blaster, ASIX Presto and OpenJTAG.
- `--enable-buspirate` — Builds the Bus Pirate driver, which uses a serial port and no library.
- `--enable-jlink` — Builds the SEGGER J-Link driver, through libjaylink.
- `--disable-internal-libjaylink` — Makes the J-Link driver link the [libjaylink](#port-libjaylink)
  port. The release carries its own copy of libjaylink under `src/jtag/drivers/libjaylink`, and
  configure builds and links that copy unless told not to.
- `--disable-linuxgpiod` — Leaves out the driver that bit-bangs JTAG and SWD on Linux GPIO lines
  through libgpiod. To bit-bang is to drive each signal line from software. This release's driver is
  written against libgpiod's version 1 interface, and the [libgpiod](#port-libgpiod) port is
  version 2, so left to auto-detection the build fails whenever libgpiod happens to be installed
  first. The switch does not appear in `configure --help`. A missing comma in `configure.ac`'s
  adapter list (`LIBFTDI_USB1_ADAPTERS` before `LIBGPIOD_ADAPTERS`) keeps the help text from
  declaring it, but the variable it sets is the one the driver test reads.
- `--enable-jtag_vpi`, `--enable-remote-bitbang` — Build two drivers that are off by default and
  need no library. JTAG VPI talks over TCP to a simulated design. Remote bitbang sends ASCII-encoded
  bit-bang requests over a UNIX or TCP socket to another process, which drives the JTAG signals, as
  when the processor being debugged is itself simulated.
- `--with-capstone` — Builds the disassembler behind `arm disassemble`, and OpenOCD's AArch64 one,
  on [capstone](#port-capstone). Built without it, the command answers only "capstone disassembly
  framework required". By default configure probes for capstone and goes on without it. With the
  switch given, a missing capstone is a configure error.
- `--disable-doxygen-html` — Turns off Doxygen's HTML manual of the source code. It is on by default
  for the `doxygen` make target, which the port does not run.

## Notes

The adapters this port enables and the devices `fs/etc/udev/rules.d/70-kdos-debug.rules` and
`70-kdos-serial.rules` grant to the `dialout` group are the same list, by the USB IDs upstream's
`contrib/60-openocd.rules` gives. These udev rules set who may open a device when it is plugged in.

Upstream's own rules are not installed. They grant a `plugdev` group, which KDOS does not have. They
also set the `uaccess` tag, which elogind honours only for the active session on the seat, the
person at the machine, and never for a flash run over ssh.

An adapter that is in neither KDOS file can be opened only by root. Enabling a new driver here
therefore means adding its IDs there.
