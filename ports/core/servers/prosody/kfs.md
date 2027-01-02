## About
Prosody is a chat server for XMPP (Jabber). It lets people on a local network talk to each other;
[dino](#port-dino) is a client for it. The `xmpp`
[firewall name](../../../../docs/kdos/02-user-guide/administration.md#opening-a-service) opens it.

## Flags
- `--lua-version=$_lv` — Prosody does not accept the newer [lua](#port-lua), so it uses
  [lua54](#port-lua54) and the `lua54-` libraries.
- `--with-lua-include=/usr/include/lua$_lv` — without it, configure finds the newer Lua's headers.
- `--idn-library=idn` — uses [libidn](#port-libidn); the default is ICU.
- `--with-random=getrandom` — the default reads `/dev/urandom`.
- `--no-example-certs` — certificates made at build time would have the same private key on every machine.
- `--add-cflags="$CFLAGS"` — with `--add-ldflags`, gives the C modules the tree's flags.

## Notes
Prosody refuses to start as root, so the service starts it as the `prosody` account.

The service skips itself until there is a chat account. Make one with `prosodyctl adduser <user>@<host>`.

`postinstall.sh` reads the account's numbers from `$PKG_ROOT/etc/passwd`. `getent` and `chown` by name
would use the running system's.
