## About
miniupnpc is a client library for the UPnP Internet Gateway Device protocol. A program uses it to
find the home router on the local network and ask it to forward a port or report the external
address. The games and peer-to-peer programs that can open their own port on a router link it,
among them [transmission](#port-transmission), [ddnet](#port-ddnet), [ppsspp](#port-ppsspp) and
[warzone2100](#port-warzone2100).

## Flags
- `-DUPNPC_BUILD_SHARED=ON` — Build the shared library `libminiupnpc.so`. With
  `-DUPNPC_BUILD_STATIC=OFF` no static archive is built beside it. Upstream builds both by
  default.
- `-DUPNPC_BUILD_SAMPLE=OFF` — Build none of the sample programs, so the package is the library
  alone. The samples are the `upnpc` client and `upnp-listdevices`, which a shared build would
  install as `upnpc-shared` and `upnp-listdevices-shared`. `-DUPNPC_BUILD_TESTS=OFF` likewise
  builds no tests.

## Notes
Upstream installs `external-ip.sh` whatever the options. It is a one-line wrapper that runs
`upnpc -s`. No build of this port installs a command by that name, because the sample installs
as `upnpc-shared` or `upnpc-static`. `build.sh` therefore removes the script.
