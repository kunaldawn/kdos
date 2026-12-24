## About

Sideband is a messaging, voice-call, telemetry and map client for Reticulum. Reticulum is a mesh
networking stack: software that lets machines pass data from one to the next with no central
server. It runs over LoRa radios, packet radio, serial links and ordinary IP.

Sideband speaks LXMF, the messaging protocol built on Reticulum. It carries voice through LXST
with the Codec2 and Opus codecs. A codec compresses audio so that it takes less data to send.

It is a Kivy program, drawn through SDL. Kivy is a Python toolkit for graphical programs, and SDL
is the library that opens the window. Reticulum, LXMF, Kivy, NumPy, Pillow, qrcode and the rest of
its dependencies are ports of their own. Sideband finds them in `site-packages`, the directory
where Python keeps installed packages, because the recipe's `depends` line names them.

## Flags

- `--prefix=$_home` — Installs Sideband and the four Python packages only it imports under their
  own prefix, `/usr/lib/sideband`. The four are LXST, the voice transport, and pycodec2, mistune
  and audioop-lts. Under their own prefix they cannot collide with a copy another port puts in
  `site-packages`.
- `--no-build-isolation` — Builds each package with the build backends already installed (the
  Cython, NumPy and setuptools ports). Without it pip would make an isolated environment and fill
  it from the network, which a build does not have. pycodec2 binds codec2's C library and builds
  against NumPy's headers with Cython.
- `--ignore-installed` — Keeps the prefix whole when a copy of a package is already in the build
  root. Without it pip would uninstall that copy from the root instead of writing the new one into
  `$PKG` (see
  [The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys)).
- `--no-deps` — Installs exactly the named packages and resolves nothing, so pip does not go
  looking for what they require. Of Sideband's declared requirements, materialyoucolor and
  beautifulsoup4 are imported by no module it ships, and are not installed.

## Patches

`setup-kv-glob.patch` points `setup.py`'s `glob_paths()` at `sbapp/kivymd`, where the bundled
KivyMD lives. KivyMD is a set of widgets for Kivy, and its `.kv` files hold the rules that
describe each widget. Upstream walks a top-level `kivymd` directory that does not exist. Its
`package_data` therefore names no `.kv` file, pip installs none, and Sideband exits at start-up
when KivyMD cannot load its first widget rule. The `test` line after the install stops the build
if `kivymd/uix/label/label.kv` is missing from the prefix.

## Notes

The [vendor bundle](../../../../docs/kfs/17-appendices/glossary.md#vendor-bundle),
`sideband-vendor-<version>.tar.xz`, is a Python bundle. `ports/fetch` makes it from the recipe's
`pypackages` line, `pycodec2 mistune audioop-lts`, as source distributions with their build
requirements, and the recipe pins it by its `sha256` (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).
LXST is not in the bundle. It is the recipe's second `source =`, a GitHub tag archive installed
from its unpacked tree. audioop-lts is the `audioop` module Python 3.13 removed from the standard
library, which LXST's pydub imports.

LXST builds its filter library from `LXST/Filters.c`, and loads it at run time through cffi, a
Python package for calling C code. LXST's source also carries prebuilt Windows and macOS libraries
for its bundled pyogg, which `setup.py` installs as package data. They are code for other systems,
so `build.sh` removes them. pyogg then loads the system's `libopus` by name at run time. Without
[opus](#port-opus), LXST's Opus codec cannot load and calls are left with Codec2 and raw audio.

To remove those libraries, `build.sh` has to find `platlib`, the directory Python uses for
packages that contain compiled code. It resolves the path with both `base` and `platbase` set to
the prefix. With `base` alone it resolves to the build root's own `site-packages`, and the `rm`
would reach outside `$PKG`.

`/usr/bin/sideband` is a launcher written by `build.sh`. It does three things:

- It puts the prefix's site directories ahead of any `PYTHONPATH` the caller set. It resolves
  them through `sysconfig`, so that it names no Python version.
- It sets `SDL_APP_ID`, the Wayland app_id SDL gives the window. The desktop uses the app_id to
  match a window to its desktop entry. Unset, the app_id is the Python interpreter's name, which
  no desktop entry can match.
- It runs the entry point pip wrote.

`setup.py`'s data files land under the prefix and are deleted. `build.sh` installs the icon and
the desktop entry into `/usr/share` itself.
