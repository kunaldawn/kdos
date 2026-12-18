## About

Plasma Phonebook is the Plasma Mobile contact book. It lists, searches, adds and edits contacts,
and from a contact it starts a call, a message or a chat. It reads contacts through
[kpeople](#port-kpeople) and edits vCards, the standard file format for a contact, through
[kcontacts](#port-kcontacts). The port also installs a KPeople action plugin, so every KPeople
client offers the same call and message actions on a contact.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. KDOS packages keep
  English only, and that package-wide rule would remove the translations anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

KPeople shows what its data-source plugins provide. The contacts here come from the vCard plugin
that [kpeople](#port-kpeople) itself installs. It reads and writes vCards under
`~/.local/share/kpeoplevcard`.

A number opens as a `tel:` or `sms:` link. KDOS gives `tel:` to KDE Connect, which places the call
on a paired phone.

`qml/Header.qml` and `qml/RoundImage.qml` import the Qt 5 module `QtGraphicalEffects`, which does
not exist in Qt 6. No other file loads either of them, so the pages that are shown never ask for
it. [qt6-qt5compat](#port-qt6-qt5compat) provides the `Qt5Compat.GraphicalEffects` module that the
contact and add-contact pages import.

`KAboutData` sets the desktop file name `org.kde.phonebook`, which is the name of upstream's
desktop entry. The Wayland app_id, the name a window gives the desktop so that it can be matched
to its entry, therefore matches it.
