## About

KCalUtils is the calendar formatting library of KDE PIM, KDE's mail, contacts and calendar suite.
It does two jobs:

- It turns an event, to-do or journal, or an iTIP invitation, into the HTML KMail shows in a
  message and the text of tooltips and reminders. iTIP is the standard for sending calendar
  invitations and replies.
- It holds the date and duration helpers and the drag-and-drop format KOrganizer uses.

The invitation and incidence templates are rendered with [ktexttemplate](#port-ktexttemplate).
An incidence is KDE's word for a calendar item: an event, a to-do or a journal.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations. kpkg, the KDOS
  package tool, has an English-only rule that would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The configure step, where CMake checks what the build needs, requires
`KPim6IdentityManagementCore` from [kidentitymanagement](#port-kidentitymanagement) at the PIM
version of this release or newer. An older kidentitymanagement stops the configure, so the two
ports move to a new Gear version together.
