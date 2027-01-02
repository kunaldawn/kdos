## About

Kivy is a Python toolkit for touch applications. It draws with OpenGL and takes windows, input and sound
from [sdl2-compat](#port-sdl2-compat), so its programs run on Wayland.

## Flags

- `USE_SDL2=1` — the one provider this port builds.
- `USE_X11=0`, `USE_WAYLAND=0`, `USE_EGL=0`, `USE_GSTREAMER=0`, `USE_PANGOFT2=0`, `USE_MESAGL=0`, `USE_OPENGL_ES2=0` — set, because what is unset follows what happens to be installed.
- `--no-build-isolation` — uses the tree's Cython; Kivy asks for an older one, whose C does not fit this Python.

## Patches

- `python314-ast-str.patch` — reads values without `ast.Str`, which Python 3.14 lacks; otherwise a `.kv` rule with an f-string raises `AttributeError`.
- `cython-long.patch` — removes Python 2's `long`, for the newer Cython.
- `cython-dict-keys.patch` — keeps only the line that makes a list of `keys()`, for the newer Cython.

## Notes

- Without `dbusklipper-copy-bytes.patch` every copy in a Plasma session raises `TypeError`.
- Without `cutbuffer-needs-program.patch` every program logs a critical error at start, because neither
  `xclip` nor `xsel` is a port.
- The bundle also holds the old Cython and setuptools that Kivy pins. `pip3` names only `filetype` and
  Kivy, so they are not installed.
