## About
JupyterLab and the classic Jupyter Notebook, with the server packages they share. Each starts a local
server and opens in the web browser. [python3-ipykernel](#port-python3-ipykernel) runs the Python
cells.

## Flags
- `HATCH_JUPYTER_BUILDER_SKIP_NPM=1` — Do not run npm. The release carries the web front ends already
  built.
- `ARGON2_CFFI_USE_SYSTEM=1` — Use the [argon2](#port-argon2) port, not the copy in the source.

## Notes
- `build.sh` names each package it installs from the bundle. A module that another program imports
  too belongs in a `python3-*` port, not here.
- `pypackages` must name `hatch-fancy-pypi-readme` and `pdm-backend`. `ports/fetch` resolves all build
  requirements together, and babel's and platformdirs' ranges for hatchling exclude each other, so
  the two would be missing from the bundle.
- pip installs the configuration in `/usr/etc/jupyter`, which the lint refuses; `build.sh` moves it to
  `/etc/jupyter`.
- `kdos-offline.json` stops the extension manager, the news feed and the update check from using the
  network.
- The Notebook's menu entry is rewritten to claim no file types, so JupyterLab alone opens notebooks.
