## About

python-xlib lets Python talk to an X server, which here is Xwayland. [linuxcnc](#port-linuxcnc) needs it.

## Patches

- `no-pkg-resources.patch` — drops the check of setuptools' version, which imports `pkg_resources`; the tree's setuptools has none, and `setup.py` stops.
