## About

openpyxl reads and writes Excel 2010 `.xlsx` and `.xlsm` workbooks from Python. In KDOS it is
there for [visidata](#port-visidata), which opens an `.xlsx` file only through openpyxl and
refuses the file when the module is missing. `sc-im` reads the format in C and does not use it.

## Notes

openpyxl has one dependency that is not a port, `et-xmlfile`. It comes from the vendor bundle,
a tarball that `ports/fetch` makes from `pypackages = et-xmlfile`. The bundle holds that one
source distribution, downloaded without its dependencies, plus the build backends `ports/fetch`
collects for each source in the bundle. A build backend is the tool that turns a Python source
tree into an installable package.

`et-xmlfile` and openpyxl are installed with `--no-deps --no-index` from `vendor/` alone, so pip
installs only the two packages named and never asks the online package index.
`--no-build-isolation` builds them with the setuptools of the build root; see
[The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).
