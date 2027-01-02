## About

pip installs almost every `python3-*` port, and is the pip that `python3 -m venv` puts into a new
environment. Outside an environment it refuses to install; see
[Files kpkg keeps to itself](../../../../docs/kdos/03-architecture/packaging.md#files-kpkg-keeps-to-itself).

## Flags

- `-w` — Write pip's wheel to `/usr/share/python-wheels`, where [python3](#port-python3) looks for
  it. Without the wheel, `python3 -m venv` fails.

## Notes

- **pip installs itself** from its source, with the flit_core in the vendor bundle.
  [python3-flit-core](#port-python3-flit-core) cannot serve, because pip installs it.
- **The wheel's mode** must be `0644`, or the lint refuses it. flit_core sets that itself; if a new
  one does not, add a `chmod`.
- **The `.exe` files** of the bundled distlib are deleted.
