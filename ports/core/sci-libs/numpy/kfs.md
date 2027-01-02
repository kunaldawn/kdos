## About
NumPy gives Python its N-dimensional array and the routines built on it. [scipy](#port-scipy),
[matplotlib](#port-matplotlib), pandas and astropy import it, and so do the Python parts of GNU
Radio, OpenCV, GDAL and Blender.

## Flags
- `-Csetup-args=-Dcpu-baseline=none` — Run on any x86-64 processor. The default needs x86-64 v2, and
  would refuse to import on an older one. Faster code is still chosen at run time.
- `-Csetup-args=-Dblas=openblas`, `-Csetup-args=-Dlapack=openblas` — Link
  [openblas](#port-openblas), not whatever is found first.
- `-Csetup-args=-Dallow-noblas=false` — Stop when no BLAS is found. The default builds slow routines
  silently.

## Notes
NumPy does not use the [meson](#port-meson) port. `pyproject.toml` names its own changed copy in
`vendored-meson`.

Upstream installs its tests, so `build.sh` removes every `tests` directory.
