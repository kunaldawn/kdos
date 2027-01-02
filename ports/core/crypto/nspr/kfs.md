## About
The platform layer under [nss](#port-nss): threads, files and sockets. The Mozilla programs,
Chromium and Qt WebEngine link it.

## Flags
- `--with-mozilla` — Build it as Mozilla's own programs expect.
- `--enable-64bit` — Without it, configure makes a 32-bit build.

## Notes
The source is in the subdirectory `nspr/`. On musl NSPR needs no `-D_PR_*` flag and no patch: its
`_linux.h` already picks the right features when `__GLIBC__` is not defined.
