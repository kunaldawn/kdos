## About
Caddy is a web server that also passes requests on to other servers, and looks after its own HTTPS
certificates. Our `Caddyfile` puts the offline library of [kiwix-tools](#port-kiwix-tools) on the local
network, on port 8443. There is no service; you
[start it by hand](../../../../docs/kdos/02-user-guide/administration.md#syncing-and-serving-on-the-network).

## Notes
Keep `local_certs` and `tls internal` in the `Caddyfile`. By default Caddy asks a public authority for a
certificate, and with no internet the site gets none. A browser warns about Caddy's own authority until
you trust its root certificate.

The firewall name `caddy` opens port 8443 only.

The manual pages come from the program just built, so `build.sh` runs it.
