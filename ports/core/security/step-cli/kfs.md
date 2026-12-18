## About

`step-cli` is Smallstep's command-line tool for a private public-key infrastructure: your own
system of keys and certificates by which machines prove who they are to each other. Upstream
calls the program `step`. It does three kinds of work:

- it creates a certificate authority, the service that signs certificates (`step-cli ca init`);
- it requests, renews and revokes certificates from a running [step-ca](#port-step-ca);
- it inspects and converts keys, certificates and JWTs without one.

In KDOS it is the setup tool and the client of step-ca. step-ca is one root, trusted once,
that speaks ACME, the protocol by which a server requests and renews a certificate automatically.
A server such as [caddy](#port-caddy) therefore renews its certificates against it with the same
configuration it would use for a public CA.

## Flags

- `export CGO_ENABLED=1` — Builds with cgo, the part of Go that lets a Go program call C code.
  Upstream's `Makefile` leaves it off unless asked (`CGO_OVERRIDE`). Any C code the build
  compiles then takes the tree's `CGO_CFLAGS` and `CGO_LDFLAGS`, which the chroot exports.
- `-X main.Version=$version` — Stamps the release into `step-cli version`. Upstream's `Makefile`
  also stamps `main.BuildTime` with the date. The recipe leaves it unset, or every build would be
  a different binary.

## Notes

**The command is `step-cli`.** Upstream's name, `/usr/bin/step`, belongs to KDE's physics simulator
[step](#port-step), whose menu entry runs it, and kpkg refuses a path two packages own. The
program's own help and error messages still say `step`, because they are compiled in. Where they
print `step ca init`, the command to type is `step-cli ca init`.

The Go modules, the libraries step-cli is built from, come from the vendor bundle,
`step-cli-vendor-<version>.tar.xz`. `ports/fetch` makes the bundle with `go mod vendor` because
the recipe says `vendoring = go`. `build.sh` unpacks it into the source tree and builds with
`-mod=vendor`, offline. The bundle carries its own `sha256 =` line in the recipe, so a regenerated
bundle that resolves differently is refused; see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).

The bash and zsh completions, which let the shell finish a command when you press Tab, are
installed from upstream's `autocomplete/` directory, under the command's name.
`command-name.patch` binds them to `step-cli` instead of `step`. Bound to `step`, they would
complete the physics simulator's command and never this one.
