## About
ipp-usb lets a USB printer or scanner that speaks IPP-over-USB be used as if it were a network
one. IPP, the Internet Printing Protocol, is the standard way to talk to a network printer, and
IPP-over-USB carries the same protocol over a USB cable.

For each such device:

- it claims the device's IPP interfaces through [libusb](#port-libusb);
- it relays them to a port on localhost, the address a computer uses to reach itself;
- it announces them with DNS-SD, the service discovery that network printers use, through
  [avahi](#port-avahi).

[CUPS](#port-cups), the printing system, then finds the printer driverless, the same way it finds
one on the network.

On KDOS `/etc/init.d/82_ipp-usb.sh` runs `ipp-usb standalone`, which stays up and serves each
such device as it is plugged in. It runs only while `cupsd`, the CUPS daemon, does: `80_cups.sh`
starts it after `cupsd`, unless `/etc/service.disabled/ipp-usb` exists, and stops it before
`cupsd`.

## Flags
- `CGO_ENABLED=1` — Build with cgo, the part of Go that lets a Go program call C code. ipp-usb
  needs it because its libusb and Avahi bindings are C. The tree's Go toolchain defaults to cgo
  on, and most Go ports turn it off with `CGO_ENABLED=0`; this one states the setting it depends
  on. See
  [go](../../../../docs/kdos/05-developer/writing-ports.md#go).

## Notes
Upstream's `make install` also installs a udev rule and a systemd unit that start ipp-usb once
for each device. `build.sh` installs the program, `ipp-usb.conf`, the device quirk files and the
manual page itself and leaves both out. There is
[no systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd),
and the init script's `standalone` mode replaces the per-device start.

Announcing on localhost needs Avahi 0.8.0 or newer.
