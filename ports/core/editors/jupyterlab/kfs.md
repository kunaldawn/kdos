## About

JupyterLab and the Jupyter Notebook are computational notebooks: documents that mix text with
cells of code you can run. A local server, started with `jupyter-lab` or `jupyter-notebook`, runs
the code cells through a kernel such as [python3-ipykernel](#port-python3-ipykernel) and serves
the documents to the web browser. A kernel is the process that runs the code for one language.

The port installs both front ends and the server packages they share, from one
[vendor bundle](../../../../docs/kdos/06-reference/glossary.md#vendor-bundle).

## Flags

- `HATCH_JUPYTER_BUILDER_SKIP_NPM=1` — Keeps every `hatch-jupyter-builder` build hook from running
  npm, the JavaScript package manager. The release archives carry their web front ends already
  built (`jupyterlab/static`, `notebook/static`, `jupyter_server/static`), and the build has no
  network. A hook's `ensured-targets` are still checked, so a missing built file fails the build.
- `ARGON2_CFFI_USE_SYSTEM=1` — Builds `argon2-cffi-bindings` against the [argon2](#port-argon2)
  port instead of compiling the copy of libargon2 in its source.

## Notes

The recipe sets `vendoring = python` with an explicit `pypackages` list. The bundle holds the
source distributions of every Python package the two front ends need that is not a port of its
own, plus the build requirements of each. `build.sh` installs that list from the bundle with
`--no-deps`, so pip installs only the packages named (see
[The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys)).
A package listed here is owned by this port. A module that another program also imports therefore
belongs in a `python3-*` port that both name in `depends`, and not in this bundle.

Two build backends in the bundle, `hatch-fancy-pypi-readme` and `pdm-backend`, are not ports. A
build backend is the tool that turns a Python package's source into something pip can install.
`pypackages` names the two itself. `ports/fetch` gathers build requirements in one pip resolution
per round, and babel's `hatchling~=1.27.0` beside platformdirs' `hatchling>=1.29` makes that round
fail, which would leave both out. `build.sh` installs them into `$SRC_ROOT/backends`, which is put
on `PYTHONPATH` for this build only, so nothing outside the package is written.

pip writes the server's configuration under `/usr/etc/jupyter`, which `build.sh` moves to
`/etc/jupyter`. Beside it, `jupyter_server_config.d/kdos-offline.json` sets three defaults that
otherwise reach the network:

- the extension manager is `readonly` instead of installing from PyPI;
- `news_url` is null, so no announcements feed is fetched;
- the update check is `jupyterlab.NeverCheckForUpdate`.

Both icons are upstream's SVGs, installed by pip into the `hicolor` scalable directory. Both
upstream menu entries start a server in a terminal and open it in the web browser. The Notebook
entry is replaced with one that claims no file types, so only JupyterLab opens notebook files.
