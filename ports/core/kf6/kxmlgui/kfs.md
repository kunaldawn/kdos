## About

KXMLGUI is the KDE library that builds an application's menus and toolbars. The application
describes its actions in an XML file, and KXMLGUI turns that description into the menus and
toolbars, so a user can rearrange them. It also supplies:

- `KMainWindow` and `KXmlGuiWindow`, the main window classes;
- the shortcut editor;
- the "About" and bug report dialogs;
- the toolbar editor.

Many KDE applications with a main window link it, and [kparts](#port-kparts) is built on it.

## Flags

- `-D FORCE_DISABLE_KGLOBALACCEL=OFF` — Keep support for global shortcuts, which comes from
  [kglobalaccel](#port-kglobalaccel). This is upstream's default. With the switch off, the
  configure step (where CMake checks that everything the build needs is present) requires
  `KF6GlobalAccel`. A missing kglobalaccel then stops the build with an error instead of
  producing a library without global shortcuts.
- `-D BUILD_PYTHON_BINDINGS=OFF` — Build no Python bindings, the glue that lets a Python program
  use the library. Upstream's default is on, and the configure then requires Shiboken6 and
  PySide6, which this port's `depends` does not name.
- `-D BUILD_DESIGNERPLUGIN=OFF` — Build no Qt Designer plugin for the widgets, which upstream
  builds by default.
- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the gettext catalogues under `po/`. A catalogue
  holds the program's messages translated into one language, and `ki18n_install()` would compile
  each into a `.mo` file. The strings in the source are English, and the package-wide
  English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.
