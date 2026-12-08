## About

Akonadi Console is the management and debugging tool for the Akonadi PIM server, the service
that stores mail, contacts and calendars for the KDE applications. It is how a broken KMail or
KOrganizer setup is diagnosed. The console:

- lists the agents and resources and their state;
- browses collections and items down to their raw payload;
- queries the search index;
- shows the server's database, jobs, notifications and debug output live.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Mime=ON` — takes KMime, KDE's library for mail messages, from
  its Frameworks package. The configure step asks for `KF6Mime` first and falls back to the
  PIM-era `KPim6Mime`. With the flag `KF6Mime` is required, so the fallback can never be taken.
  [kmime](#port-kmime) is a framework here and installs `KF6Mime`.
- `-D KF_SKIP_PO_PROCESSING=ON` — builds none of the interface translations in `po/`. kpkg's
  English-only rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — silences the warnings CMake prints for the project's own developers.

## Notes

On Linux the console requires most of the PIM stack:

- [akonadi](#port-akonadi), [akonadi-mime](#port-akonadi-mime) and
  [akonadi-contacts](#port-akonadi-contacts);
- [calendarsupport](#port-calendarsupport) and [libkdepim](#port-libkdepim);
- [messagelib](#port-messagelib)'s message viewer;
- [akonadi-search](#port-akonadi-search) with [xapian-core](#port-xapian-core) for the search
  pages.

So it builds after the PIM libraries and is listed with the PIM applications. `Qt6::Test` is
required even with `BUILD_TESTING=OFF`; it is part of qt6-qtbase.

The console talks to a running Akonadi server. While none runs, Akonadi's error overlay covers
its agent and debug pages and offers to start the server. No Akonadi server starts by itself in
the default KDOS session.
