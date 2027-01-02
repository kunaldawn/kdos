## About

[git-cola]{.idx} is a window for staging, committing and reviewing changes, and `git-dag` draws the
history. Both run [git](#port-git), on [PyQt6](#port-python3-pyqt6) through
[QtPy](#port-python3-qtpy).

## Flags

- `SETUPTOOLS_SCM_PRETEND_VERSION` — Gives the package the recipe's version; the archive has no git
  repository to ask.

## Notes

- The bundle is for `polib`, the one run-time module that is not a port. The setuptools in it is not
  used, because the build runs without isolation.
- `pip` installs no desktop entry or manual page, so `build.sh` does. Both programs have the app id
  `git-cola`, which is therefore the `StartupWMClass` of both entries.
- Leave out upstream's `git-cola-folder-handler.desktop`: it claims `inode/directory`, the file
  manager's type.
