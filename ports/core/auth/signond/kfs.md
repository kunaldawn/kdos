## About

signond signs in to online accounts for other programs, and keeps their credentials. KDE's Online
Accounts use it. D-Bus starts it on the first call, and it stops when idle.

## Flags

- `-after "SUBDIRS -= tests example test libsignon-qt-static.pro" "INSTALLS -= documentation"` —
  Without it the `example` and `test` plugins are installed beside the real ones, and `make install`
  runs doxygen.

## Notes

On its own, signond stores secrets in an unencrypted database.
[signon-kwallet-extension](#port-signon-kwallet-extension) moves them into KWallet.
