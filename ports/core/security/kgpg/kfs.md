## About

KGpg is a graphical front end to GnuPG, the encryption and signing tool, so you can manage keys
without the command line:

- It lists the keys in the keyring with their trust and validity.
- It generates, imports, exports, signs and revokes keys, and talks to key servers.
- It has an editor and a clipboard action that encrypt, decrypt, sign and verify text.
- Its Dolphin service menus encrypt a file or folder and show a decrypted file.
- "Create New Contact in Address Book" opens a key's owner as an Akonadi contact, found by e-mail
  address or new.

[kleopatra](#port-kleopatra) covers the same ground with S/MIME as well; both are installed.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Requires
  [kdoctools](#port-kdoctools), which builds the handbook and which upstream looks for as
  optional. With it required, a missing one stops the configure instead of leaving the handbook
  out.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

`find_package(KPim6AkonadiContactWidgets REQUIRED)` makes
[akonadi-contacts](#port-akonadi-contacts) a requirement of the configure, and with it the
Akonadi stack, so KGpg builds with the PIM wave. GpgME is found by upstream's own `FindGpgme`,
which runs `gpgme-config` from [gpgme](#port-gpgme). Every key operation runs `gpg` from
[gnupg](#port-gnupg).

KGpg's own install step puts its desktop entry a second time into `/etc/xdg/autostart`, the
directory of programs Plasma starts at login, and `build.sh` leaves it there. The copy is
guarded by
`X-KDE-autostart-condition=kgpgrc:User Interface:AutoStart:false`, so KGpg starts with the
session only after its first-run assistant's "start automatically" box has been ticked.
