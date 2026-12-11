## About
khal is a calendar you use in the terminal. It keeps its events in a vdir: a directory of `.ics`
files, one event to a file. `khal` lists and adds events from the command line, and `ikhal` is
its interactive view. The package adds a desktop entry, "Calendar", for `ikhal`.
[vdirsyncer](#port-vdirsyncer) keeps the vdir equal to a CalDAV calendar, which is a calendar
kept on a server.

## Flags
- `icalendar` — The three PyPI packages named before `.` on the `pip3 install` line are
  `icalendar`, `tzdata` and `tzlocal`. They are the recipe's `pypackages`: the Python modules
  khal needs when it runs that travel in its
  [Python vendor bundle](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).
  pip installs them into the package beside khal itself. Every other module khal imports is a
  `python3-*` port in `depends`.
- `-D` — Overrides `extensions` in khal's Sphinx `conf.py` for the manual page build. Sphinx is
  the documentation tool that turns khal's documentation source into the manual page. The
  override sets the list to `sphinx.ext.autodoc` and `sphinx.ext.todo`. Upstream's list adds
  `sphinx.ext.intersphinx`, which fetches other projects' inventories over the network, and
  `sphinxfeed`, which has no port.

## Notes
`sphinx-build` runs with `PYTHONPATH` set to the `site-packages` inside `$PKG`. `PYTHONPATH`
tells Python where to look for modules, and `$PKG` is the directory the package is assembled in.
The setting is needed because autodoc imports khal and its bundled modules, and those are
installed only there.

A module in the bundle belongs to this package. A second program that needs `icalendar`,
`tzdata` or `tzlocal` cannot bundle its own copy, because kpkg refuses at install time to let
two packages own one path. Such a module becomes a `python3-*` port of its own.
