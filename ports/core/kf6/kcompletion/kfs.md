## About

KCompletion supplies text completion for Qt programs: as you type into a field, the program
offers ways to finish the text. It has two parts. The `KCompletion` matcher offers completions
from a list of strings. The line edit and combo box widgets (`KLineEdit`, `KComboBox`,
`KHistoryComboBox`) use that matcher.

In KDOS, [kio](#port-kio)'s file dialogs and [ktextwidgets](#port-ktextwidgets) build on it.

## Flags

- `-D BUILD_DESIGNERPLUGIN=OFF` — Builds no plugin that would offer these widgets in Qt Designer,
  Qt's graphical editor for laying out windows. Upstream builds one by default, and the configure
  step then requires Qt's `UiPlugin` module from [qt6-qttools](#port-qt6-qttools), which this
  port's `depends` does not name.
- `-D KF_SKIP_PO_PROCESSING=ON` — Leaves the translations unbuilt. The Qt translation catalogues
  under `poqm/` hold the library's messages in other languages, and
  `ecm_install_po_files_as_qm()` would compile each one into a `.qm` file. The strings in the
  source are English, and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.
