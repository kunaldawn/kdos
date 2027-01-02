## About
[SCons]{.idx} is a build tool whose `SConstruct` files are Python. [gpsd](#port-gpsd) has no other
build system, and [goxel](#port-goxel) uses it too.

## Notes
Unlike most Python ports, this one leaves out `--no-build-isolation`. pip builds the setuptools of
the vendor bundle in a temporary environment first, and nothing of the bundle is installed.

pip does not install the manual pages, so `build.sh` copies them.
