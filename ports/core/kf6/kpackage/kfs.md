## About

KPackage installs, finds and loads packages of non-binary data. Such a package is a directory of
QML, images and scripts, with a `metadata.json` file that names its type. These parts of the
desktop are packages of this kind:

- Plasma's widgets, wallpapers, global themes, look-and-feel and splash screens;
- KWin's scripts and effects in QML;
- the Qt Quick settings pages.

The `kpackagetool6` command installs, upgrades, lists and removes them, either system-wide or
under `~/.local/share` for one user. [knewstuff](#port-knewstuff) installs store content of these
kinds through KPackage, and Plasma's shell and [kwin](#port-kwin) load their packages with it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the gettext catalogues under `po/`. A catalogue
  holds the program's messages in one other language, and `ki18n_install()` would compile each
  into a `.mo` file. The strings in the source are English, and the package-wide English-only
  rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language. The switch does not reach
  `kdoctools_install()`, which still builds the translated manual pages of `kpackagetool6`; the
  same rule removes them from the package.

## Notes

[kdoctools](#port-kdoctools) builds the manual page of `kpackagetool6`. Upstream treats it as
optional; this port names it in `depends`.
