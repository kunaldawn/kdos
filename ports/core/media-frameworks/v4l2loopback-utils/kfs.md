## About

`v4l2loopback-ctl` is the control program of [v4l2loopback]{.idx}, the kernel module that makes
virtual video devices: a program writes frames into one, as OBS Studio's virtual camera does, and
every other program opens it as a webcam. The module itself is in the [linux](#port-linux)
package, built from this same tarball against the kernel; this port is the user-space half. With
the module loaded, `v4l2loopback-ctl add -n "<name>" -x 1` makes a device that shows to readers
only while a writer is attached, `list` prints them, `set-fps` and `set-caps` fix a device's frame
rate and format, `set-timeout-image` shows a still picture while no writer is attached, and
`delete` removes one. The package also carries the module's header,
`/usr/include/linux/v4l2loopback.h`, for programs that drive the control device themselves.

## Flags

- `PREFIX=/usr` — Where the `install-extra` target puts the program, its manual page and the
  header. Upstream's default is `/usr/local`.

## Notes

- **The manual page is generated.** `install-extra` installs `v4l2loopback-ctl(1)`, which the
  makefile writes by running [help2man](#port-help2man) over the built program's `-h` and `-v`
  output, hence the dependency.
- **The udev rule is installed by hand**, from the tarball's `udev/`: no makefile target installs
  it. It gives the control device `/dev/v4l2loopback` to the `video` group, so a member of that
  group (the desktop account is one) adds and removes devices without root once the module is
  loaded, adds a `/dev/v4l/by-id/v4l2loopback-<name>-video` link for each device, and lets the
  group write a device's `max_openers` and `format` in sysfs.
- **`set-timeout-image` runs `gst-launch-1.0`** to feed the picture into the device, so it needs
  GStreamer's base and good plugins, which the installation medium carries.
- **The version is the kernel module's.** [linux](#port-linux) builds the module from the same
  tarball and must name the same release in its `_v4l2loopback` helper, because this program
  speaks the module's control ioctls; `testing/preflight.sh` fails while the two differ.
