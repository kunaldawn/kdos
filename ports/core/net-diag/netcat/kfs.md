## About
netcat, run as `nc`, is a small tool for sending and receiving raw data over the network. It opens
TCP, UDP and UNIX socket connections or listens on them, and copies standard input and output
across. People use it to test whether a port is reachable, to talk to a service by hand and to
move data between two machines.

This port is OpenBSD's netcat as Debian maintains it for Linux. The source is Debian's packaging
repository, which holds the OpenBSD code and the patch series that ports it to Linux through
[libbsd](#port-libbsd). Two files from Alpine's netcat-openbsd package make it build against musl,
the C library KDOS uses.

## Flags
- `SRCS` — lists the C files that `make` compiles. The `Makefile`, as Debian's patch series leaves
  it, builds `netcat.c`, `atomicio.c` and `socks.c`. `build.sh` adds `base64.c`, Alpine's copy of
  the BIND functions `b64_ntop()` and `b64_pton()`. It is needed because `socks.c` calls
  `b64_ntop()` to encode the user name and password it sends to an HTTP CONNECT proxy, and musl
  has no such function.
- `-DIPTOS_DSCP_VA=0xb0` — defines the DSCP value for the `va` keyword of `nc -T`, the Voice Admit
  codepoint of RFC 5865. DSCP is a field in a packet's header that marks its traffic class.
  `netcat.c` names the constant in its table of TOS keywords, and musl's `<netinet/ip.h>` does not
  define it, so the recipe supplies it.
- `-DDEBIAN_VERSION` — sets the version string that `nc -h` prints as "Debian patchlevel".
  Debian's own `debian/rules` sets it from the package version, and here it is `$version-$debrev`.

## Patches
- `b64.patch` — Declare `b64_ntop()` beside the other prototypes near the top of `socks.c`, because musl's `<resolv.h>` has no prototype for it and GCC rejects a call to an undeclared function.

## Notes
`build.sh` applies every patch in `debian/patches/series`, in order, and then Alpine's
`b64.patch`. The series includes `build-without-TLS-support.patch`, so this `nc` has none of
OpenBSD's TLS options and links no TLS library.

The program installs as `/usr/bin/nc`, where Debian names it `nc.openbsd`.

The licence texts go in `/usr/share/licenses/netcat`. It holds two files:

- `copyright`, a copy of the source's `debian/copyright`, with the BSD-2-Clause and BSD-3-Clause
  texts;
- `base64-COPYRIGHT`, the ISC and IBM notices that open Alpine's `base64.c`.

The IBM grant has no SPDX identifier, the standard short name for a licence, so the recipe names
it `LicenseRef-IBM-DNS`.
