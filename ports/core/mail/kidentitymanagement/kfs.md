## About

kidentitymanagement is a KDE PIM library that holds the identities a person sends mail as. One
person can have several. Each identity records:

- the sender name and address;
- the organisation;
- the signature;
- the reply-to and BCC addresses;
- the OpenPGP and S/MIME keys to sign and encrypt with;
- the folders and transport the identity uses.

The port builds three libraries. `KPim6IdentityManagementCore` stores the identities,
`…Widgets` is the identity editor KMail shows, and `…Quick` is the QML module Merkuro's mail and
calendar pages use. KMail, [kcalutils](#port-kcalutils), [calendarsupport](#port-calendarsupport)
and the message libraries link it.

## Flags

- `-D BUILD_QUICK_SUPPORT=ON` — builds the QML module `org.kde.kidentitymanagement`. With it
  on, the configure requires [kirigami-addons](#port-kirigami-addons) and Qt Quick. The option is
  upstream's default; passing it keeps Merkuro's identity pages from being dropped if that
  default changes.
- `-D KF_SKIP_PO_PROCESSING=ON` — builds none of the interface translations. kpkg's English-only
  rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The signature editor is built on [kpimtextedit](#port-kpimtextedit) and on `KF6TextCustomEditor`
from [ktextaddons](#port-ktextaddons). ktextaddons is a KDE library released on its own schedule;
it is not part of Frameworks.

The QML module imports [kirigami](#port-kirigami) at run time.
