## About

khard is an address book for the terminal, over a directory of `.vcf` files. It answers address
queries for mail programs. [vdirsyncer](#port-vdirsyncer) keeps the directory equal to an address
book on a server.

## Flags

- `vobject` — a Python module from the vendor bundle; see
  [The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).
- `-D` — replaces Sphinx's `extensions`, without `autoapi.extension`, which is not a port.

## Notes

- Keep `vobject` at 0.9.8. 0.9.9 imports itself to read its version, which needs dateutil in the
  isolated metadata build, and the vendor fetch fails.
- `sphinx-build` needs `PYTHONPATH` set to the `site-packages` in `$PKG`, because it imports khard
  and `vobject`, which are installed only there.
