## About

python-lsp-server, `pylsp`, gives an editor completion, go-to-definition, diagnostics and formatting
for Python. It comes with all its linters and formatters, Black among them, and their own commands.
[spyder](#port-spyder) uses it, and [python3-lsp-ruff](#port-python3-lsp-ruff) plugs into it.

## Flags

- `--target` — Puts two build backends that are not ports in a directory of this build alone.
- `PYTOKENS_USE_MYPYC=0` — Builds `pytokens` as plain Python. Otherwise it needs mypy, which is not
  a port.
- `python-lsp-jsonrpc` — The first of the packages installed from the vendor bundle, all pinned in
  `pypackages`.

## Patches

- `stdlib-importlib-metadata.patch` — Makes `docstring-to-markdown` use the standard library's `importlib.metadata`; without it `pylsp` fails on its first import.
- `autopep8-py314.patch` — Makes `autopep8` build and run on a Python without `lib2to3` and `ast`'s `.s`; the `--aggressive` fixers that need `lib2to3` do nothing.

## Notes

Two members of the bundle are patched, so `build.sh` names their versions. Change them there when
`pypackages` moves.

`runtime = python3-tomlkit` is needed: pylint imports it from a submodule that the
[run-time needs](../../../../docs/kdos/03-architecture/packaging.md#run-time-needs) check does not
read. Without the line, an install from packages leaves it out and `pylint` stops at start.
