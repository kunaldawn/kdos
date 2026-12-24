## About

Prosody is a chat server written in Lua. It speaks XMPP (Jabber), an open protocol for instant
messaging. On a LAN with no route beyond it, it lets people on the same network talk to each
other; [dino](#port-dino) is the graphical client that speaks to it.

The package adds a service script, `74_prosody`. It runs the server as the `prosody` account under
the supervisor, the program that starts a service and starts it again if it stops. Other machines
reach it once the firewall's `xmpp` name is on (see
[Opening a service](../../../../docs/kdos/02-user-guide/administration.md#opening-a-service)).

Prosody's `configure` accepts none of the Lua versions as new as the tree's main [lua](#port-lua).
It is therefore built against, and runs on, the parallel [lua54](#port-lua54) port, with the Lua
libraries it needs built for that version (`lua54-luasocket`, `lua54-luasec`, `lua54-luaexpat`,
`lua54-luafilesystem`).

## Flags

- `--lua-version=$_lv`, `--with-lua-bin=/usr/bin`, `--with-lua-include=/usr/include/lua$_lv`,
  `--with-lua-lib=/usr/lib`, `--lua-suffix=$_lv` — Build against Lua 5.4, the `_lv` helper in the
  recipe: the interpreter `lua5.4`, its headers in `/usr/include/lua5.4`, its library `liblua5.4`.
  All of them are named, because `--lua-version` alone would find the newer Lua's headers on the
  default include path, `/usr/include`, and compile Prosody's C modules against them.
- `--sysconfdir=/etc/prosody` — Set where `prosody.cfg.lua`, the configuration file, is installed
  and read from; for a `/usr` prefix, upstream's default as well.
- `--datadir=/var/lib/prosody` — Set where the server keeps accounts, rosters (contact lists) and
  other data; for a `/usr` prefix this is also what `configure` picks on its own.
- `--idn-library=idn` — Handle internationalised domain names, those with characters outside
  ASCII, with GNU [libidn](#port-libidn) instead of upstream's default, ICU.
- `--with-random=getrandom` — Take random numbers from the kernel's `getrandom()` system call rather
  than upstream's default, reading `/dev/urandom`.
- `--no-example-certs` — Skip making the self-signed `localhost` and `example.com` certificates
  during `make`, so `make install` copies none into `/etc/prosody/certs`. Made at build time, their
  private keys would be the same in every copy of the package.
- `--add-cflags="$CFLAGS"`, `--add-ldflags="$LDFLAGS"` — Hand the tree's compiler and linker flags
  to Prosody's own makefiles, which set theirs from `configure` and would otherwise build the C
  modules without them. The `add-` forms keep Prosody's own defaults and append these.

## Notes

`prosody` refuses to start as root and never drops privileges itself (only `prosodyctl` does). The
service script therefore runs it through `setpriv --reuid=prosody --regid=prosody --init-groups`,
which switches to the `prosody` account first. It passes `-F` to keep the server in the
foreground, where the supervisor can watch it.

The service skips itself, with a `[SKIP]` line, until two things exist: the `prosody` system
account, and at least one XMPP account, as a file under `/var/lib/prosody/<host>/accounts/`. The
first XMPP account is made with `prosodyctl adduser <user>@<host>`. The shipped configuration
serves `localhost` with registration off, so a server with no account has nobody to let in.
Without the check, every machine carrying the port would hold ports 5222 and 5269 open behind the
firewall for nothing.

`postinstall.sh`, the script that runs when the package is installed, creates the `prosody` group
and system account unless they exist, and gives the account `/var/lib/prosody`. It writes under
`PKG_ROOT`, the root the package is being installed into. Two details follow from that:

- It reads that root's `/etc/passwd` and `/etc/group` itself rather than asking `getent`, which
  would answer for the running system.
- It takes the numeric ids from `PKG_ROOT`'s own `passwd`, because `chown` would resolve a name
  against the running system's.
