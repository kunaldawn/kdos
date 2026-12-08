## About

Meson is a build system: a program that works out how to compile a piece of software. It reads a
project's `meson.build` file and writes the build files that [ninja](#port-ninja) then runs. A
large part of the tree is configured with it.

Meson is installed in the first, ordered run of `30_foundation`. That run holds the build tools
every later recipe reaches for without naming them in `depends`. Before Meson comes `muon`, a
meson written in C, which builds `pkgconf`. muon goes first because it needs nothing but a C
compiler; see the [muon](#port-muon) page.

Every meson setup in the chroot (the isolated directory tree the build runs inside) goes through
a wrapper script, `script/bin/meson`. When a setup chooses no wrap mode, the wrapper adds
`--wrap-mode=nodownload`. A wrap is Meson's way of fetching the source of a missing dependency,
called a subproject, so with this flag no build can fetch a subproject from the network. Until
this port is installed the wrapper answers as a missing command; see
[The phase environment](../../../../docs/kdos/05-developer/build-system.md#the-phase-environment).

Meson is a pure Python package with a setuptools backend, which means setuptools is the Python
tool that packs it for installation. It has no run-time dependency of its own. The port installs
it with pip, Python's package installer, from the unpacked source.

## Flags

- `--no-deps` — Install meson alone and resolve no requirements. Meson declares no run-time
  requirement. It has only optional extras (`ninja`, `progress`, `typing`), and pip installs
  those only when one is asked for by name.
- `--no-index` — Never consult the Python package index, the online catalogue pip downloads from.
  The build has no network, and the source directory is the only thing to install.
- `--no-build-isolation` — Build the wheel (Python's installable package format) with the
  setuptools already installed. That setuptools comes from the `python3-setuptools` port in
  `depends`. Without the flag, pip would fetch setuptools into a private build environment.
- `--ignore-installed` — Write the files into `$PKG` without first uninstalling a meson that pip
  finds in the build root's own `site-packages`, the directory where Python keeps installed
  modules. A rebuild of this port always finds one there. Every `pip install --root` in the tree
  passes this flag; see
  [The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).
- `--root=$PKG` — Install under the package directory instead of the running system. Beneath it,
  `--prefix=/usr` puts the module in `/usr/lib/python3.*/site-packages` and the `meson` script in
  `/usr/bin`.
