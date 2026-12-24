## About

KDeclarative is a set of QML modules for KDE's Qt Quick programs. QML is the language Qt uses to
describe a user interface, and a program imports a QML module by name. This port installs:

- `org.kde.kquickcontrols`, with the key sequence and colour pickers that settings pages use;
- `org.kde.kquickcontrolsaddons`;
- `org.kde.draganddrop`;
- the shader effects of `org.kde.graphicaleffects`;
- the calendar events plugin interface, through which the Plasma clock's calendar loads its
  holiday and PIM event sources.

Plasma's shell and System Settings pages import them, and so do [kwin](#port-kwin) and
[haruna](#port-haruna).

## Flags

- `-D BUILD_EXAMPLES=OFF` — Build and install none of the example programs. It is upstream's
  default, written out so the recipe states it.
- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the gettext catalogues under `po/`. A catalogue
  holds the program's messages in one other language, and `ki18n_install()` would compile each
  into a `.mo` file, the form gettext loads. The strings in the source are English, and the
  package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.

## Notes

The key sequence picker checks a new shortcut against the global ones through KGlobalAccel. The
configure requires KGlobalAccel on Linux, so [kglobalaccel](#port-kglobalaccel) is in `depends`.

The configure also looks up the QML module `org.kde.ki18n` with `ecm_find_qmlmodule(… REQUIRED)`.
[ki18n](#port-ki18n) installs that module.

The build compiles the graphical effects' shaders, the small programs a graphics card runs to draw
an effect, with `qsb` from [qt6-qtshadertools](#port-qt6-qtshadertools).
