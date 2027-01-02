## About
[python-OBD]{.idx} reads live data and trouble codes from a car's OBD-II socket, through an ELM327 adapter
on a serial port. Your account must be in
[the `dialout` group](../../../../docs/kdos/02-user-guide/administration.md#the-device-groups-and-the-udev-rules).

## Notes
pint, flexcache and flexparser have no ports, so the vendor bundle has them. Keep pint within the range
that obd's metadata declares.

Unpack the bundle in `$SRC_ROOT/vendor`, beside the source. In the source tree, setuptools takes `vendor`
for a second package and refuses to build.
