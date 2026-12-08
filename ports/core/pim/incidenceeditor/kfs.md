## About

incidenceeditor is the editor that KDE PIM, KDE's mail, contacts and calendar suite, opens on an
event, a to-do or a journal entry. The library holds:

- the dialog, with its general, attendees, reminders, recurrence and attachments pages;
- the scheduling dialog that finds a free slot across attendees;
- the free/busy view;
- the resource and room picker over LDAP, a protocol for looking entries up in a directory
  server;
- the templates.

KOrganizer, KMail's "create event" and "create to-do" plugins and akonadi-calendar-tools open it.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Mime=ON` — Tells CMake to stop unless it finds the package
  `KF6Mime`, so that KMime, the library for parsing mail messages, is taken from its Frameworks
  package. The configure step asks for `KF6Mime` first and falls back to `KPim6Mime`, the same
  library under its KDE PIM package name. With the package required, the fallback can never be
  taken. [kmime](#port-kmime) installs `KF6Mime`.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations. kpkg, the KDOS
  package tool, has an English-only rule that would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The configure step, where CMake checks what the build needs, requires every one of these ports:

- [kdiagram](#port-kdiagram), whose `KGantt6` draws the free/busy editor.
- [kldap](#port-kldap), whose widgets look up attendees and resources.
- [kpimtextedit](#port-kpimtextedit), whose editor is the description field.
- [pimcommon](#port-pimcommon) and [libkdepim](#port-libkdepim), which prepare invitations.
