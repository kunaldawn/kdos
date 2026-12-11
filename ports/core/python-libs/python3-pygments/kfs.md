## About
Pygments is a syntax highlighter written in Python. A syntax highlighter colours source code so
that a reader can tell its parts apart. Pygments splits source code in several hundred languages
into tokens and writes them out as HTML, LaTeX, RTF, SVG, images or terminal escape sequences.
It installs the `pygmentize` command beside the module.

KDOS uses it through other programs:

- [python3-docutils](#port-python3-docutils) and [python3-sphinx](#port-python3-sphinx) highlight
  code blocks with it.
- [python3-rich](#port-python3-rich) and [ipython](#port-ipython) colour code in a terminal.
- [gdb](#port-gdb), [cppcheck](#port-cppcheck), [qutebrowser](#port-qutebrowser) and
  [jupyterlab](#port-jupyterlab) name it in their `depends` too.

## Flags
- `--find-links=vendor` — Tells pip, Python's package installer, to look for packages in the
  unpacked `vendor` directory. That directory holds the port's
  [vendor bundle](../../../../docs/kfs/17-appendices/glossary.md#vendor-bundle), and with
  `--no-index` it is the only place pip looks.
  Pygments builds with hatchling (`requires = ["hatchling>=1.27"]`), a build backend: the Python
  package that turns a source tree into an installable one. This `pip3` line has no
  `--no-build-isolation`, so pip builds Pygments in a temporary environment and installs hatchling
  there from the bundle. Every file in the bundle is a source distribution (an sdist), which is a
  package pip has to build before it can install it. So pip builds hatchling from source inside
  that environment, and with it the backends hatchling's own dependencies build with (flit_core,
  setuptools, setuptools-scm, poetry-core, calver). The bundle also holds sdists the build never
  asks for, among them tox, virtualenv, uv and maturin, which `ports/fetch` collected with the
  rest. pip installs only what the build environment needs, and none of it is installed into
  `$PKG`, the directory the package is made from.

## Notes
pip installs no manual pages. Pygments ships a finished `doc/pygmentize.1`, so `build.sh` copies
it into place itself. The tree's rule on
[manual pages](../../../../docs/kdos/05-developer/writing-ports.md#manual-pages) asks this of a project whose installer skips them.
