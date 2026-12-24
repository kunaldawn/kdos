## About

[Tryton]{.idx} is the GTK 3 desktop client of the Tryton business platform. Tryton is an ERP, the
software a business runs its accounting, stock, sales and the rest on, and it is the ERP that GNU
Health runs on. The data is served by a Tryton server elsewhere; this port is the client alone.

The recipe follows the long-term series that GNU Health runs on, held by `series = 7.0`. A client
speaks only to a server of its own series.

## Flags

- `--ignore-installed` — pip, Python's package installer, installs the named packages into `$PKG`
  even when the build root already has them. Without the flag it reports the requirement as
  satisfied and installs nothing.
- `--no-deps`, `--no-index`, `--find-links=vendor`, `--no-build-isolation` — Together these make
  the offline Python install. Nothing is resolved or downloaded, and the one bundled package comes
  from `vendor/`. The build backends, the tools that turn a Python source tree into an
  installable package, are the ones in the build root: setuptools for the client, and hatchling
  with [python3-hatch-tryton](#port-python3-hatch-tryton), its Tryton plugin, for GooCalendar.

## Notes

`ports/fetch` makes the vendor bundle from the recipe's `pypackages` line, which names
GooCalendar alone. GooCalendar is the widget of the client's calendar view. Nothing else in the
tree imports it and it is not a port, so it is installed into this package beside the client.
The bundle also holds the build tools the fetch downloaded with it. `build.sh` installs only
`goocalendar` from the bundle, and the client itself from the source tree. See
[The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).

`build.sh` deletes every interface translation under `tryton/data/locale` from the package,
except the template `tryton.pot`. It installs upstream's SVG logo as the `hicolor` scalable icon
and writes the desktop entry, which registers the `tryton://` URL scheme.

A Wayland app id is the name a window gives the desktop so that it can be matched to a desktop
entry. The login dialog's app id is the program name, `tryton`, which the entry's
`StartupWMClass` names. After login the client registers a GtkApplication whose id names the
server, `org.tryton.Tryton-<major><minor>._<md5 of host:port/database>`. The main window carries
that id, and no `StartupWMClass` can name it.
