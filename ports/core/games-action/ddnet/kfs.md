## About

[DDNet]{.idx} is a cooperative online racing game built on Teeworlds. The port installs the client
`DDNet`, the server `DDNet-Server`, and the map and demo tools under `/usr/lib/ddnet`.

## Flags

- `-DINFORM_UPDATE=OFF` — show no notice of a newer version in the start menu.
- `-DWEBSOCKETS=ON` — also speak `ws://` addresses, through [libwebsockets](#port-libwebsockets).
- `-DUPNP=ON` — let a hosted server open its port on the router, through [miniupnpc](#port-miniupnpc).

## Notes

Unpack the vendor bundle at the top of the source, above `build/`: CMake runs cargo in `build/`, and
cargo looks for its configuration upwards from there.

`build.sh` writes its own desktop entry, because upstream's has no `StartupWMClass`. The window's app
id is `DDNet`, the name of the executable.
