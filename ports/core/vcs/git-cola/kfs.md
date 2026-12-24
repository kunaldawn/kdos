## About
[git-cola]{.idx} is a Git GUI, a graphical program for staging, committing, branching and
reviewing changes. `git-dag`, installed with it, draws a repository's history as a graph. Both
run the [git](#port-git) command for every operation.

They are Python programs on Qt, the toolkit that draws their windows. They reach Qt through
[QtPy](#port-python3-qtpy), which loads whichever Qt binding it finds. A binding is the library
that lets Python code call Qt, and the one the recipe depends on is [PyQt6](#port-python3-pyqt6).

## Flags
- `SETUPTOOLS_SCM_PRETEND_VERSION` — setuptools_scm, the setuptools plug-in that works out a
  Python package's version, takes the version from this variable instead of working it out from Git
  metadata or the source distribution's `PKG-INFO`. It is set to the recipe's `$version`, so the
  installed package reports the release the recipe names.

## Notes
- **The vendor bundle** carries one run-time module, `polib`, which `pyproject.toml` requires and
  which is not a port. `cola/i18n.py` imports it to read git-cola's translation catalogues, and
  falls back to its own copy, `cola/polib.py`, when it is missing. The rest of the bundle is
  setuptools, setuptools_scm and the packages they are built with. That is the
  build-requirement chain `ports/fetch` collects from each `pyproject.toml`. `build.sh` passes
  `--no-build-isolation`, so pip builds polib and git-cola with the
  [setuptools](#port-python3-setuptools) and [setuptools-scm](#port-python3-setuptools-scm)
  ports in `depends` and installs none of those archives. `extras/` holds the `sphinxtogithub`
  Sphinx extension and the licences of polib and QtPy, and is not installed.
- **The manual pages** for `git-cola` and `git-dag` are built from the Sphinx sources in `docs/`
  with [python3-sphinx](#port-python3-sphinx). `docs/conf.py` puts `extras/` on `sys.path`, the
  list of directories Python searches for modules, because the `sphinxtogithub` extension it
  loads lives there.
- **The menu icon.** Upstream ships `git-cola.svg` only. `build.sh` installs it as the `hicolor`
  scalable icon.
- **The menu entries are written by `build.sh`.** A menu entry is a `.desktop` file. Upstream
  installs its `.desktop` files from its Makefile, not from the Python package that `pip`
  builds. Both programs set the desktop file name, and so the Wayland app_id (the name a window
  reports to the desktop), to `git-cola`. That is why `git-cola` is the `StartupWMClass` of both
  entries. Upstream's third entry, `git-cola-folder-handler.desktop`, is left out because it
  claims `inode/directory`, the file manager's type.
