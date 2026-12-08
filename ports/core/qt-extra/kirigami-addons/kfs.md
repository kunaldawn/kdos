## About

Kirigami Addons is KDE's library of ready-made [Kirigami](#port-kirigami) components for
convergent Qt Quick applications, meaning applications whose one interface adapts to both a
desktop and a phone. It provides:

- form cards for settings pages,
- date and time pickers,
- dialogs and delegates,
- table and tree views,
- settings and about pages,
- onboarding pages,
- application actions.

It is a QML module with a small C++ part. It is released on its own schedule rather than with
KDE Frameworks or Gear.

The Kirigami applications of KDE Gear and Plasma import it at run time. When it is missing, an
application whose `depends` names it therefore fails when it loads its QML, not at build time.

## Flags

- `-D KDE_INSTALL_USE_QT_SYS_PATHS=ON`, `-D KDE_INSTALL_LIBDIR=lib` — Set the install layout
  that every KDE application here shares (see
  [A graphical application](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application)).
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D BUILD_EXAMPLES=OFF` — Builds none of the example applications. This is upstream's
  default.
