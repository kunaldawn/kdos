## About

LibKGAPI is KDE's client for Google's web APIs, the interfaces a program uses to reach a Google
account's data. It covers Calendar, People (contacts), Drive, Tasks, Blogger, Latitude and Static
Maps. Each one is its own `KPim6GAPI*` library of jobs and data types, and all of them work over
one OAuth 2 account object. OAuth 2 is the standard that lets a program act on an account with a
token instead of the password. Accounts and their tokens are kept in KWallet, KDE's password
store.

The Google calendar and contacts resources of [kdepim-runtime](#port-kdepim-runtime) and
[kio-gdrive](#port-kio-gdrive) are built on it.

## Flags

- `-D BUILD_SASL_PLUGIN=ON` — Builds `libkdexoauth2.so`, a Cyrus SASL plugin for the `XOAUTH2`
  mechanism. SASL is the framework that network protocols such as IMAP and SMTP use to log in, and
  a mechanism is one way of doing so. The plugin is installed into `/usr/lib/sasl2` beside [cyrus-sasl](#port-cyrus-sasl)'s own,
  and KIMAP and KSMTP authenticate to Gmail through it. Upstream's default is the same. The switch
  exists only for co-installing two versions, and KDOS pins it so the plugin always ships. The
  configure step then requires Sasl2.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the Qt translation catalogues under `poqm/`,
  which `ecm_install_po_files_as_qm()` would compile. KDOS packages keep English only, and that
  package-wide rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Every call is a request to Google's servers, and it is made only for an account the user has
added.

The OAuth client identity, the name the library gives Google to say which program is asking, is
KDE's, registered with Google. Whether Google keeps accepting it is not something the port
controls.

Tokens are stored through [kwallet](#port-kwallet). When the session's secret service is locked,
the account therefore asks for the wallet first.
