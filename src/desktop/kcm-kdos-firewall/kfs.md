## About

The Firewall and Encrypted DNS pages of System Settings, and `kdos-fwask`, which offers to let a blocked
program in. See [Firewall](../../../docs/kdos/04-programs/kdos-settings.md#firewall). KDE's own
`plasma-firewall` is not used: it edits rules by port, for firewalld and ufw.

## Flags

- `-D KDE_INSTALL_LIBEXECDIR=libexec` — puts `kdos-fwask` in `/usr/libexec/kdos`; the autostart entry names the same path.
- `-D KDE_INSTALL_AUTOSTARTDIR=/usr/share/kdos/xdg/autostart` — a default of the distribution, which an administrator can hide from `/etc/xdg`.

## Notes

- `io.kdos.Power1.xml`, beside the sources, is what the page expects of
  [kdos-powerd](../../../docs/kdos/04-programs/daemons.md#firewall). It sends service names and never a
  port number.
- The page sets no `authActionName`. System Settings would then ask for the password itself, and
  polkit's agent shows one dialog at a time.
- `kdos-fwask` asks only about services that one of the user's own programs serves. A count that rises
  with no such program is a scan, and a question about it teaches people to click Allow.
- Allow opens a service on every network, because the firewall is one table. Only the question is
  remembered for each network.
- The `Notify` call waits three minutes, longer than the 120 seconds the bus gives a service to start.
  A call given up earlier is still delivered at login, and its buttons reach nobody.
- The notifications carry no `desktop-entry` hint. With one, Plasma shows the Firewall page starting at
  every click.
- Any program can send a signal with the daemon's path. Check who owns `io.kdos.Power1` before you act on
  one.
- A daemon that does not know `ListFirewallKnocks` is no error: the page then shows no counts.
