## About
VisiData is a spreadsheet for the terminal. `vd` opens CSV, TSV, JSON, Excel, SQLite and other tables to
sort, filter, pivot and chart.

## Notes
Keep `pyrequirements = no`. `requirements.txt` is the set of optional loaders, and it brings in pandas,
scipy and a Fortran compiler.

`standard-mailcap` comes from the bundle because Python has no `mailcap` module from 3.13 on.

VisiData imports a loader's library only when it opens that format, so a missing one shows only then.

`build.sh` writes the desktop entry over upstream's, which claims no `text/csv`.
