## About

libgusb is a GLib library for USB devices, over [libusb](#port-libusb).
[libfprint](#port-libfprint)'s fingerprint reader drivers are written on it.

## Notes

With introspection on, meson stops without python3, although only a test that the recipe does not
run uses it.
