## About

fx2lafw is open firmware for logic analysers, the instruments that record digital signals so you
can inspect them. It is for the ones built on Cypress's FX2 USB microcontroller, most of them
inexpensive boards with no firmware of their own.

Such a board enumerates as a bare FX2: when you plug it in, it announces itself to the computer as
the plain chip. When [libsigrok](#port-libsigrok)'s `fx2lafw` driver finds one, it uploads the
matching `fx2lafw-*.fw` from `/usr/share/sigrok-firmware` into the chip's RAM. Without the file
the device is listed by a scan and cannot be opened.

The firmware is 8051 code: 8051 is the instruction set of the processor inside the FX2. KDOS
compiles it from source with the [sdcc](#port-sdcc) port, whose 8051 back end and device libraries
are the whole toolchain it needs. See
[What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source).

## Patches

- `sdcc-syntax.patch` — sdcc from 4.2.3 on accepts an expression after `__at` only in parentheses, as in `__at (0x80+0)`, and an interrupt number only as `__interrupt(N)`. The release spells both the older way, so `fx2lib/include/fx2regs.h`, every interrupt handler in `fx2lib/lib/interrupts/` and in `autovector.h`, and the handlers in `fx2lafw.c` and `include/scope.inc` do not compile with the [sdcc](#port-sdcc) port. The patch rewrites those declarations in the spelling sdcc accepts. It changes no address and no vector.

## Notes

The package holds firmware images for the FX2, not programs for the host. Nothing in it runs on
KDOS itself.

There are no switches to set. The `configure` script does three things:

- it looks for sdcc and `sdas8051`, `sdar`, and `objcopy` or `makebin`;
- it refuses an sdcc older than 3.4.0;
- it writes the makefile.
