## About
doggo is a command-line DNS client in Go, in the manner of `dig`. DNS is the system that turns a
host name into a network address, and a DNS client lets you put a question to a name server and
read its reply. doggo sends a query over UDP, TCP, DoT, DoH, DoQ or DNSCrypt and prints the answer
as a table or as JSON.

It is built from its
[Go vendor bundle](../../../../docs/kdos/05-developer/writing-ports.md#vendoring),
an archive of the Go modules it depends on, with cgo off. cgo is the part of Go that lets a Go
program call C code.

## Flags
- `-X` — sets the string variable `main.buildVersion` to `v$version` at link time. doggo prints
  the variable for `doggo --version` and puts it in the User-Agent it sends to the Globalping
  service. Left unset, it reads `unknown`. Upstream's own makefile sets both it and
  `main.buildDate`. `build.sh` sets the version alone, so `doggo --version` prints `unknown` for
  the date.

## Notes
`build.sh` runs the binary it has just built, as `./doggo completions bash|zsh|fish`, to write the
three shell completion files it installs. doggo handles the `completions` word before it reads any
configuration.
