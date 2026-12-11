## About
termshark is a terminal interface for packet captures, written in Go. A packet capture is a
recording of network traffic, and termshark lets you browse one in the terminal. It draws the
packet list, the protocol tree and the hex view, which you can scroll and filter interactively.

termshark does no dissection (decoding of packets) of its own. It runs `tshark` from
[wireshark](#port-wireshark) and reads its PDML output (`tshark -T pdml`). wireshark in `depends`
is therefore a run-time dependency the program cannot do without: with no `tshark` on the `PATH`,
termshark stops at start with `Could not find tshark in your PATH`.

## Notes
The build is the canonical Go shape, with cgo off; cgo is the part of Go that lets a Go program
call C code. See
[go](../../../../docs/kdos/05-developer/writing-ports.md#go).

The Go modules termshark depends on come from the vendor bundle,
`termshark-vendor-<version>.tar.xz`. `ports/fetch` makes it by running `go mod vendor` at the top
of the source, which is what `vendoring = go` in the recipe asks for, and the bundle is held to its
own `sha256 =` line in the recipe; see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).
`build.sh` unpacks the bundle beside `go.mod` and builds with `-mod=vendor`, so the build reaches
no module proxy, the network service Go would otherwise download modules from.
