## About
netavark is podman's network backend, the program that sets up networking for a container. When a
container joins a podman network, netavark does the following:

- It creates the bridge and the veth pair. A bridge is a virtual network switch, and a veth pair
  is a virtual cable with one end in the container and one end on the bridge.
- It assigns the addresses.
- It writes the NAT and port-forwarding rules with the nftables firewall driver that
  [containers-common](#port-containers-common)'s `containers.conf` selects. NAT, network address
  translation, rewrites the addresses on packets as they pass.
- It starts [aardvark-dns](#port-aardvark-dns) for name resolution between containers.

Podman runs it as a helper, so the port installs it at `/usr/libexec/podman/netavark`, a directory
podman searches for its helper binaries, with its manual pages.

## Notes
netavark is built from a vendor bundle, `netavark-vendor-<version>.tar.xz`: an archive of the Rust
crates (libraries) it depends on, so that the build needs no network. `ports/fetch` makes it with
`cargo vendor`; see [Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).

Three other ports take part in the build or at run time:

- netavark's build script compiles `src/proto/proxy.proto`, the protocol of the DHCP proxy, with
  `protoc`, which is why [protobuf](#port-protobuf) is in `depends`.
- The manual pages are converted from Markdown with [go-md2man](#port-go-md2man) by
  `docs/Makefile`.
- The `nft` program of [nftables](#port-nftables) is what the firewall driver runs.

netavark writes its rules into a table of its own, `inet netavark`, beside the system firewall's.
The firewall's ruleset replaces only its own `inet filter` table, so a reload of the firewall
leaves rootful containers' address translation in place. See
[Adding your own rules](../../../../docs/kdos/02-user-guide/administration.md#adding-your-own-rules).
