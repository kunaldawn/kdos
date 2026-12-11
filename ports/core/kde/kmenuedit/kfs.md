## About

KMenuEdit is the editor for the application menu that Kickoff, KRunner and the other launchers
show. With it you add, hide and move entries and categories, and give an entry a global shortcut.

It writes your changes as a menu file, `applications-kmenuedit.menu` under `~/.config/menus`, and
as desktop entries under `~/.local/share/applications`. A desktop entry is the small file that
describes one application to the launchers.

The system menu it starts from is named for the session's `XDG_MENU_PREFIX`, which
`startplasma-wayland` from [plasma-workspace](#port-plasma-workspace) sets to `plasma-`. That
makes it `/etc/xdg/menus/plasma-applications.menu`, and this file merges your menu file in.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compiles none of the interface translation catalogues in `po/`.
  kpkg removes every non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-Wno-dev` — Silences the CMake warnings that are meant for the project's own developers.

## Notes

The handbook is built by default. Because of it, the configure, the step where CMake checks that
everything the build needs is present, requires [kdoctools](#port-kdoctools).
