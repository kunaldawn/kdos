## About

kdepim-runtime connects KDE's mail, contacts and calendar applications to the places where that
data is kept. Those applications share one storage service, the Akonadi server from
[akonadi](#port-akonadi). The server does not talk to a mail server or read a calendar file
itself. It starts the programs in this package, which are called resources and agents, to reach
where mail, contacts and calendars actually are.

A resource handles one kind of data source. This port builds resources for:

- IMAP and POP3, two protocols for fetching mail from a server;
- Maildir and mixed Maildir, and mbox, which are formats for mail kept in local files;
- local vCard (contact) and iCalendar (calendar) files and folders;
- CalDAV and CardDAV, the protocols for calendars and address books kept on a server, through
  [kdav](#port-kdav);
- Google contacts and calendars, through [libkgapi](#port-libkgapi);
- Microsoft Exchange (EWS) and Open-Xchange;
- a birthdays calendar built from the address book.

The agents send queued mail through [kmailtransport](#port-kmailtransport) (the mail dispatcher),
announce new mail (the new-mail notifier) and migrate old settings.

The port also installs the `akonadi:/` KIO worker, the LDAP servers settings module, and the
kmailtransport plugin that hands a message to a resource that sends it itself.

Without this port [kmail](#port-kmail), [korganizer](#port-korganizer),
[kaddressbook](#port-kaddressbook), [merkuro](#port-merkuro) and [zanshin](#port-zanshin) have no
data source. Each of them names it in `depends`.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — compile none of the translation catalogues in `po/`, the files
  that hold the interface text in other languages. kpkg removes every non-English catalogue from
  the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6TextToSpeech=ON` — require Qt's text-to-speech module, from
  [qt6-qtspeech](#port-qt6-qtspeech). With it the new-mail notifier can speak a line naming a
  new message's sender and subject. Upstream looks for the module without `REQUIRED`, the mark
  that makes CMake stop the configure step when a search finds nothing.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6WebEngineWidgets=ON` — require Qt WebEngine, the embedded web
  browser from [qt6-qtwebengine](#port-qt6-qtwebengine). Qt WebEngine shows the Microsoft 365
  OAuth2 sign-in page, and the EWS resource for Microsoft Exchange is built only when it is
  found. Without the requirement a missing Qt WebEngine drops the resource with no error.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6PimCommonAkonadi=ON` — require
  [pimcommon](#port-pimcommon)'s `PimCommonAkonadi` library, which the IMAP resource links for
  its folder access-control attributes. Upstream finds it without `REQUIRED` but links it
  unconditionally. A missing library would therefore fail later, in CMake's generate step,
  instead of at the search. Required, the configure stops at the search and names the library.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6PimCommonActivities=ON` — with
  `-D CMAKE_REQUIRE_FIND_PACKAGE_PlasmaActivities=ON`: the two together keep Plasma activities
  support in. With it, the configuration dialogs of the IMAP, POP3, Maildir, mbox, vCard,
  iCalendar and contacts resources can tie the resource to Plasma activities. Upstream searches
  for pimcommon's `PimCommonActivities` as optional, and for
  [plasma-activities](#port-plasma-activities) only once that library is found. Both are
  required here, and the configure stops when pimcommon is built without activities.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Etebase=ON` — build no EteSync resource. It needs libetebase, a
  Rust library that is not a port. Refusing the search keeps the resource off whatever the build
  root holds, so a later libetebase port changes this build only through this recipe.

## Notes

Three packages need no flag, because upstream already stops the configure without them:

- [qca](#port-qca) is found with `REQUIRED`. It gives the EWS resource its certificate-based
  (PKeyAuth) sign-in.
- [cyrus-sasl](#port-cyrus-sasl), for POP3 authentication, is marked `TYPE REQUIRED` for the
  feature summary.
- [qtkeychain](#port-qtkeychain) is marked the same way. Every resource stores its password
  through it, with the Secret Service.

Qt's `NetworkAuth` module, from [qt6-qtnetworkauth](#port-qt6-qtnetworkauth), is a `REQUIRED`
component and carries the EWS OAuth2 sign-in.

Every resource is a separate program. The Akonadi server starts it when a resource of that type
is configured, so nothing in this package runs until the user adds an account. No systemd unit and
no autostart entry is installed. The server itself is started by the applications that need it.

The resources' desktop entries under `/usr/share/applications` are all `NoDisplay=true`, so no
resource is offered in a menu.

`kdepim-mime.xml` adds KDE PIM's own MIME types, the names that identify a kind of file, to
`/usr/share/mime/packages`. Installing the package regenerates the shared MIME database (see
[Shared indexes](../../../../docs/kdos/05-developer/writing-ports.md#shared-indexes)).
