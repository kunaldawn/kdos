## About

croc sends a file or a directory from one machine to another. The sender is shown a code phrase,
and the receiver types it to collect the transfer.

On KDOS `/usr/bin/croc` is a small shell wrapper that runs the real binary with `--local`. That
option keeps the transfer to direct connections on the local network. Without it croc looks for
the peer on the local network and connects to its public relay on the internet at the same time.
It then carries the transfer over whichever answers first, without saying which.

The unwrapped binary is installed as `croc-relay`, for a transfer that is meant to go through the
relay.

## Flags

- `-tags croc_no_tailcat` — Selects croc's relay-only build. It leaves out the Tailcat transport,
  a WireGuard path that falls back to Tailscale's DERP relay servers. It also leaves out
  `croc ssh`, which is built on Tailcat and has no `--local` of its own. Most of the vendored
  Tailscale code those two pull in goes with them. `croc ssh` then answers that it is not
  supported in this build.
- `ts_omit_webclient`, `ts_omit_debugeventbus` — Tailscale's own feature tags, in the same `-tags`
  list. They leave out Tailscale's web client and its event-bus debug page. Both embed web assets
  that arrive minified, such as `htmx.min.js.gz`. With `croc_no_tailcat` nothing in the build
  imports either one; the tags keep them out even if croc reaches that code by another route.
- `-X main.Version=$version` — Asks the Go linker to set a variable, but croc's `main` package
  does not declare one of that name, and the linker ignores an `-X` that names no variable. The
  version `croc --version` prints is the constant in `src/version`, the source's own.
- `CGO_ENABLED=0` — Builds without cgo, the part of Go that links C code into a Go program.
  Upstream's own makefile does the same.

## Notes

croc is written in Go, and the Go modules it depends on come from the vendor bundle,
`croc-vendor-<version>.tar.xz`. `ports/fetch` makes that bundle with `go mod vendor`, and the
build uses it with `-mod=vendor` (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

The binary is built as `croc.bin` and installed under its other name, `croc-relay`. The manual
page, `croc.1`, describes the command as upstream ships it.

A `--local` send prints the receive command, and no `getcroc.com` link. That link, and the QR
code `--qr` draws of it, find the sender through the public relay, which a `--local` sender never
connects to, so the page it opens would find no sender. `local-no-web-link.patch` leaves the link
out when `--local` is given; `croc-relay` prints it.

On Linux and macOS a receiver refuses a code given on its command line, so that it never shows in
the process list, unless classic mode (`croc --classic`) is on; it takes the code from the
`CROC_SECRET` variable or asks for it. Upstream's sender still prints `croc <code>`, which such a
receiver rejects. `receive-command.patch` makes the sender print `CROC_SECRET=<code> croc` and,
under `On Windows:`, `croc <code>`, the form Windows accepts. A `--local` sender is found only by
local discovery, and a receiver without `--local` also tries the public relay, so the patch adds
`--local` to both commands when the sender has it: a `--local` send prints
`CROC_SECRET=<code> croc --local`. On KDOS the wrapper passes `--local` a second time, which croc
takes as the same flag. `kdos share` reads its code word out of the `CROC_SECRET=` line.

croc's local discovery ignores announcements from its own machine's addresses, so with `--local`
a receive on the machine that is sending finds no sender. The firewall rules `kdos share` needs
on both machines are in `/etc/nftables.conf`.

A `send` or a receive makes no request of its own for croc's latest release. Upstream starts a
background check with each of them, and `--local` does not stop it, so
`disable-update-check.patch` removes it. `croc update` answers, with no request, that the system
package manager updates croc, and it replaces nothing. `croc update --check` asks
`api.github.com` when it is run.
