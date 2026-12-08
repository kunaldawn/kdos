## About

signon-kwallet-extension is a storage plugin for signond, the Accounts-SSO daemon behind KAccounts
online accounts. A daemon is a program that runs in the background and serves other programs.
With this plugin, signond keeps the tokens and passwords of those accounts in KWallet instead of
its own unencrypted database.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Passed because every KDE recipe passes it. This module has no
  `po/` directory and calls no `ki18n_install()`, so CMake reports the variable as unused.
- `-Wno-dev` — Silences the warnings CMake prints for the project's own developers.

## Notes

The build finds where to install the plugin through a bundled `FindSignOnExtension.cmake`. That
file asks pkg-config ([pkgconf](#port-pkgconf)), the tool that reports an installed library's
paths and build settings, for [signond](#port-signond)'s `SignOnExtension` module. The build then
installs `libkeyring-kwallet.so` into the directory that module's `plugindir` variable names,
`/usr/lib/signon/extensions`. A signond that names another directory moves the plugin with it.

At run time the plugin talks to the KWallet secret service from [kwallet](#port-kwallet). With
none running, signond falls back to its own storage.
