## About

Kivy is a Python framework for writing graphical applications that work well with touch. It draws
everything itself with OpenGL, a standard programming interface for drawing with graphics
hardware. Its window, input, images, sound and fonts come from SDL2. On KDOS, SDL2 is
[sdl2-compat](#port-sdl2-compat) over SDL 3, so a Kivy program runs as a Wayland client of the
compositor, the program that puts every window on the screen.

Kivy is a toolkit for applications. Nothing in the desktop links it.

## Flags

Kivy calls each interchangeable back end for one job, such as the window or the clipboard, a
provider. Some providers are compiled, and the build options decide which ones are built.

Kivy's `setup.py` reads those options from the environment. Each `USE_<NAME>` variable it finds
overrides the matching entry of its `c_options` table. When the variables are left unset, SDL2,
Pango and GStreamer are decided by what `pkg-config` finds in the build root, the tree the port
is built in. OpenGL ES 2 is decided by the `KIVY_GRAPHICS` variable. X11, Wayland, EGL and MesaGL
default to off.

`build.sh` sets all eight. Which compiled providers the package carries then does not depend on
what happens to be installed in the build root.

- `USE_SDL2=1` — Build the SDL2 window, image, audio, text and clipboard providers. They are the
  only compiled providers this port builds.
- `USE_X11=0` — Skip the native X11 window provider, which would link `libX11` and `libXrender`
  directly. Windows are SDL's.
- `USE_WAYLAND=0` — Compile out the Wayland handles that `Window.get_window_info()` returns for a
  Wayland window (`wl_display`, `wl_surface`, `wl_shell_surface`). The window still runs on
  Wayland through SDL. Only that query goes, which also keeps the build off the Wayland headers.
- `USE_EGL=0` — Leave EGL off. The switch makes the X11 window provider use EGL instead of GLX,
  and that provider is not built.
- `USE_GSTREAMER=0` — Skip the GStreamer audio and video player. [gstreamer](#port-gstreamer) is a
  port but not in `depends`. Sound goes through SDL's mixer.
- `USE_PANGOFT2=0` — Skip the Pango text provider. [pango](#port-pango) is a port but not in
  `depends`. Text is rendered through SDL2_ttf.
- `USE_MESAGL=0` — Leave off the header redirection Kivy uses for headless test builds. That
  redirection stubs `glBlendEquationSeparate` and maps the GLES depth calls onto desktop GL ones.
- `USE_OPENGL_ES2=0` — Compile against desktop OpenGL and link `libGL`, from
  [libglvnd](#port-libglvnd), rather than OpenGL ES 2.
- `--no-build-isolation` — Build with the Cython, setuptools and wheel already in the build root,
  instead of the versions the source asks pip for. Cython translates Kivy's `.pyx` sources into C.
  Kivy's `pyproject.toml` caps Cython at 3.0.11, older than the release the tree carries, and pins
  setuptools, wheel and packaging. The C that the capped Cython generates does not follow the C
  API of the tree's Python. Under this flag pip does not install or enforce those pins, so the
  [python3-cython](#port-python3-cython) port compiles Kivy. The two Cython patches below are
  what that newer Cython needs. The vendor bundle still holds the pinned Cython, setuptools, wheel
  and packaging, and the `flit_core` that builds packaging. They are there only because
  `ports/fetch` collects every declared build requirement. `pip3 install` names only `filetype`
  and Kivy, so none of them is installed.

## Patches

- `python314-ast-str.patch` — In `kivy/lang/parser.py`, drops the branch that tests for `ast.Str`, which Python 3.14 does not have, and reads every value of an f-string or boolean expression through `.value`. Without the patch, parsing any `.kv` rule that contains an f-string or an `and`/`or` raises `AttributeError`.
- `cython-long.patch` — Removes the uses of `long`, Python 2's integer type. `hsv_to_rgb()` in `context_instructions.pyx` casts with `<long>` instead of calling `long()`, the two `isinstance(…, (long, int))` tests in `opengl.pyx` test `int` alone, and the `__long__` method of `weakproxy.pyx` goes.
- `cython-dict-keys.patch` — In `RenderContext.apply()` in `instructions.pyx`, removes the Python 2 branch, which assigned a dictionary's `keys()` to a variable declared `cdef list`, and keeps the line that wraps them in `list()`.

## Notes

On Linux, Kivy tries the clipboard providers `xclip`, `xsel`, `dbusklipper` and `gtk3` in that
order, then SDL's, and uses the first one that loads. On a Plasma session that is `dbusklipper`.
It copies and pastes through Klipper's `org.kde.klipper` D-Bus interface, so a Kivy program
shares the desktop's clipboard. There is no cut buffer: middle-click pasting of a selection
inside a Kivy program is X11-only.

Two more patches, each described by its own `Subject:` line, keep the clipboard working:

- `dbusklipper-copy-bytes.patch` decodes the UTF-8 bytes that `ClipboardBase._copy` passes to the
  Klipper provider's `put()`, before handing them to Klipper's `setClipboardContents`, which takes
  a string. Without it every copy on a Plasma session raises `TypeError: a bytes-like object is
  required, not 'str'`.
- `cutbuffer-needs-program.patch` keeps only the cut-buffer providers whose program, `xclip` or
  `xsel`, is on `PATH`, and probes none when neither is. Kivy reaches X11's primary selection only
  by running one of them, and neither is a port. Without the patch every Kivy program logs a
  `[CRITICAL] [Cutbuffer]` line and two `FileNotFoundError` tracebacks at start.

Kivy needs one module that is not a port, `filetype`. It comes from the
[vendor bundle](../../../../docs/kfs/17-appendices/glossary.md#vendor-bundle) that `ports/fetch`
makes from `pypackages = filetype`. `pip3 install --no-index` installs it and Kivy from `vendor/`
alone. See
[The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).

`build.sh` deletes `/usr/share/kivy-examples`, the example programs Kivy's `setup.py` installs as
data files.
