## About

MailImporter is a library for moving your mail in from another mail program. It reads the mail
stores of other clients and hands each message to a destination.

The port installs two libraries:

- `KPim6MailImporter` holds the filters, one per source: Thunderbird, Icedove and SeaMonkey,
  Evolution 1 to 3, Claws Mail and Sylpheed, Balsa, KMail's own Maildir and archives, Opera,
  Outlook Express, Apple Mail, Lotus Notes, The Bat!, Pegasus Mail, plain mbox and plain-text
  folders.
- `KPim6MailImporterAkonadi` stores what they read into Akonadi folders. Akonadi is the KDE
  service that stores mail, calendars and contacts for the PIM programs.

In KDOS, [mailcommon](#port-mailcommon), the import wizard and the mbox importer are built on it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the translation catalogues under `po/`. A
  catalogue is a file that holds the interface text in one language, and the package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D USE_MOLD_LINKER=OFF` — Links with the toolchain's own linker. Upstream's default switches to
  `mold` whenever one is installed, so the linker would depend on what happens to be present in
  the build root.

## Notes

Every KPim library it finds must be at least PIM 6.9.0, the version of Gear 26.12.0, so the PIM
ports move together. Those libraries are [akonadi](#port-akonadi),
[akonadi-mime](#port-akonadi-mime) and [pimcommon](#port-pimcommon).

The Akonadi half does nothing without a running Akonadi server, which only a PIM application
starts.
