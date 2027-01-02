## About

`kdos-welcome` is the KDOS tour inside Plasma's Welcome Center: QML pages, and the Release Notes entry
of the application menu. What each page shows is in
[The welcome tour](../../../docs/kdos/04-programs/plasma-shell.md#the-welcome-tour), and each page's
source opens with its own rules.

## Notes

- **The file name decides the place.** `00-` to `09-` come straight after the welcome page, which needs
  `early-distro-pages.patch` of [plasma-welcome](#port-plasma-welcome). Every other page comes before
  Plasma's last one.
- **Shared parts go in `extra-pages/kdos/`.** Welcome Center loads every file in `extra-pages` itself
  as a page. A new QML part also needs a line in `kdos/qmldir`, or no page can use it.
- **Run a command only through `kdos/Run.qml`.** Welcome Center splits the command on spaces, with no
  shell, so `Run.qml` refuses an argument that is empty or holds a space. Use `read` for a command that
  only reads, and `launch` for a program that stays open: `run` greys the page until it exits.
- **A command that fails gives a page its error, not its output.** A command whose report a page shows,
  such as `kdos hardware --json`, must exit 0 even when it reports faults.
- **A page's `show` is read once, when the page is made.** It may test an argument or the date, and
  not wait for a command. Live pages test `--live-environment`. Welcome Center's own module passes it,
  and so does the launcher under `/usr/share/kdos/data-live`.
- **Read settings again when the window comes back to the front.** A page cannot subscribe to a
  change. The Accessibility page also reads every 1.5 seconds, and skips a tick while a write is
  pending, or the switch would flip back.
- **kglobalaccel returns an action's chords in no fixed order**, so a page that names one chord must
  choose it. The chords come from `shortcut-texts.patch` of plasma-welcome.
- **What's New is never in the tour.** [kdos-notice](#port-kdos-notice) and the Release Notes entry
  open it by file name, so renaming `90-WhatsNew.qml` breaks both. `release-notes-pages.patch` of
  plasma-welcome shows it in a tour that is already open. `tests/launcher.cmake` checks the entry.
- **The Privacy page names the address and the interval of the connection check.** They must match
  `20-kdos-connectivity.conf` of [networkmanager](#port-networkmanager); the self-test compares them.
