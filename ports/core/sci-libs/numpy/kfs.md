## About

NumPy gives Python an N-dimensional array type and the numerical routines built on it. It is the
base of the scientific Python stack in KDOS. [scipy](#port-scipy), [matplotlib](#port-matplotlib),
[pandas](#port-pandas) and [astropy](#port-astropy) import it, and so do the Python parts of
[gnuradio](#port-gnuradio), [opencv](#port-opencv), [gdal](#port-gdal) and
[blender](#port-blender).

It is built from source by pip, Python's package installer, which runs the meson build system.
Its linear algebra goes to [openblas](#port-openblas).

## Flags

- `export CFLAGS="${CFLAGS/-O2/-O3}" CXXFLAGS="${CXXFLAGS/-O2/-O3}"` — Compile at `-O3`, a higher
  compiler optimisation level than the tree's `-O2`. meson's release optimisation is already
  `-O3`, but meson puts the exported `CFLAGS` after its own, so the tree's `-O2` would win. This
  line replaces the `-O2` in the exported flags. It is the form
  [Every port](../../../../docs/kdos/05-developer/writing-ports.md#every-port) gives for a hot
  port.
- `--no-build-isolation` — Build with the meson-python, Cython and setuptools already in the build
  root. Without the flag, pip would fetch its own copies into a temporary environment, and the
  build has no network.
- `-Csetup-args=-Dcpu-baseline=none` — Assume no processor feature beyond what the compiler
  targets. NumPy's default, `min`, is x86-64 v2 on x86_64, which would make the package refuse to
  import on an older processor. The faster code paths are not lost: `cpu-dispatch` stays at its
  default `max`, so NumPy still compiles its SIMD kernels for every newer level and picks among
  them at run time. A SIMD kernel is a routine that uses processor instructions which work on
  several numbers at once. This is the rule in
  [Every port](../../../../docs/kdos/05-developer/writing-ports.md#every-port).
- `-Csetup-args=-Dblas=openblas`, `-Csetup-args=-Dlapack=openblas` — Link
  [openblas](#port-openblas) for BLAS and LAPACK, the standard linear algebra routines, by name.
  Without these, NumPy takes whichever library its search order finds first.
- `-Csetup-args=-Dallow-noblas=false` — Fail the build when no BLAS is found. Upstream's default
  is to build with its own slow fallback routines instead. That would ship a NumPy whose matrix
  products run without OpenBLAS and say nothing.

## Notes

The meson that configures NumPy is not the [meson](#port-meson) port. `pyproject.toml` names
`vendored-meson/meson/meson.py`, a copy NumPy carries with its own changes for its CPU feature
handling. meson-python, the tool that connects pip to meson, runs that copy.

Upstream installs its test suites into the package (`--tags=…,tests,…` in `pyproject.toml`).
The `find … -name tests -prune -exec rm -rf` after the install removes every `tests` directory
under `numpy/` from the package.
