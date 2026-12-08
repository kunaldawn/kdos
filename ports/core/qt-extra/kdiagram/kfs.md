## About

KDiagram is a pair of Qt widget libraries that draw data as pictures. KChart draws bar, line,
pie, polar, stock and ternary charts with legends and axes. KGantt draws Gantt diagrams, which
show tasks as bars along a timeline, with constraints between tasks.

KOrganizer's event views and incidence editor draw their charts with it, as do Massif Visualizer
and Calligra. The libraries are `libKChart6` and `libKGantt6`.

The recipe takes the 3.0.1 release from its own `3.0.1/` directory under `stable/kdiagram/` on
KDE's download server. The `kdiagram-2.7.90.tar.xz` at the top of `stable/kdiagram/` is an old
beta, not the current release.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the Qt translation catalogues under `poqm/`.
  Without it, `ecm_install_po_files_as_qm()` would compile them into `.qm` files, and the
  package-wide English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D BUILD_QCH=OFF` — Builds no API documentation in Qt Help format. That documentation needs
  Doxygen and Qt's help generator. Off is upstream's default too; the recipe names it.

## Notes

Upstream builds the examples together with the tests, so `BUILD_TESTING=OFF` leaves them out.
The examples include the only use of Qt SQL.

The charts print through Qt Print Support in [qt6-qtbase](#port-qt6-qtbase) and read SVG
through [qt6-qtsvg](#port-qt6-qtsvg).
