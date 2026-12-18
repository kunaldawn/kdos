## About

VisiData is a spreadsheet that runs in a terminal. Its command, `vd`, opens a CSV, TSV, JSON,
Excel, SQLite, HTML or YAML file, or a URL, as a sheet that you sort, filter, pivot, chart and edit
from the keyboard. In KDOS it is the terminal program a `.csv` file can open in, beside LibreOffice
Calc.

## Flags

- `--ignore-installed` — Tells pip, Python's package installer, to write the packages into `$PKG`
  even when a copy is already in the build root. Without it pip would uninstall that copy from the
  root first (see
  [The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys)).
- `--no-deps`, `--no-index`, `--find-links=vendor` — Installs exactly the two named things,
  `standard-mailcap` and VisiData itself, from the vendor directory alone. pip resolves no
  dependencies and reaches no package index, so the build needs no network.

## Notes

The vendor bundle, `visidata-vendor-<version>.tar.xz`, holds the Python packages the build needs,
so that nothing is downloaded while building. `ports/fetch` makes it from the source distribution's
own metadata, as source distributions with their build requirements, and the recipe pins it by its
`sha256` (see [Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

`pyrequirements = no` in the recipe is what keeps the bundle small. VisiData's `requirements.txt`
is the optional loader set, and it reaches pandas, scipy and a Fortran compiler. Its
`install_requires`, the list of what it needs to run, is python-dateutil, with `standard-mailcap`
on Python 3.13 and later (see
[The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys)).

`standard-mailcap` is the one run-time module the package takes from the bundle. VisiData's
`sysopen-mailcap` commands, which open a file in the program its mailcap entry names, import
`mailcap`. Python 3.13 removed that module from the standard library, and it is not a port.

The other libraries are ports and come in through `depends`:

- python-dateutil, for the date column type;
- lxml, for HTML and XML;
- openpyxl, for xlsx;
- PyYAML;
- requests, for a URL as a source.

VisiData imports each loader's library only when that format is opened, so a missing one costs
only that format.

`build.sh` replaces the desktop entry upstream installs, `visidata.desktop`, with one of the same
name. A desktop entry is the file that gives a program its row in the application menu. The
replacement has the same `Exec`, an icon the shipped icon theme carries, and the `text/csv` MIME
type upstream leaves off. Keeping the name keeps one menu row for the program.
