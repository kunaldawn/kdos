## About
calver is an extension for setuptools, a Python library for building and packaging Python
projects. It sets a package's version to a calendar date. A project that wants this passes
`use_calver=True`, or a `strftime` format (a pattern that says how to write out a date), to
`setup()` and lists calver among its build requirements.

In the KDOS packaging chain one port uses it:
[python3-trove-classifiers](#port-python3-trove-classifiers), whose `setup.py` passes
`use_calver="%Y.%m.%d.%H"`. jupyterlab, spyder, python3-nbconvert and python3-lsp-server name
it in `depends` as well.

## Flags
- `--no-build-isolation` — Tells pip to build with the setuptools already installed in the build
  root, rather than one pip would fetch into a temporary environment. calver's own build needs
  only setuptools (`requires = ["setuptools>=77.0.1"]`), which `depends` names.

## Notes
calver looks in two places for the version. When the current directory holds a `PKG-INFO` file,
the metadata file of a packaged Python project, calver takes the version from it. Only when
there is no such file does it use the date. That date is `SOURCE_DATE_EPOCH` when it is set,
and the clock when it is not. The build environment, `script/env/common.env`, exports a fixed
`SOURCE_DATE_EPOCH` for every port.

A source distribution from PyPI, the Python Package Index, carries `PKG-INFO`. A port built
from one therefore gets the release's own version whatever day it is built.
