## About
vdirsyncer synchronises calendars and address books between a server and your own machine. The
server side is a CalDAV or CardDAV collection; CalDAV and CardDAV are the network protocols for
calendars and for contacts. The local side is a vdir, a directory that holds each event or
contact as one file. vdirsyncer makes the two equal, in both directions, the way `mbsync` does it
for mail.

It is how [khal](#port-khal)'s calendars and [khard](#port-khard)'s address books reach a server.

## Flags
- `--target` — Install into a directory you name. The first `pip3 install` uses it to put
  `expandvars` and `hatch-fancy-pypi-readme`, two build-time packages that are not ports, into
  `$SRC_ROOT/backends`, which `build.sh` then adds to `PYTHONPATH`, the list of directories Python
  searches for modules. They never go into the build root, where their files would belong to no
  package. `expandvars` is a build requirement of `frozenlist`, `propcache` and `yarl`; no
  member of the bundle names `hatch-fancy-pypi-readme` in its build requirements. See
  [The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).
- `aiohappyeyeballs` — The second `pip3 install` names the bundle's runtime members before `.`,
  the current directory, which holds vdirsyncer's own source: `aiohappyeyeballs`, `aiohttp`,
  `aiosignal`, `aiostream`, `frozenlist`, `multidict`, `propcache`, `tenacity` and `yarl`.
  Together they are vdirsyncer's asynchronous HTTP stack. Each is built from its source
  distribution, the archive of source code a Python project publishes, and installed into this
  package. That includes the C extensions of `aiohttp`, `frozenlist`, `multidict`, `propcache`
  and `yarl`. The modules vdirsyncer shares with other
  programs, such as `click-log` and `requests`, are `python3-*` ports in `depends`.

## Notes
Five of the bundled modules carry C, so the port compiles them. `frozenlist`, `propcache` and
`yarl` build through a PEP 517 backend shipped inside their own sdists, and that backend needs
`expandvars`. An sdist is a source distribution, and a PEP 517 backend is the code that builds an
installable package from one.

Two members are pinned in `pypackages`, which means the recipe names the exact version to
bundle. Each pin sits below an upper bound that another package declares: `multidict` below the
bound in `aiohttp`'s requirements, and `aiostream` below the bound in vdirsyncer's own. A version
bump that moves either bound must move its pin with it.

The manual page is built with `PYTHONPATH` pointing at the `site-packages` in `$PKG`, where
vdirsyncer and its bundle are installed.
