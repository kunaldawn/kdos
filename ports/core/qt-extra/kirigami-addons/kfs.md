## About

Kirigami Addons is KDE's library of ready-made [Kirigami](#port-kirigami) components for
convergent Qt Quick applications: form cards for settings pages, date and time pickers, dialogs,
delegates, table and tree views, settings and about pages, onboarding pages and application
actions. It is a QML module with a small C++ part, released on its own schedule rather than with
KDE Frameworks or Gear. The Kirigami applications of KDE Gear and Plasma import it at run time, so
an application whose `depends` names it fails to load its QML when it is missing rather than at
build time.

## Flags

- `-D KDE_INSTALL_USE_QT_SYS_PATHS=ON`, `-D KDE_INSTALL_LIBDIR=lib` — The install layout every
  KDE application here shares (see
  [A graphical application](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application)).
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D BUILD_EXAMPLES=OFF` — Build none of the example applications; upstream's default.
