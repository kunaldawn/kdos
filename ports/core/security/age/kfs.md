## About

age is a small tool that encrypts files, so that only the people you choose can read them. Its
keys are short and explicit, and it has no configuration options. An age recipient, the public
key a file is encrypted to, is a short line (`age1…`) that can be read out over a phone. A file
can be encrypted to several recipients, to SSH public keys, or to a passphrase.

The package holds four commands, each with its manual page:

- `age`, the encryption tool itself;
- `age-keygen`, which makes the keys;
- `age-inspect`, which prints an encrypted file's recipient types and size breakdown without
  decrypting it;
- `age-plugin-batchpass`, a plugin for passphrase encryption that takes the passphrase from the
  environment rather than a terminal.

## Flags

- `-X main.Version=v$version` — Stamps the release number into the programs, so that `--version`
  prints it. `-X` is the Go linker option that sets a string variable. The variable
  overrides the module version Go records, and a build from a tarball without git history has no
  such version to record. Upstream's comment on the variable asks for the form `v1.2.3`, which is
  why the value starts with `v`.

## Notes

The Go modules, the libraries age is built from, come from the vendor bundle,
`age-vendor-<version>.tar.xz`. `ports/fetch` makes that bundle with `go mod vendor` because the
recipe says `vendoring = go`. `build.sh` unpacks it and builds with `-mod=vendor`, so the build
runs offline. See
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).

The loop in `build.sh` builds each command from `./cmd/<name>` and installs it with its manual
page from `doc/<name>.1`. A command added upstream reaches the package only when its name is
added to the loop, and the build fails if a listed command has no page.
