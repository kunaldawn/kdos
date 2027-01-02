## About
GNU libtool hides how each platform builds shared libraries behind one script. `autoreconf -i` runs
its `libtoolize`, so it is in
[the pinned run](../../../../docs/kfs/06-foundation/intro.md#the-pinned-run) of `30_foundation` and
recipes do not name it. The port also holds `libltdl`, with which some programs load plugins.

## Notes
kpkg removes every `.la` file from every package, so no recipe needs to.
