## About
KAppTemplate starts a new KDE or Qt project from a template: a widgets or Kirigami application, a
plasmoid, a KParts component and others.

## Notes
Keep [kitemmodels](#port-kitemmodels) and [qqc2-desktop-style](#port-qqc2-desktop-style) in `depends`.
The program loads both when it runs, and configure checks for neither.
