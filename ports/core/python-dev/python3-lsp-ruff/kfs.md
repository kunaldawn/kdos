## About
python-lsp-ruff is a `pylsp` plugin. It runs [ruff](#port-ruff), a checker and formatter for
Python code, inside the [Python language server](#port-python3-lsp-server), the program an
editor asks about the code you are writing. Through the plugin the editor gets ruff's
diagnostics, its fixes as code actions, and its formatter. The plugin calls the `ruff` program
from the ruff port.

## Flags
- `lsprotocol` — The name before `.` on the `pip3 install` line. It is the plugin's one
  dependency that nothing else in the tree imports. It comes from the port's
  [Python vendor bundle](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys),
  an archive of Python packages kept beside the recipe, and is installed into this package.
  cattrs, which lsprotocol converts its messages with, is imported by Blender too, so it is a
  port of its own, [python3-cattrs](#port-python3-cattrs), in `depends`.

## Notes
The bundle unpacks into `$SRC_ROOT/vendor`, outside the source tree. The plugin keeps its code at
the top of its tree. setuptools, the build tool, discovers packages there by itself, and it
would take a `vendor/` directory in that place for a second top-level package and refuse to
build; see
[Where the bundle goes](../../../../docs/kdos/05-developer/writing-ports.md#where-the-bundle-goes).

The `test -e` on `pylsp_ruff/plugin.py` after the install checks that the plugin itself reached
the package.
