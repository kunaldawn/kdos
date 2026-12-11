## About

KAppTemplate starts a new KDE or Qt project for you from a template. The templates include a KDE
Frameworks widgets application, a Kirigami application, a plasmoid (a Plasma widget), a KParts
component and others. It asks for the project's name and location and writes the source tree,
with its CMake files, ready to build.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations in `po/`. kpkg's
  English-only rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Turns off the warnings CMake prints for the project's own developers.

## Patches

A desktop entry is the `.desktop` file that puts a program in the menu. Its `StartupWMClass` key
tells the task manager which windows belong to it. Upstream sets that key to `kapptemplate`, but
the window's Wayland app_id, the name the window reports for itself, is `org.kde.kapptemplate`.
That is the desktop file name KAboutData derives from the `apps.kde.org` home page and the
component name. `app-id.patch` sets the class to the app_id so the task manager matches the
window to its entry.

## Notes

The window is built with [Kirigami](../../../../docs/kdos/06-reference/glossary.md#kirigami). It
uses three more ports, all needed only at run time:

- [kirigami-addons](#port-kirigami-addons), from which it imports
  `org.kde.kirigamiaddons.formcard`, `.treeview` and `.delegates`;
- [kitemmodels](#port-kitemmodels), from which it imports `org.kde.kitemmodels`;
- [qqc2-desktop-style](#port-qqc2-desktop-style), which provides the `org.kde.desktop` Qt Quick
  Controls style the program asks for. The program names Fusion as the style to fall back to.

A generated project is built with cmake, extra-cmake-modules and a compiler, and a plasmoid
template needs libplasma. The program itself runs none of these.

The templates are packed into archives at build time by ECM's `KDEPackageAppTemplates`.
`kdoctools_install(po)` still builds the handbook in every translated language. kpkg's language
rule then removes `/usr/share/doc/HTML/<lang>/` from the package.
