## About
[Blender]{.idx} makes 3D graphics: modelling, sculpting, animation, rendering and video editing. This
port uses the tree's libraries and the system Python. Cycles renders on the CPU only, because the GPU
devices need vendor compilers that are not ports.

## Flags
- `-DWITH_STRICT_BUILD_OPTIONS=ON` — stops configure when a feature that is `ON` lacks its library,
  so every feature with no port behind it must be named `OFF`.
- `-DWITH_LIBS_PRECOMPILED=OFF` — uses the installed libraries, not Blender's own binary set.
- `-DWITH_CPU_CHECK=OFF` — the check is a library that only a portable install ships.
- `-DWITH_PYTHON_INSTALL=OFF` — bundles no Python and none of its modules.
- `-DWITH_GHOST_WAYLAND_DYNLOAD=OFF` — links Wayland, and the PulseAudio and PipeWire switches
  do the same for theirs, so the package names what it needs.
- `-DWITH_SYSTEM_GLOG=OFF` — libmv includes glog's headers without the definitions the
  [glog](#port-glog) port needs.
- `-DWITH_OPENTIMELINEIO=OFF` — Blender 5.3 needs an unreleased OpenTimelineIO, and does not compile
  against the port.
- `-DWITH_TBB_MALLOC_PROXY=OFF` — keeps the C library's `malloc`.

## Notes
The extensions add-on imports `cattrs`, `attrs`, `requests` and `urllib3` at every start, and nothing
bundles them. All four must stay in `depends`, or the add-on fails to register.

`build.sh` replaces upstream's desktop entry. Its `StartupWMClass=Blender` does not match the window's
app id, `blender`. The new entry also passes `--offline-mode`, so Blender does not use the network.

Upstream compiles for `x86-64-v2`, so Blender needs SSE4.2, and no message says so on an older
processor.

Bump [openvdb](#port-openvdb) with Blender: it follows the version Blender pins.
