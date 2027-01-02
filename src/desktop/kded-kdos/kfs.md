## About

A module of [kded](../../../docs/kdos/06-reference/glossary.md#kded) that does four jobs in the
background: it carries an accent chosen in Plasma to the rest of the system, offers the application sets
on a stick, starts Samba for a login that may share folders, and starts plasmashell again. See
[How plasmashell is kept running](../../../docs/kdos/04-programs/plasma-shell.md#how-plasmashell-is-kept-running).

## Notes

- The module id is the bare `kdos`. kded puts it in an object path, where a dot is not allowed, so a
  dotted id would load and never be reachable.
- **Accent.** Only a write that notifies wakes the watcher. Plasma's own pages write so; an edit by hand
  is seen at the next login. The module runs `kdos theme --from-plasma`, which does not apply the global
  theme again. Without that option it would start itself over and over.
- `resync()` must run even if the accent file already names the accent. The command writes that file
  first, so a run that failed halfway looks finished.
- **Refresh.** `accent-synced` holds the version whose files the home has. Where it names another, or
  none, the module runs `kdos theme --refresh`. That command must ask plasmashell for nothing, because
  plasmashell starts after kded.
- kded inherits the session's `PATH`, so the module also looks for `kdos` in `/usr/local/bin`.
- **Stick.** The file names come from the stick. They are escaped in the notification, and reach Discover
  as one argument. Only a lower-case `.ktar` at the top is offered, because Discover opens nothing else.
- **Samba.** `net usershare` needs a running `smbd` to write a share. The module asks
  [kdos-powerd](#port-kdos-powerd) to start it when the session can write into
  `/var/lib/samba/usershares`. A group joined during the session counts from the next login.
- **plasmashell.** The module waits three seconds, because `plasmashell --replace` and KDE's crash
  handler also leave the name free for a moment. It asks ksmserver first, so a logout starts nothing.
- After five starts in a minute it stops and opens a `kdialog` window. A notification would wait for the
  notification server, which is plasmashell.
- A plasmashell that ends before it takes its name raises no signal. Each start is therefore checked once
  more, 20 seconds later.
