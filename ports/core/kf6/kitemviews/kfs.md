## About

KItemViews adds to Qt's item views, the widgets that show a list, table or tree. It provides a
search line that filters a list or tree as you type (`KTreeWidgetSearchLine`,
`KListWidgetSearchLine`), a categorised list view and its drawer. [kio](#port-kio),
[kxmlgui](#port-kxmlgui) and many KDE applications link it.

## Flags

- `-D BUILD_DESIGNERPLUGIN=OFF` — Build no plugin that shows the widgets in Qt Designer, Qt's
  graphical form editor. Upstream builds one by default.
- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the Qt translation catalogues under `poqm/`, the
  files that hold the translations. Without the switch, `ecm_install_po_files_as_qm()` would
  compile them into `.qm` files. KDOS passes it because the strings in the source are English,
  and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.
