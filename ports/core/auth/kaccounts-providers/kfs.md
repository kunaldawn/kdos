## About

kaccounts-providers supplies the kinds of online account you can add in System Settings → Online
Accounts: Google, ownCloud and Nextcloud. For each one it holds the provider and service
definitions and the setup pages that KAccounts offers there. A provider describes how to sign in
to an account. A service names what a program may use the account for, such as storage or
contacts.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6WebEngineQuick=ON` — Makes Qt WebEngine's Quick module, from
  [qt6-qtwebengine](#port-qt6-qtwebengine), a requirement, so configure stops if it is missing.
  Upstream finds the module as optional, and without it leaves out the Nextcloud provider, its
  services and its login page.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. kpkg's
  English-only rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Silences the CMake warnings that are meant for the project's own developers.

## Notes

The definitions are written with two CMake functions, `kaccounts_add_provider()` and
`kaccounts_add_service()`. They come from [kaccounts-integration](#port-kaccounts-integration),
which is a requirement, and they install the definitions where libaccounts-glib reads them.
[qcoro](#port-qcoro) is required for the Nextcloud page's asynchronous calls.

Signing in to Google needs two more ports. The sign-in goes through signond's OAuth 2 plugin,
[signon-plugin-oauth2](#port-signon-plugin-oauth2), and signond shows the provider's web page
through [signon-ui](#port-signon-ui). Both are in `depends` because they are needed at run time:
without either, a Google account cannot be added.

The package installs `webkit-options.d` files under `/etc/signon-ui`. They are signon-ui's
per-site settings.
