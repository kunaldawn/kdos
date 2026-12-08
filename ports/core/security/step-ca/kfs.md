## About

step-ca is Smallstep's private certificate authority. A certificate authority, or CA, is a
service that signs the certificates machines use to prove who they are. step-ca is an online CA:
it issues X.509 and SSH certificates over its own API and over ACME, the protocol by which a
server requests and renews a certificate automatically. Any ACME client, [caddy](#port-caddy)
among them, can therefore obtain and renew certificates from it on a network with no route to a
public CA.

You set it up and drive it with the [step-cli](#port-step-cli) command. The package adds a
service script, `89_step-ca`, that runs it as root from `/etc/step-ca`. The
[Services](../../../../docs/kdos/02-user-guide/administration.md#services) table says how to set
it up.

## Flags

- `export CGO_ENABLED=1` — Builds with cgo, the part of Go that lets a Go program call C code.
  step-ca's PKCS#11 and YubiKey PIV key stores are compiled only with cgo (their files carry
  `//go:build cgo`). Without it they compile out silently, and a `kms` block in `ca.json` naming
  either fails only when the CA starts. The YubiKey store talks to the key through
  [pcsc-lite](#port-pcsc-lite), which is in `depends`.
- `-X main.Version=$version` — Stamps the release into `step-ca version`. Upstream's `Makefile`
  also stamps `main.BuildTime`. The recipe leaves it unset, so two builds of one release are the
  same binary.

## Notes

The Go modules, the libraries step-ca is built from, come from the vendor bundle,
`step-ca-vendor-<version>.tar.xz`. `ports/fetch` makes the bundle with `go mod vendor` because the
recipe says `vendoring = go`. `build.sh` unpacks it and builds with `-mod=vendor`, offline. See
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).

`build.sh` writes the service script, `/etc/init.d/89_step-ca.sh`. The script sets
`STEPPATH=/etc/step-ca` and skips itself, with a `[SKIP]` line, until two files exist there:

- `config/ca.json`, which `sudo STEPPATH=/etc/step-ca step-cli ca init` writes;
- `password.txt`, which holds the CA key's password. step-ca reads it with `--password-file`
  instead of asking for it at a console.

Once both exist, the script starts the CA under the service supervisor, so a crashed CA is
restarted. Other machines reach it only after the firewall's `https` name is opened, when the CA
listens on 443 (see
[Opening a service](../../../../docs/kdos/02-user-guide/administration.md#opening-a-service)).
