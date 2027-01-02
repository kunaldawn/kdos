## About

[nng]{.idx} is a library for sending messages between programs without a server.
[kicad](#port-kicad) answers API requests over it, and [satdump](#port-satdump) streams samples. It
also installs `nngcat`.

## Notes

`series = 1` holds the port on nng 1.x. nng 2 drops headers and functions that kicad and satdump
use, so neither builds against it; see
[Filtering](../../../../docs/kdos/05-developer/writing-ports.md#filtering).
