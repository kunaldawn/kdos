## About

signond is the accounts-sso single sign-on daemon, a background program that signs you in to
online services on behalf of other programs. It keeps the credentials of the user's online
accounts and runs authentication plugins for client programs. The clients talk to it over the
session bus, the per-login D-Bus message channel between desktop programs, where it answers as
`com.google.code.AccountsSSO.SingleSignOn`.

The package holds:

- the daemon;
- the `signonpluginprocess` helper each plugin runs in;
- the password plugin;
- the client library `libsignon-qt6` with its `SignOnQt6` CMake package;
- the libraries plugins and extensions link.

[signon-plugin-oauth2](#port-signon-plugin-oauth2) is the plugin KDE's online accounts use.

## Flags

- `-after "SUBDIRS -= tests example test libsignon-qt-static.pro" "INSTALLS -= documentation"` —
  Assignments that qmake, Qt's build generator, applies after reading each project file. The
  first drops the test suite, the `example` and `test` authentication plugins, and the static
  copy of `libsignon-qt6`. The two plugins would otherwise install into `/usr/lib/signon` beside
  the real ones, and nothing links the static library. The last assignment drops the
  documentation target, which runs doxygen during `make install`.

## Notes

The daemon is started by D-Bus activation: the bus launches it when a program calls its name and
it is not running. For that, the install puts
`com.google.code.AccountsSSO.SingleSignOn.service` and the backup service in
`/usr/share/dbus-1/services`, each running `/usr/bin/signond`.

Credentials go to an unencrypted SQLite database under `$XDG_CONFIG_HOME/signond`.
[signon-kwallet-extension](#port-signon-kwallet-extension) moves the secrets into KWallet.

`/etc/signond.conf` is upstream's file. Its active `[ObjectTimeouts]` drop an idle identity or
authentication session after 30 seconds and stop the daemon after 5 idle seconds, where the
built-in values are 300, 300 and never. D-Bus activation starts the daemon again on the next
call. The file's `[SecureStorage]` keys configure the cryptsetup extension, which is not built,
so they are unused.
