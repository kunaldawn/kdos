## About

python-lsp-ruff brings [ruff](#port-ruff)'s diagnostics, fixes and formatter to an editor, as a
plugin of the [Python language server](#port-python3-lsp-server).

## Flags

- `lsprotocol` — A dependency that no other port imports, installed from the vendor bundle into this
  package.

## Notes

Keep the bundle
[outside the source tree](../../../../docs/kdos/05-developer/writing-ports.md#where-the-bundle-goes).
setuptools would take a `vendor/` directory beside the plugin for a second package and refuse to
build.
