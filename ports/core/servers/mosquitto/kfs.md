## About
Mosquitto is a server for MQTT, the protocol that sensors and home devices use to report. It comes with
the clients `mosquitto_pub` and `mosquitto_sub`. With no configuration it answers only this machine.

## Flags
- `-DCMAKE_INSTALL_SYSCONFDIR=/etc` — the examples would go to `/usr/etc`.
- `-DWITH_HTTP_API=ON` — drops out with only a warning when [libmicrohttpd](#port-libmicrohttpd) is
  missing.
- `-DHTTP_API_DIR=` — the default is a text and not a path, and a listener without its own `http_dir`
  would refuse to start.
- `-DWITH_CTRL_SHELL=ON` — drops out with only a message when [libedit](#port-libedit) is missing.
- `-DWITH_PLUGIN_EXAMPLES=OFF` — they are built by default.

## Notes
The service skips itself until `/etc/mosquitto/mosquitto.conf` exists. To serve the network, write
`listener 1883` in it and open the `mqtt`
[firewall name](../../../../docs/kdos/02-user-guide/administration.md#opening-a-service).

`postinstall.sh` makes the `mosquitto` account, in `$PKG_ROOT`. Without it the server falls back to
`nobody`, which other services share.
