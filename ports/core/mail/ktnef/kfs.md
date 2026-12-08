## About

KTnef is a library that parses and writes TNEF. TNEF is the `winmail.dat` attachment Outlook
sends in place of ordinary MIME parts, the standard way a mail message carries its attachments.

The library lists the files packed inside the attachment, extracts them and reads the message
properties. It also turns a meeting request carried in TNEF into an iCalendar invitation.
iCalendar is the standard format for calendar data.

In KDOS, KMail's TNEF viewer and the calendar plugins in [kdepim-addons](#port-kdepim-addons) use
it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the translation catalogues under `po/`. A
  catalogue is a file that holds the interface text in one language, and the package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The configure step requires `KPim6CalendarUtils` 6.8.3 or newer. That is the PIM library version
of Gear 26.08.3's [kcalutils](#port-kcalutils), so an older kcalutils stops the configure.
