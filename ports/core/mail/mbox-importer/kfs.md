## About

MBoxImporter is a program that copies the messages of one mbox file into an Akonadi mail folder
you pick. An mbox file holds all the messages of one mail folder in a single file. Akonadi is
the KDE service that stores mail for the PIM programs.

It does the work through two other ports: the mbox filter of [mailimporter](#port-mailimporter)
and the folder chooser of [mailcommon](#port-mailcommon).

You reach it from a file manager's Open With menu on an mbox file. [kmail](#port-kmail)'s own
import menu runs [akonadi-import-wizard](#port-akonadi-import-wizard) instead.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — compile none of the translation catalogues in `po/`. A
  catalogue is a file that holds the program's interface text in one language. kpkg removes every
  non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D USE_MOLD_LINKER=OFF` — Link with the toolchain's own linker. Upstream's default switches to
  `mold` whenever one is installed, so the linker would depend on what happened to be present in the
  build root.

## Notes

[kiconthemes](#port-kiconthemes) is in `depends` although upstream's build files treat it as
optional. Upstream finds it with `QUIET` and no `REQUIRED`, then links `KF6::IconThemes`
unconditionally for `KIconTheme::initTheme()`, so a missing kiconthemes fails the generate step.

The port installs one desktop entry, the file that tells the desktop about a program:
`org.kde.mboximporter.desktop`.

- It is `NoDisplay=true`, which keeps it out of the application menus, and it claims the file
  type `application/mbox`.
  [kmail](#port-kmail)'s `kmail_view.desktop` claims that type too, and `mimeapps.list` chooses
  which of the two opens an mbox file.
- It names the icon `kmail`, which [breeze-icons](#port-breeze-icons) draws. breeze-icons is in
  `depends` for run time only.
- The program sets `org.kde.mboximporter` as its desktop file name, so its window matches the
  entry.
