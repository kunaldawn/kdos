## About

akonadi-mime is the mail half of [akonadi](#port-akonadi), the KDE service that stores mail,
contacts and calendars for the KDE PIM applications. MIME is the standard format of an email
message. The library provides:

- the serializer plugin that stores a MIME message as an Akonadi item;
- the message and folder models;
- the special folders (inbox, outbox, sent, trash, drafts);
- message status flags;
- the outbox queue;
- the standard mail actions KMail's menus are built from.

KMail, the mail parts of [akonadi-calendar](#port-akonadi-calendar),
[akonadi-search](#port-akonadi-search) and the message libraries all link it.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Mime=ON` — makes CMake stop when it cannot find the `KF6Mime`
  package, so KMime is taken from its Frameworks package. The configure asks for `KF6Mime` first
  and falls back to the PIM-era `KPim6Mime`; with the package required, the fallback can never be
  taken. [kmime](#port-kmime) installs `KF6Mime`.
- `-D KF_SKIP_PO_PROCESSING=ON` — builds none of the interface translations. kpkg's English-only
  rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The configure requires `xsltproc` from [libxslt](#port-libxslt). The build uses it to turn the
`.kcfg` settings file of the IMAP resource into a D-Bus interface description, and the library
calls that resource through the interface described there. The stylesheet for the conversion is
`kcfg2dbus.xsl`, which [akonadi](#port-akonadi) installs.

The port installs a MIME type for contact groups, which is registered through
[shared-mime-info](#port-shared-mime-info).

The QML types in `src/quick` need Qt's QML integration headers, which come from
[qt6-qtdeclarative](#port-qt6-qtdeclarative).
