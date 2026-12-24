## About

KCachegrind helps you find where a program spends its effort. It visualises profiles, the records
of a program's run that Valgrind's Callgrind and Cachegrind tools write. It shows:

- costs per function,
- callers and callees,
- a call graph,
- a treemap,
- source and assembly annotated with the cost of each line.

It reads any file in the Callgrind format, so the converters it installs open OProfile, Perl and
memprof profiles too.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes [kdoctools](#port-kdoctools) a
  requirement, so the configure stops without it. Upstream finds it as optional and drops the
  handbook without one.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the translations in `po/` and `poqm/`. kpkg's
  English-only rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
  With it, ECM's `ecm_install_po_files_as_qm()` skips every `poqm/` catalogue before it looks for
  Qt's `lconvert`, so qt6-qttools is not a build dependency.
- `-Wno-dev` — Turns off the warnings CMake prints for the project's own developers.

## Patches

A desktop entry is the `.desktop` file that puts a program in the menu, and its `StartupWMClass`
key tells the task manager which windows belong to it. Upstream sets that key to `kcachegrind`.
The program, however, sets its desktop file name to `org.kde.kcachegrind`, and the window's
Wayland app_id, the name the window reports for itself, follows it. `app-id.patch` sets the class
to the app_id so the task manager matches the window to its entry.

## Notes

`build.sh` removes two of the converters the install puts in `/usr/bin`:

- `hotshot2calltree` is Python 2 (a `print` statement and Python 2's `hotshot` module), so no
  Python here can run it.
- `pprof2calltree` is PHP, which is not a port.

The three that stay, `op2calltree`, `dprof2calltree` and `memprof2calltree`, are Perl, so
[perl](#port-perl) is in `depends` for run time.

The call graph view runs `dot` from [graphviz](#port-graphviz), and the profiles come from
[valgrind](#port-valgrind). Both are in `depends` for run time only. `qcachegrind`, the Qt-only
build of the same viewer, is compiled with the rest and not installed.
