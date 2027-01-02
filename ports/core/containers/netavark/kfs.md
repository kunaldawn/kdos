## About
netavark sets up a podman network: the bridge, the addresses, and the nftables rules for address
translation and port forwarding. It starts [aardvark-dns](#port-aardvark-dns) for the names. Podman
runs it from `/usr/libexec/podman`.

## Notes
- **It compiles a protocol file with `protoc`** and its manual pages with `go-md2man`, so it depends on
  [protobuf](#port-protobuf) and [go-md2man](#port-go-md2man).
- **Its rules are in their own table**, `inet netavark`. The KDOS firewall replaces only `inet filter`,
  so a reload keeps the containers' rules; see
  [Adding your own rules](../../../../docs/kdos/02-user-guide/administration.md#adding-your-own-rules).
