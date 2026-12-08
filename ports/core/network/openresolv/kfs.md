## About

openresolv provides the `resolvconf` command, which manages `/etc/resolv.conf`. That file lists
the DNS servers, the machines the system asks to turn a host name into a network address. Several
programs learn about DNS servers, one set for each network link, and if each wrote the file itself
they would overwrite one another. On KDOS `resolvconf` is the one writer of `/etc/resolv.conf`.

NetworkManager, the fallback `dhcpcd` and `wg-quick` each hand `resolvconf` the servers of a link.
It merges them into the file, and into the configuration of the subscribers named in
`SUBSCRIBERS`. A subscriber is a script that passes the servers on to one program:

- `libc`, for the C library's resolver, always runs.
- `dnsmasq`, `named`, `pdnsd`, `pdns_recursor` and `unbound` act only when their key is set in
  `/etc/resolvconf.conf`.

After a change, each subscriber restarts its service when that service is running, so the service
reads the new servers. For `libc` the service is `nscd`.

## Flags

- `RESTARTCMD` — the command a subscriber runs to restart its service, with the service's name in
  `$1`. It is set on both `make` lines. Unset, `resolvconf` probes the running system for an init
  system it knows and finds `/sbin/service`, which it calls as Red Hat's, `service <name>` and
  then `service <name> restart`. `ksvc`, which supervises services on KDOS, takes the command
  first, `service status <name>`, and answers the other order with its usage, so no subscriber
  would ever be restarted. The value restarts a service only when `service status` reports it
  running, as the probed commands do.

## Notes

`RESTARTCMD` is passed to `make` rather than to `configure --restartcmd`, because the `configure`
route depends on the shell. `configure` writes the value into `config.mk` with `echo`, and whether
`echo` turns `\\` into `\` depends on which shell `/bin/sh` is. The same flag would give a
different `resolvconf` under `dash` and `bash`.

On the `make` line the value passes through two layers, and both behave the same under any shell:

- make expands `$$1` to `$1`.
- The Makefile substitutes the value into `resolvconf.in` with `sed 's:@RESTARTCMD@:…:g'`. That is
  why the value holds no `:`, and why `\&` stands for `&` and `\\` for `\`.

The result in `/usr/sbin/resolvconf` is
`RESTARTCMD="/usr/sbin/service status \$1 >/dev/null 2>&1 && /usr/sbin/service restart \$1"`.
That line is an unquoted shell assignment in `resolvconf.in`, so the value carries its own double
quotes. The `\$1` keeps the name from being expanded until each subscriber `eval`s the command.
To check the outcome, run `resolvconf -R`: it prints the command as the subscribers run it.
