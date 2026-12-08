## About
[html5lib]{.idx} is an HTML parser for Python: a library that reads the text of a web page and
turns it into a tree of elements a program can work with. It is pure Python, so it has no
compiled code. It follows the WHATWG HTML specification's parsing algorithm, so it builds the
same tree from malformed markup that a browser does.

In KDOS, [qt6-qtwebengine](#port-qt6-qtwebengine)'s build imports it, and
[calibre](#port-calibre) depends on it.

## Patches
- `html5lib-setuptools-82.patch` — Takes out `setup.py`'s unconditional `from pkg_resources import parse_version` and makes its `import pkg_resources` optional: when that import fails, the patch sets the name to `None`. KDOS needs this because the [python3-setuptools](#port-python3-setuptools) port installs no `pkg_resources`, and without the patch `setup.py` stops on that import before anything is built.

## Notes
`build.sh` applies two patches, and both change only `setup.py`, the script that builds and
installs the package. The other one, `html5lib-python-3.14.patch`, is described by its own
`Subject:` line. It reads the version string through `ast.Constant` when `ast.Str`, which
Python 3.14 does not have, is missing.

With `html5lib-setuptools-82.patch` applied, nothing imports `parse_version`. The block of
`setup.py` that calls it runs only when `pkg_resources` imports. Under a setuptools that still
ships `pkg_resources`, that block would stop with a `NameError`, the error Python raises for a
name that was never defined. The patch therefore holds only while the setuptools port has no
`pkg_resources`.
