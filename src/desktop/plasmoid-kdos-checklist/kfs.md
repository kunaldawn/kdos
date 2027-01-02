## About
The Getting Started checklist of a new system: a tray entry, and the QML module `org.kdos.checklist`
it is built on. The welcome tour shows the same list through the module's `ChecklistView`. What the
items open is in
[Getting Started](../../../docs/kdos/04-programs/plasma-shell.md#getting-started).

## Notes
**`kdos checklist --json` gives only ids and states.** The words, and the command of each button, are
in the module, by id. So a new item needs an edit here as well as in
[kdos-tools](#port-kdos-tools), and an id the module does not know is left out. Never run
what the command prints.

**When the command fails, keep the list as it was.** A failure does not say that an item is undone.

**Ask for firmware only while the list is on the screen.** `kdos checklist check` starts fwupd's
daemon.

**The phone button runs `kdeconnect-app`**, because KDE Connect has no settings page.
