## About

kde-dev-scripts is the KDE project's collection of scripts for people who work on KDE code. It
holds:

- include and moc-include fixers (`fixkdeincludes`, `includemocs`, `addmocincludes`);
- `extractrc` and `extractattr` for message extraction;
- `kde_generate_export_header`;
- class renaming and copying helpers;
- `uncrustify` configurations for KDE's code style;
- a set of CVS and Subversion helpers.

Nothing is compiled.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6=ON` — Makes the `find_package(KF6 … COMPONENTS DocTools)`
  call required, so [kdoctools](#port-kdoctools) is a requirement and the configure stops without
  it. Upstream looks for it as optional and builds the manual pages of the scripts only when it is found.
- `-D KF_SKIP_PO_PROCESSING=ON` — Passed as every KDE recipe passes it. The module calls no
  `ki18n_install()`. Its `po/` holds translated manual pages, which `kdoctools_install(po)` builds
  and kpkg's language rule removes (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Turns off the warnings CMake prints for the project's own developers.

## Notes

`build.sh` removes `kde-systemsettings-tree.py` from `/usr/bin`. It is Python 2 (a `print`
statement) and no Python here can run it.

The rest need an interpreter at run time, and each is in `depends` for that reason:

- the other Python scripts run under [python3](#port-python3);
- the shell scripts run under sh and [bash](#port-bash);
- the Perl ones run under [perl](#port-perl).

Several of the scripts drive [git](#port-git), which is in `depends` for run time too.

25 of the 63 programs the module installs drive CVS or Subversion (`cvs*`, `svn*`, `colorsvn`,
`create_cvsignore`, `create_svnignore`, `noncvslist`, `nonsvnlist`), and `uncrustify-kf5` runs
uncrustify. None of those three tools is a port, so those scripts stop with the tool not found.
They are installed as upstream lists them.
