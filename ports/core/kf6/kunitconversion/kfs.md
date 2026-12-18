## About

KUnitConversion is the KDE library that converts values between units. It covers length, mass,
temperature, speed, pressure, energy, data sizes, currencies and two dozen more categories, and it
knows the unit names and symbols a user may type.

Plasma's KRunner and the unit converter widget answer "10 km in miles" through it, and
[kalzium](#port-kalzium) converts its quantities with it.

## Flags

- `-D BUILD_PYTHON_BINDINGS=OFF` — Build no Python bindings, the glue that lets a Python program
  call the library. Upstream's default is on, and the configure step then requires Shiboken6 and
  PySide6, which this port's `depends` does not name.
- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the gettext catalogues under `po/`. A catalogue
  holds the library's messages translated into one language, and `ki18n_install()` would compile
  each one into a `.mo` file. KDOS passes the switch because the strings in the source are
  English, and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language. The unit names a user types are among those
  strings, so units are recognised by their English names and symbols only.

## Notes

Currency rates are not carried in the library. When a program asks for them, the library downloads
the European Central Bank's daily reference rates
(`https://www.ecb.europa.eu/stats/eurofxref/eurofxref-daily.xml`) over Qt Network and saves them as
`~/.local/share/libkunitconversion/currency.xml`. It downloads them again once the copy is older
than the period the caller gives. Both happen only while a network connection is up.

With no copy, currency conversions give no result. Every other category works offline.
