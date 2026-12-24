## About

KContacts is the KDE Frameworks data model of an address book entry. A program that handles
contacts uses it to hold one person's details: names, e-mail and postal addresses, phone numbers,
pictures and the rest of vCard 2.1, 3.0 and 4.0. vCard is the standard file format for exchanging
contacts. The library comes with parsers and writers for the format, and a QML plugin for Qt
Quick programs.

In KDOS, [kpeople](#port-kpeople) and the contacts parts of KDE PIM
([kaddressbook](#port-kaddressbook), [merkuro](#port-merkuro)) are built on it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Leaves the translations unbuilt. The gettext catalogues under
  `po/` hold the library's messages in other languages, and `ki18n_install()` would compile each
  one into a `.mo` file. The strings in the source are English, and the package-wide English-only
  rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.

## Notes

The QML plugin is controlled by `USE_QML`, which is on by default. It requires Qt Qml from
[qt6-qtdeclarative](#port-qt6-qtdeclarative).
