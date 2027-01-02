## About
PyYAML reads and writes YAML from Python, through the C library [yaml](#port-yaml).
[mesa](#port-mesa) and [libcamera](#port-libcamera) need it to build, and [freecad](#port-freecad) and
[picard](#port-picard) to run.

## Flags
- `PYYAML_FORCE_LIBYAML=1` — stop when the fast C extension does not build; otherwise a pure-Python
  package is made with only a warning.

## Notes
Cython comes from the vendor bundle, because [python3-cython](#port-python3-cython) is built later than
this port. Do not add `--no-build-isolation`.
