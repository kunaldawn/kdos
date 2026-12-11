## About

KI18n is KDE's translation library. A program passes each piece of text it shows through `i18n()`
or one of its relatives, and KI18n returns the text in the user's language. Underneath it uses
gettext, the GNU translation system. KI18n also handles plural forms and the translation scripting
of KDE catalogues, the files that hold the translations.

A second library in the package holds locale data. It names countries and country subdivisions
from the [iso-codes](#port-iso-codes) data (`KCountry`, `KCountrySubdivision`). It also finds the
time zone of a location and the country of a time zone (`KTimeZone`).

The package carries the CMake macros that KDE projects call, `ki18n_install()` and
`ki18n_wrap_ui()`. Nearly every KDE port in the tree depends on it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the gettext catalogues under `po/`. Without the
  switch, `ki18n_install()` would compile them into `.mo` files, the binary form that gettext
  reads when a program runs. KDOS passes it because the strings in the source are English, and
  the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language. `ki18n_install()` is this port's own macro,
  and the same switch makes it do nothing in every KDE recipe that passes it. With no catalogue,
  `i18np()` still picks the English singular or plural by the count.

## Notes

[iso-codes](#port-iso-codes) is a run-time dependency, needed when a program runs. The
locale-data library reads its JSON files under `/usr/share/iso-codes` and keeps compact caches of
them in `~/.cache/org.kde.ki18n/iso-codes/`. Without it a program gets no country or subdivision
names, and nothing fails at build time.

The configure step, where CMake inspects the system before anything is compiled, requires
[python3](#port-python3). It writes the interpreter's path into the installed
`KF6I18nMacros.cmake`. A later build falls back on that path when it finds no `python3` on its
own. A KDE project that installs translation scripts runs `ts-pmap-compile.py` with that
interpreter.
