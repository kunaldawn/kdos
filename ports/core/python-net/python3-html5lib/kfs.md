## About

[html5lib]{.idx} parses HTML as a browser does. [qt6-qtwebengine](#port-qt6-qtwebengine)'s build
imports it, and [calibre](#port-calibre) depends on it.

## Patches

- `html5lib-setuptools-82.patch` — Makes `pkg_resources` optional in `setup.py`; [python3-setuptools](#port-python3-setuptools) does not install it.

## Notes

The patch holds only while setuptools has no `pkg_resources`. With one that has it, `setup.py` stops
with a `NameError`.
