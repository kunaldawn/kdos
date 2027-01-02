## About

`v4l2loopback-ctl` makes and removes virtual cameras, as OBS Studio's is. The kernel module,
[v4l2loopback]{.idx}, is in the [linux](#port-linux) package.

## Notes

- The version must be the one in linux's `_v4l2loopback`, because the program speaks the module's
  own ioctls. `testing/preflight.sh` fails when they differ.
- No makefile target installs the udev rule, so `build.sh` does. It lets the `video` group add
  devices without root.
- [help2man](#port-help2man) writes the manual page during the install.
