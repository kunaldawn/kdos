## About

libgusb is a library for talking to USB devices from programs written with GLib. It wraps
[libusb](#port-libusb) in GObject, GLib's object system, and offers two kinds of object:

- a `GUsbContext`, which enumerates devices and signals hot-plug (a device being plugged in or
  removed);
- `GUsbDevice` objects, with synchronous and asynchronous transfers.

Its consumer on KDOS is [libfprint](#port-libfprint), whose fingerprint reader drivers are written
on it. The package carries the GObject Introspection typelib, the Vala API and the `gusbcmd` tool.

## Flags

- `-Dtests=false` — Build no self tests. They drive real hardware or need umockdev, which is not a
  port. The `umockdev` option only matters when tests are built.
- `-Ddocs=false` — Build no API reference, which needs gi-docgen.
- `-Dintrospection=true` — Build the `GUsb-1.0` typelib and GIR, through
  [gobject-introspection](#port-gobject-introspection). These files describe the library's API so
  that other programming languages can call it. This is upstream's default, stated.
- `-Dvapi=true` — Build the API for the Vala language, through [vala](#port-vala). This is
  upstream's default, stated. It requires introspection.
- `-Dusb_ids=/usr/share/hwdata/usb.ids` — Upstream's default, stated. This is the vendor and
  product name database from [hwdata](#port-hwdata), which `g_usb_device_get_vid_as_str()` and its
  siblings read at run time.

## Notes

With introspection on, meson looks for a Python interpreter and stops when it finds none, so
python3 is a build dependency. It wants the interpreter for `contrib/generate-version-script.py`,
which reads the GIR and writes the list of exported symbols. The `gusb-exported-api` test compares
that list against the shipped `libgusb.ver`.

The script is a step of that test only. `build.sh` runs no tests, so the script does not run in
this build, and nothing it imports is a dependency. It imports `pkg_resources`, which
[python3-setuptools](#port-python3-setuptools) does not install, so the test would stop on the
import if it were run.
