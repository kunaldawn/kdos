## About

Akonadi is the storage service under the KDE PIM applications, the KDE programs for mail,
contacts and calendars (PIM is short for personal information management). The port installs:

- `akonadiserver`, which keeps every mail folder, address book and calendar in one database and
  serves it to clients over a private socket;
- `akonadi_control`, which starts the server and the agents, and restarts them when they fail.
  The agents are the resources that talk to IMAP, CalDAV or a local file, and the indexers;
- the client libraries every PIM program links (`KPim6AkonadiCore`, `…Widgets`, `…AgentBase`,
  `…Xml`, the QML module `org.kde.akonadi`);
- `akonadictl`, which starts, stops and checks the server from a shell.

## Flags

- `-Wl,-z,stack-size=1048576` — gives every thread of the programs this port links a 1 MiB
  stack, the memory a thread uses for its function calls. The server walks mail threads
  recursively, and the default thread stack of musl, the C library KDOS uses, is 128 KiB. That
  overflows on a long mail thread and crashes `akonadiserver`. musl takes the size from the
  executable's `PT_GNU_STACK` header, which this linker flag writes. Alpine builds the same port
  with it.
- `-D DATABASE_BACKEND=SQLITE` — stores the data in SQLite. It is upstream's default, and it
  needs no database server: the server reaches SQLite through Qt's `QSQLITE` driver, which
  [qt6-qtbase](#port-qt6-qtbase) builds against the system [sqlite](#port-sqlite). The MySQL
  backend cannot run on KDOS: there is no MariaDB or MySQL port, and qt6-qtbase builds no MySQL
  driver. Passing it keeps a change of upstream's default from switching the
  backend without notice.
- `-D INSTALL_APPARMOR=OFF` — installs no AppArmor profiles. Upstream's default writes four
  under `/etc/apparmor.d`, for a security module KDOS does not use.
- `-D BUILD_PYTHON_BINDINGS=OFF` — builds no Python bindings, the code that lets a Python
  program call the libraries. Upstream's default is on, and the configure step then requires
  Shiboken6 and PySide6, which are not ports.
- `-D BUILD_DESIGNERPLUGIN=OFF` — builds no Qt Designer plugin for the Akonadi widgets. It is a
  tool for people writing PIM programs, and Qt Designer is not in `depends`.
- `-D BUILD_TOOLS=OFF` — builds none of upstream's test tools: `akonaditest`, the `knut` test
  resource and `akonadi_test_searchplugin`. When on, they install with the rest, and the test
  search plugin lands in the directory the server loads its search plugins from.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_LibXml2=ON` — makes [libxml2](#port-libxml2) a requirement.
  Upstream finds it as optional. Without it, `KPim6AkonadiXml`, the library that reads and
  writes Akonadi's XML collection format, is built without schema validation.
- `-D KF_SKIP_PO_PROCESSING=ON` — builds none of the interface translations. kpkg's English-only
  rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The install puts a systemd user unit, `akonadi_control.service`, under `/usr/lib/systemd`.
`build.sh` removes the directory, since KDOS has no systemd (see
[No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).

The server starts without the unit. The D-Bus service file
`org.freedesktop.Akonadi.Control.service` names `akonadi_control` in its `Exec=` line, so the
session bus starts it the first time a PIM program asks for it. Nothing in the default session
asks, because Thunderbird is the default mail, calendar and contacts program. So no Akonadi
server runs until somebody opens KMail, KOrganizer, KAddressBook or Merkuro.

The install puts two files under `/etc/xdg/akonadi`, `mysql-global.conf` and
`mysql-global-mobile.conf`. They are the server's MySQL settings. They ship with every backend
and are read only when the backend is MySQL, so on KDOS nothing reads them.

`xsltproc` from [libxslt](#port-libxslt) generates the server's database schema code and D-Bus
interfaces at build time, and the configure step stops without it. The MIME types the server
stores are registered through [shared-mime-info](#port-shared-mime-info).

The two desktop entries, `org.kde.akonadi.desktop` and `org.kde.akonadi.configdialog.desktop`,
are both `NoDisplay=true`, so neither appears in a menu. The first names the PIM suite for
notifications. The second is the agent configuration dialog the applications open.

The QML module imports [kirigami](#port-kirigami) and [kirigami-addons](#port-kirigami-addons)
at run time, which is why both are in `depends`.

musl has no `malloc_trim()`. The configure step checks for it with `check_symbol_exists`, and
the server leaves out the call that returns freed memory to the system after a large sync.
