## About

Plasma Phonebook is the Plasma Mobile contact book. It shows the vCards under
`~/.local/share/kpeoplevcard`, through [kpeople](#port-kpeople), and starts a call or a message from
a contact.

## Notes

Two QML files still import Qt 5's `QtGraphicalEffects`. Nothing loads them, so they do no harm. The
pages that are shown need [qt6-qt5compat](#port-qt6-qt5compat) at run time.
