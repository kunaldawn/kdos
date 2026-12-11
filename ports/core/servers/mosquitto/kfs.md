## About

Eclipse Mosquitto is an MQTT broker. MQTT is a publish-and-subscribe messaging protocol, and the
broker is the message server that sensors, microcontrollers and home-automation devices report
to. The package also brings the `mosquitto_pub` and `mosquitto_sub` clients, `libmosquitto`, and
`mosquitto_ctrl` for administering a running broker. A broker on the machine makes a sensor
network testable with no cloud account.

The package adds a service script, `73_mosquitto`. It runs the broker under the supervisor, the
program that starts a service and starts it again if it stops, once
`/etc/mosquitto/mosquitto.conf` exists and is not empty; see
[Services](../../../../docs/kdos/02-user-guide/administration.md#services).

## Flags

- `-DCMAKE_INSTALL_SYSCONFDIR=/etc` — Install the example configuration under `/etc/mosquitto`
  rather than `/usr/etc`.
- `-DWITH_WEBSOCKETS=ON`, `-DWITH_WEBSOCKETS_BUILTIN=ON` — Build MQTT over WebSockets, using
  Mosquitto's own WebSocket code rather than libwebsockets; both are upstream's defaults. The
  broker listens for WebSockets only where a listener is configured with `protocol websockets`.
- `-DWITH_DOCS=ON` — Build the manual pages from DocBook with `xsltproc`, which is why
  [libxslt](#port-libxslt) and [docbook-xsl](#port-docbook-xsl) are in `depends`. Upstream's
  default.
- `-DWITH_TESTS=OFF` — Build no tests, which upstream builds by default against GoogleTest.
- `-DWITH_TLS=ON` — Build TLS (encrypted) listeners and clients, on [openssl](#port-openssl);
  upstream's default.
- `-DWITH_HTTP_API=ON` — Build the broker's HTTP API listener, on
  [libmicrohttpd](#port-libmicrohttpd). The library is found through pkg-config, and the
  listener is dropped with only a `microhttpd not found, disabling WITH_HTTP_API` warning when it
  is missing, which is why libmicrohttpd is in `depends`.
- `-DHTTP_API_DIR=` — Empty the directory the HTTP API serves files from by default. Its cache
  default is the literal string "Default http_api directory". An `http_api` listener with no
  `http_dir` of its own would `realpath()` that string, fail, and refuse to start.
- `-DWITH_PLUGIN_PERSIST_SQLITE=ON` — Build the plugin that keeps the broker's persistent state
  (messages, retained messages, client sessions) in [sqlite](#port-sqlite); upstream's default. It
  is a required `find_package`, so a missing sqlite stops configure.
- `-DWITH_CTRL_SHELL=ON` — Build `mosquitto_ctrl`'s interactive shell, upstream's default. It
  needs a line-editing library. The build looks for one and drops the shell when it finds
  none, with only a `Could not find libedit or readline library` line in the configure output.
  With libedit and readline both installed it takes [libedit](#port-libedit)'s
  `editline/readline.h` ahead of readline.
- `-DWITH_PLUGIN_EXAMPLES=OFF` — Build none of the example plugins, which are on by default.
- `-DWITH_SYSTEMD=OFF` — Build without systemd notification; KDOS has no systemd (see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).
- `-DWITH_SRV=OFF` — The clients do no DNS SRV lookup of the broker; upstream's default.
- `-DWITH_DLT=OFF` — No logging to the GENIVI Diagnostic Log and Trace daemon; upstream's default.

## Notes

The install writes only examples into `/etc/mosquitto`: `mosquitto.conf.example`, and
`aclfile.example`, `pskfile.example` and `pwfile.example` for access lists, TLS pre-shared keys and
passwords.

With no configuration at all the broker listens on loopback alone, which means only programs on
the same machine can reach it. For that you can run `mosquitto` by hand, so the service skips
itself until `/etc/mosquitto/mosquitto.conf` exists and is not empty. Writing that file is how an
administrator says devices on the LAN are meant to reach the broker: a `listener 1883` line in it,
and the firewall's `mqtt` name switched on.

`postinstall.sh`, the script that runs when the package is installed, creates the `mosquitto`
group and system account (home `/var/lib/mosquitto`, no login shell) unless they exist. Started as
root, the broker drops to that account. Without it Mosquitto falls back to `nobody`, which every
other daemon asking for an unprivileged account shares.

Everything is written under `PKG_ROOT`, the root the package is being installed into, so an
install into another root, such as an A/B update, gets the account too. The guard reads that
root's `/etc/group` and `/etc/passwd` itself, because `getent` would answer for the running system
instead. The package carries the home directory and `postinstall.sh` gives it to the account, so a
configuration that turns persistence on can name `persistence_location /var/lib/mosquitto/`.

cJSON is a required dependency with no option of its own (`find_package(cJSON REQUIRED)`);
[cjson](#port-cjson) is in `depends`.
