## About

vdirsyncer keeps a local directory of events or contacts equal to a CalDAV or CardDAV server, in
both directions. It brings [khal](#port-khal)'s calendars and [khard](#port-khard)'s address books
to a server.

## Flags

- `--target` — puts `expandvars` and `hatch-fancy-pypi-readme`, which only the build needs, in a
  work directory and not in the live tree.
- `aiohappyeyeballs` — with the eight modules after it, comes from the vendor bundle and is
  installed in this package; see
  [The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).

## Notes

- `frozenlist`, `propcache` and `yarl` do not build without `expandvars`, so the first
  `pip3 install` must come before the second.
- `multidict` and `aiostream` are pinned in `pypackages` below the limits that aiohttp and
  vdirsyncer set. When a bump moves a limit, move the pin.
- `sphinx-build` needs `PYTHONPATH` set to the `site-packages` in `$PKG`, where vdirsyncer and its
  modules are.
