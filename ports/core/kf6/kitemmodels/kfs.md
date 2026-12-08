## About

KItemModels is the KDE Frameworks set of proxy models over Qt's item models. In Qt, an item model
holds the data that a list, table or tree view shows. A proxy model sits between a model and a
view and presents the data in another shape. The set covers:

- flattening a tree (`KDescendantsProxyModel`);
- extra or rearranged columns;
- checkable rows;
- selections that follow another view's (`KSelectionProxyModel`, `KLinkItemSelectionModel`);
- a breadcrumb selection.

Its QML module, `org.kde.kitemmodels`, offers the same models and a sort-and-filter proxy to Qt
Quick programs. Plasma's task manager and System Settings, [kdeconnect](#port-kdeconnect),
[gwenview](#port-gwenview) and the PIM applications are built on it.

## Notes

The library needs nothing beyond Qt Core. The QML module is built only when the configure step
finds Qt Qml. Upstream looks for Qt Qml as optional and prints no message when it is missing.
[qt6-qtdeclarative](#port-qt6-qtdeclarative) is in `depends`, so the module is always built.

The source carries no translations, so the recipe has no `KF_SKIP_PO_PROCESSING`.
