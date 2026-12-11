## About

KDAV is the KDE Frameworks client for WebDAV collections and the two protocols built on them:
CalDAV for calendars and CardDAV for address books. A program uses it to read and change
calendars and address books that are kept on a server. Each operation is a `KJob`, the KDE
Frameworks class for asynchronous work:

- discovering a server's collections;
- listing and fetching items;
- creating, changing and deleting items, with the conflict detection that ETags give. An ETag is
  the version tag a server attaches to an item.

KDAV also reads the WebDAV Push support a server advertises, and registers and removes a
collection's push subscription.

In KDOS, the DAV resource of [kdepim-runtime](#port-kdepim-runtime) requires it. That resource
keeps Akonadi in step with a CalDAV or CardDAV server.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Leaves the translations unbuilt. `ki18n_install(po)` returns at
  once, so none of the message catalogues in `po/` is compiled or installed. kpkg removes every
  non-English catalogue from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so the switch only saves build time.

## Notes

The jobs speak HTTP through Qt's own network module from [qt6-qtbase](#port-qt6-qtbase), not
through [kio](#port-kio). The library therefore links no KIO, and credentials reach it from its
caller, as the user name and password of each collection's URL.

A TLS certificate error fails the job unless the program has installed a
`KDAV::DavSslUiProxy` that asks the user and accepts it.

The configure step asks for Qt's test module whatever `BUILD_TESTING` says. The module is part of
[qt6-qtbase](#port-qt6-qtbase) and adds nothing to `depends`.
