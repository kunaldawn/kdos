## About

KPimTextEdit is the library behind the window in which you write a message in KMail, called the
composer. It belongs to KDE PIM, KDE's family of mail, calendar and contact programs.

The library provides:

- the rich-text composer widget with its formatting actions, quoted-text highlighting, inline
  images, links, tables and nested lists;
- the dialogs that insert them;
- the step that turns a composed message into HTML or plain text.

Spelling comes from [sonnet](#port-sonnet). The emoticon picker and the plain text editor
underneath come from [ktextaddons](#port-ktextaddons).

In KDOS, [messagelib](#port-messagelib)'s composer, [kmail](#port-kmail) and the other PIM editors
link it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — compile none of the translation catalogues in `po/`. A
  catalogue is a file that holds the program's interface text in one language. kpkg removes every
  non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.

## Notes

The configure step requires ktextaddons 2.0.2 or newer for three of its libraries:
`TextEmoticonsWidgets`, `TextCustomEditor` and `TextAddonsWidgets`.

ktextaddons is released on its own schedule from `invent.kde.org/libraries`, not with KDE Gear,
the release set this port belongs to. When you bump ktextaddons, check the new version against
this port's minimum.
