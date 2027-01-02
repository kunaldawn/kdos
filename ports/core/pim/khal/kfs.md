## About

khal is a calendar for the terminal, over a directory of `.ics` files. `ikhal` is its interactive
view, and has a desktop entry. [vdirsyncer](#port-vdirsyncer) keeps the directory equal to a
calendar on a server.

## Flags

- `icalendar` — with `tzdata` and `tzlocal`, Python modules that come from the vendor bundle; see
  [The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).
- `-D` — replaces Sphinx's `extensions`: upstream's list has one that uses the network and one that
  is not a port.

## Notes

- `sphinx-build` needs `PYTHONPATH` set to the `site-packages` in `$PKG`, because it imports khal
  and its bundled modules, which are installed only there.
- No second port may bundle those three modules. kpkg refuses a path that two packages own. Make the
  module a `python3-*` port instead.
