## About

Kompare shows the differences between two files or two folders side by side, with each change
linked between the panes. It can also read a diff or patch, a text file that lists the changes
between two versions. You can apply hunks, the separate blocks of change, to the destination or
remove them from it one at a time, and save a patch. Its comparison view is also a KParts
component, a part that other programs embed.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`, which kpkg's
  English-only rule would remove from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Silences CMake's warnings meant for the project's own developers.

## Patches

The desktop entry's `StartupWMClass` is upstream's `kompare`, but the window's Wayland app_id, the
name the window reports to the desktop, is `org.kde.kompare`. That is the desktop file name that
KAboutData derives from the `apps.kde.org` home page and the component name. `app-id.patch` sets
the class to the app_id so the task manager matches the window to its entry.

## Notes

Parsing diffs and comparing files is the work of [libkomparediff2](#port-libkomparediff2), which
Kompare requires at 6.0 or later. The two move to a new release together. Kompare installs two
shared libraries of its own, `libkomparedialogpages` and `libkompareinterface`, which its part and
its application share.

`kdoctools_install(po)` still builds the handbook in every translated language. kpkg's language
rule removes `/usr/share/doc/HTML/<lang>/` from the package.
