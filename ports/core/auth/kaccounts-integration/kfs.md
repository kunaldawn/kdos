## About

kaccounts-integration lets you add an online account, such as a Google or Nextcloud account, in
System Settings, and lets programs ask for that account. It is KDE's front end to the
accounts-sso stack, the set of libraries and services that stores such accounts and their
credentials.

The port installs these parts:

- `libkaccounts` and the QML module `org.kde.kaccounts` list, create and remove online accounts
  and hand out their credentials.
- `kcm_kaccounts` is System Settings → Online Accounts.
- The [kded](../../../../docs/kdos/06-reference/glossary.md#kded) module `accounts` tells plugins
  when an account appears or goes away.
- `kio-webdav`, the one plugin of that module, adds a Nextcloud or ownCloud account's files to the
  Places panel as a `webdav:` location.

The providers themselves (Google, Nextcloud, ownCloud) come from
[kaccounts-providers](#port-kaccounts-providers).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations. kpkg's English-only
  rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Several other ports do the work behind this one:

- [libaccounts-qt](#port-libaccounts-qt) stores the accounts, over libaccounts-glib.
- [signond](#port-signond) holds the credentials. Configure requires it, as `SignOnQt6`. signond
  runs on the session bus, the D-Bus channel of one user's login, started by D-Bus activation.
- [signon-kwallet-extension](#port-signon-kwallet-extension) is how signond keeps passwords and
  tokens in KWallet, and [signon-plugin-oauth2](#port-signon-plugin-oauth2) is how it signs in to
  OAuth 2 providers. Both are in `depends` because they are needed at run time.
- [qcoro](#port-qcoro) is a requirement. The settings page's asynchronous calls are written with
  it.

The session's kded6 loads the kded module, and the settings page opens in System Settings. This
port starts neither.
