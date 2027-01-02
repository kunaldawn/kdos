## About

KItemModels holds proxy models that reshape the data behind a list or tree view: flattened trees,
extra columns, checkable rows. Plasma's task manager, System Settings,
[kdeconnect](#port-kdeconnect) and [gwenview](#port-gwenview) use it.

## Notes

Without [qt6-qtdeclarative](#port-qt6-qtdeclarative), the configure leaves out the QML module and
prints nothing. Keep it in `depends`.
