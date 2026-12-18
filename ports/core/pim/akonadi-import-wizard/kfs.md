## About

The Import Wizard moves another mail client's data into KDE PIM, the KDE mail, contacts and
calendar applications. It carries over mail folders, accounts and identities, filters, address
books, calendars and settings. It finds the other client's profile on its own, or you point it
at a folder by hand.

Its own plugins read Thunderbird, Icedove, SeaMonkey, Evolution 3, Claws Mail, Sylpheed, Balsa
and Trojitá. [kdepim-addons](#port-kdepim-addons) adds more through the `KPim6ImportWizard`
library this port installs. [kmail](#port-kmail) offers the wizard on first start and under its
Tools menu.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — compiles none of the translation catalogues in `po/`, the files
  that hold the interface text in other languages. kpkg, the KDOS package manager, removes every
  non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — makes [kdoctools](#port-kdoctools) a hard
  requirement. The handbook is built only when kdoctools is found. With the flag, a missing
  kdoctools stops the configure step, where CMake checks what is installed, instead of
  dropping the handbook.

## Notes

Imported account passwords go through [qtkeychain](#port-qtkeychain) to the Secret Service, the
desktop's password store. Upstream's CMake code finds qtkeychain without `REQUIRED` but marks it
`TYPE REQUIRED`, and the feature summary stops the configure step when it is missing.

The Wayland app id, the name a window reports so the desktop can match it to a menu entry, is
`org.kde.akonadiimportwizard`. `main.cpp` sets it as the desktop file name. It is also the name
of the entry upstream installs, which carries no `StartupWMClass`, so the task manager matches
the window to the entry with no change.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`, which installs the interface translations.
`kdoctools_install()` still builds the handbook in every translated language. kpkg's language
rule then removes `/usr/share/doc/HTML/<lang>/` from the package.
