## About
kde-dev-scripts is KDE's collection of scripts for work on KDE code: include fixers, class renamers
and message extractors. Nothing is compiled.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6=ON` — Without [kdoctools](#port-kdoctools) the manual pages would be
  dropped.

## Notes
- **`kde-systemsettings-tree.py` is removed**, because it is Python 2.
- **The CVS and Subversion scripts do not run.** Neither tool is a port, nor is `uncrustify`.
