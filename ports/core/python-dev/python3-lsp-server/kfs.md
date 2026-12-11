## About
python-lsp-server, `pylsp`, is the Python language server. An editor connects to it over the
Language Server Protocol for completion, go-to-definition, hover, diagnostics and formatting.

This port ships the server with every plugin it carries: Jedi (from the [ipython](#port-ipython)
port), Rope, Pylint, pyflakes, pycodestyle, pydocstyle, mccabe, flake8, autopep8 and YAPF, and
the `python-lsp-black` plugin with Black. The linters, which check code for mistakes, and the
formatters install their own commands too.

In KDOS, [spyder](#port-spyder) uses it for its editor, and
[python3-lsp-ruff](#port-python3-lsp-ruff) plugs into it.

## Flags
- `--target` — Tells pip to install into a directory you name. The first `pip3 install` uses it
  to put `hatch-fancy-pypi-readme` and `pdm-backend` into `$SRC_ROOT/backends`, which the next
  line adds to `PYTHONPATH`. Both are build backends, the tools that build a Python package, which
  some bundle members need and which are not ports. They are there for this build only, so
  nothing outside the package is written. See
  [The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).
- `PYTOKENS_USE_MYPYC=0` — Builds `pytokens` as plain Python. On CPython its `setup.py`
  otherwise compiles it with mypyc, a compiler for Python modules, which needs mypy, and mypy has
  no port. Black's and isort's mypyc build hooks are off unless enabled, so both build as plain
  Python without a switch.
- `python-lsp-jsonrpc` — The first of the bundle members installed into this package. Every name
  on the second `pip3 install` line before `.` is one, pinned in `pypackages`. `"$_d2m"` and
  `"$_ap8"` in that list are the unpacked, patched source trees of `docstring-to-markdown` and
  `autopep8`, installed in place of their sdists (source archives).

## Patches
- `stdlib-importlib-metadata.patch` — In `docstring-to-markdown`, imports `entry_points` and `EntryPoint` from the standard library's `importlib.metadata` instead of the `importlib_metadata` backport, which has no port; the call it makes is the same. Without the patch `pylsp` fails on its first import.
- `autopep8-py314.patch` — In `autopep8`, which `pylsp`'s version bound holds to an older release, makes three changes. `setup.py` reads the version through `ast`'s `.value` rather than `.s`, which the tree's Python does not have, so metadata generation runs. `detect_encoding()` comes from the standard library's `tokenize` instead of `lib2to3`, which the tree's Python does not ship, and whose import there would otherwise stop the command with `ModuleNotFoundError` on every file it reads. And `refactor()`, through which `--aggressive` runs its `lib2to3` fixers for E231, E721 and W690, returns the source unchanged when `lib2to3` cannot be imported.

## Notes
The two patched packages are unpacked from the vendor bundle into `$SRC_ROOT`, patched there and
installed from those directories. The bundle itself stays as it was fetched.
[patch](#port-patch) is in `depends` for that.

`test -x "$PKG/usr/bin/pylsp"` after the install stops the build if the server's entry point,
the `pylsp` command, is missing.

The recipe has a `runtime = python3-tomlkit` line, and three facts together explain it:

- The bundled pylint imports `tomlkit` from `pylint/config/arguments_manager.py` whenever it
  runs, as `pylint` or as the language server's pylint plugin.
- That import is in a submodule the
  [run-time needs](../../../../docs/kdos/03-architecture/packaging.md#run-time-needs) record does
  not read. The record is the list of what a package needs when it runs, found by reading its
  installed files.
- [python3-tomlkit](#port-python3-tomlkit) is listed in `ports/buildonly`, the ports a prebuilt
  install does not follow a dependency into unless the package's recorded needs name it.

Without the line, an install from prebuilt packages would leave tomlkit out and `pylint` would
stop as it starts.
