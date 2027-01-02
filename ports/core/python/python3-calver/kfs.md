## About

calver gives a setuptools project a date as its version.
[python3-trove-classifiers](#port-python3-trove-classifiers) builds with it.

## Notes

The version comes from `PKG-INFO` when the source has one, as an archive from PyPI does. A source
from a forge has none, and the port would get the date in `SOURCE_DATE_EPOCH`.
