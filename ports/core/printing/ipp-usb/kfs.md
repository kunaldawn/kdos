## About

ipp-usb makes a USB printer or scanner that speaks IPP look like one on the network, so
[CUPS](#port-cups) prints to it without a driver.

## Flags

- `CGO_ENABLED=1` — the libusb and Avahi bindings are C.

## Notes

- `build.sh` installs the files by hand. Upstream's `make install` adds a udev rule and a systemd unit
  that start one copy for each device; here `82_ipp-usb.sh` runs `ipp-usb standalone`.
- It runs only while `cupsd` does: `80_cups.sh` starts and stops it.
- It needs Avahi 0.8.0 or newer, to announce on localhost.
