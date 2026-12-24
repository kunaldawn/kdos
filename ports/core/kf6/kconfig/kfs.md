## About

KConfig is KDE's configuration system: the library a KDE program uses to remember its settings
between runs. It provides:

- `KConfig` and `KSharedConfig` read and write the INI-style files under `~/.config` and the
  `$XDG_CONFIG_DIRS` directories, `/etc/xdg` among them, with cascading from system to user files:
  a value in a user file overrides the same key in a system file.
- `kconfig_compiler_kf6` generates typed settings classes from an XML description at build time.
- `kreadconfig6` and `kwriteconfig6` read and write a key from the shell.

`~/.config/kdeglobals` is read through it. That is the file KDE programs share their settings in,
and the one a colour scheme is applied to, by System Settings or by `kdos theme` (see
[A graphical application](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application)).

Nearly every KDE port in the tree depends on it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Leaves the translations unbuilt. The Qt translation catalogues
  under `poqm/` hold the library's messages in other languages, and
  `ecm_install_po_files_as_qm()` would compile each one into a `.qm` file. The strings in the
  source are English, and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.

## Notes

[qt6-qtdeclarative](#port-qt6-qtdeclarative) is in `depends` because of the QML module
`org.kde.config`. The module is controlled by `KCONFIG_USE_QML`, which is on by default, and it
requires Qt Qml and Qt Quick.
