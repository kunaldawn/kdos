## About
KDE's certificate manager: it creates, imports and certifies OpenPGP and S/MIME keys, and signs,
encrypts and decrypts files. It works through [qgpgme](#port-qgpgme) and [libkleo](#port-libkleo).

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6IdentityManagementCore=ON` — With the same for
  `KPim6MailTransport` and `KPim6AkonadiMime`. Without all three, "Publish at Mail Provider" is left
  out without an error.

## Notes
- `build.sh` writes the menu entries. Each `StartupWMClass` must stay the window's app_id,
  `org.kde.kleopatra` and `org.kde.kwatchgnupg`; upstream's entries have none.
- `org.kde.kleopatra.decryptverify.desktop` is a hidden entry of our own, and the default applications
  name it for encrypted files. Upstream offers decryption only as a service menu, which cannot be a
  default, so KGpg would open the file.
- "Publish at Mail Provider" sends the key only when KMail has an account.
