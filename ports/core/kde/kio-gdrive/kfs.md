## About

kio-gdrive lets you use a Google Drive account from the file manager. It is the `gdrive:/` KIO
worker: KIO is the KDE library that reaches files by URL, and a worker is the helper process that
handles one kind of location. Dolphin and every other KIO program browse, open, upload to and
delete from a Google Drive account through it.

The port also installs:

- a Purpose share plugin that uploads a file to Drive (Purpose is the KDE framework that provides
  share actions);
- a context menu action that copies a file's Drive link;
- a file properties page with Drive's own metadata.

## Flags

- `-D CMAKE_DISABLE_FIND_PACKAGE_KAccounts6=ON` — Tells the configure not to look for KAccounts,
  so the worker keeps accounts in its own store rather than in KAccounts. Built against
  [kaccounts-integration](#port-kaccounts-integration), which is on the image, the worker offers
  no sign-in of its own: it lists only the Google accounts added in System Settings → Online
  Accounts, through [signond](#port-signond) and [signon-ui](#port-signon-ui), and a user who has
  added none sees an empty `gdrive:/`. Without KAccounts the configure requires QtKeychain
  instead. The worker then signs in through Google's page in the web browser, which libkgapi's
  `AuthJob` opens. It stores the token through [qtkeychain](#port-qtkeychain), built here against
  libsecret, so the token lands in the Secret Service that ksecretd provides in the Plasma
  session.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Purpose=ON` — Makes [purpose](#port-purpose) a requirement,
  so the configure stops when it is missing. Upstream finds it as recommended and drops the share
  plugin without it.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. kpkg's
  English-only rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Silences the CMake warnings that are meant for the project's own developers.

## Notes

The Drive API calls go through [libkgapi](#port-libkgapi), which the configure requires. This is
a network service: nothing reaches Google until the user opens `gdrive:/` and signs in.

`kdoctools_install(po)` still builds the handbook in every translated language. kpkg's language
rule then removes `/usr/share/doc/HTML/<lang>/` from the package.
