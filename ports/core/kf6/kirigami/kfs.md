## About

Kirigami is KDE's set of Qt Quick components for applications that run on a desktop and on a
phone: pages, drawers, cards, the page row and the toolbar. Qt Quick is the part of Qt for
interfaces written in the QML language. Kirigami is a QML module, `org.kde.kirigami`, and a
Kirigami application draws its whole window with it.

In KDOS, [knewstuff](#port-knewstuff)'s Qt Quick dialogs need it at run time, and
[kcmutils](#port-kcmutils) requires it at build time.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the Qt translation catalogues under `poqm/`, the
  files that hold the translations. Without the switch, `ecm_install_po_files_as_qm()` would
  compile them into `.qm` files. KDOS passes it because the strings in the source are English,
  and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.

## Notes

The components' shadows and rounded corners are drawn by shaders, small programs that run on the
graphics hardware. The build compiles them with `qsb` from
[qt6-qtshadertools](#port-qt6-qtshadertools). Without it the configure step stops.

The configure step looks for OpenMP, a way for a compiler to spread a loop over several threads.
It is optional upstream, and the build finds GCC's `libgomp` from [gcc](#port-gcc).
`Kirigami.ImageColors` then spreads the palette it computes from an image over several threads.
