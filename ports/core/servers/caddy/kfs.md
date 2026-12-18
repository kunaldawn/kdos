## About

Caddy is a web server and reverse proxy written in Go. A reverse proxy takes requests from
browsers and passes them on to another server behind it. Caddy also manages its own TLS
certificates, the files that let a browser connect over HTTPS. It builds as one static binary with
its standard modules compiled in.

In KDOS it puts the offline library on the local network (LAN). The shipped `Caddyfile`, Caddy's
configuration file, has one site, on port 8443. That site proxies to
[kiwix-tools](#port-kiwix-tools)' `kiwix-serve`, the offline library, which it expects on
`localhost:8080`, and so serves it over HTTPS to any browser on the LAN.

There is no service script. You start Caddy by hand with
`caddy run --config /etc/caddy/Caddyfile`. Other machines reach it once the firewall's `caddy`
name is on (see
[Syncing and serving on the network](../../../../docs/kdos/02-user-guide/administration.md#syncing-and-serving-on-the-network)).
That name opens TCP 8443 and nothing else, so a site moved to another port needs a rule of its own
in `/etc/nftables.d`.

## Notes

The shipped `Caddyfile` is the file of that name beside the recipe, which `build.sh` installs as it
is. A file in the port's directory is part of the recipe hash, so an edit to it rebuilds the
package. It can also carry the comments a reader of `/etc/caddy/Caddyfile` needs, which a recipe
may not.

A certificate authority (CA) is the body that signs a certificate so that browsers trust it, and
ACME is the protocol a server uses to ask a CA for one. For a site with a public domain name,
Caddy's default is to get its certificate from a public ACME CA, Let's Encrypt first. On a machine
with no route to the internet every such attempt fails, and the site has no certificate to serve.

The shipped `Caddyfile` therefore uses `local_certs` and `tls internal`. With them the
certificates come from Caddy's own local CA, which needs nothing outside the machine. A browser
warns about a CA it does not know; the answer is to trust that one root certificate, and TLS stays
on. `auto_https disable_redirects` turns off Caddy's automatic HTTP-to-HTTPS redirects. A private
CA shared by several machines is [step-ca](#port-step-ca)'s job; Caddy can renew against it over
ACME.

The Go modules, the libraries Caddy is built from, come from the vendor bundle,
`caddy-vendor-<version>.tar.xz`. `ports/fetch` makes that bundle with `go mod vendor` because the
recipe says `vendoring = go`. `build.sh` unpacks it and builds with `-mod=vendor`, so the build
needs no network. See [Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).

The manual pages are written by the binary the build has just made: `caddy manpage --directory`
generates one page for each Caddy command, in section 8.
