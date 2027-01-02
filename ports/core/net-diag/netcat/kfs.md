## About
`nc`, which sends and receives raw data over TCP, UDP and UNIX sockets. This is OpenBSD's netcat with
Debian's port to Linux, and it has no TLS options.

## Flags
- `SRCS` — Adds `base64.c` from Alpine. `socks.c` calls `b64_ntop()`, which musl does not have.
- `-DIPTOS_DSCP_VA=0xb0` — musl's headers lack this constant, which `nc -T` uses.
- `-DDEBIAN_VERSION` — The version that `nc -h` prints.

## Patches
- `b64.patch` — Declares `b64_ntop()` in `socks.c`, for which musl has no prototype.

## Notes
Apply every patch of `debian/patches/series` first, and `b64.patch` last.
