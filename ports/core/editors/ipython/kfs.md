## About
An interactive Python shell. [python3-ipykernel](#port-python3-ipykernel), [spyder](#port-spyder) and
[jupyterlab](#port-jupyterlab) are built on it.

## Notes
- `build.sh` names each package it installs from the bundle. When a new IPython adds a dependency,
  add its name to the list: the build passes without it, and `ipython` stops at its import.
- Pygments, psutil and wcwidth are ports. Do not install the bundle's copies, or two packages own
  one path.
