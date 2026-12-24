## About

KTuberling, "Potato Guy", is a picture-stamping game for young children. The child drags objects
from a tray onto a playground: a potato, a pizzeria, the Moon, a train valley or one of six more.
Each object says its name as it lands. A finished picture can be saved, reopened or printed. It is
a Qt 6 and KDE Frameworks application built on [libkdegames](#port-libkdegames).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, the files that hold
  the program's text in other languages. The English-only rule that applies to every package would
  remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The spoken object names are recorded sound files. They sit in one directory per language under
`/usr/share/ktuberling/sounds`, and the Speech menu chooses among them. They are data the program
plays, not message catalogues, so the language rule keeps all of them. They are most of the
package's size. They play through [qt6-qtmultimedia](#port-qt6-qtmultimedia).

The desktop entry opens saved pictures. Their file type is `application/x-tuberling`, which the
KDE MIME definitions of [kcoreaddons](#port-kcoreaddons) declare.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`, the step that installs the interface
translations. `kdoctools_install()` still builds the handbook in every translated language, and
kpkg's language rule then removes `/usr/share/doc/HTML/<lang>/` from the package.

The desktop entry, the file that lists the game in the application menu, is upstream's
`org.kde.ktuberling.desktop`. Plasma matches a window to its entry by the window's Wayland app id.
`KAboutData`, the KDE class in which a program describes itself, derives that id,
`org.kde.ktuberling`, from the component name and `kde.org`, the domain it assumes when it is
created without a home page. The id is therefore the entry's file name, and Plasma pairs the
window with the entry without a `StartupWMClass`.
