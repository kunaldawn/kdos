## About

akonadi-contacts is the pair of libraries that keeps address books in [akonadi](#port-akonadi),
the service that stores mail, contacts and calendars for the KDE PIM (personal information
management) applications. A program that shows or edits Akonadi contacts uses it.

- `KPim6AkonadiContactCore` holds the contact and contact-group models and jobs.
- `KPim6AkonadiContactWidgets` holds the contact editor, the contact viewer and the address-book
  selection widgets. The viewer renders a vCard, the standard file format for contact data,
  through a [grantleetheme](#port-grantleetheme) template.

The two serializer plugins store a vCard and a contact group as Akonadi items. KAddressBook,
KMail, Merkuro and [akonadi-calendar](#port-akonadi-calendar) link it.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Mime=ON` — takes KMime, KDE's library for mail messages, from
  its Frameworks package. The configure step asks for `KF6Mime` first and falls back to the
  PIM-era `KPim6Mime`. With the flag `KF6Mime` is required, so the fallback can never be taken.
  [kmime](#port-kmime) installs `KF6Mime`.
- `-D KF_SKIP_PO_PROCESSING=ON` — builds none of the interface translations. kpkg's English-only
  rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

`KF6TextUtils` has a Frameworks-style name but does not come from Frameworks. It comes from
[ktextaddons](#port-ktextaddons), a KDE library released on its own schedule.

The contact editor shows a QR code of a contact. [prison](#port-prison) draws it.
