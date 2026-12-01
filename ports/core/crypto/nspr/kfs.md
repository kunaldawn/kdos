## About
NSPR, the Netscape Portable Runtime, is the platform layer under [nss](#port-nss): threads, locks,
time, file and socket I/O, and name lookup, behind one API on every system Mozilla supports.
Firefox ESR, LibreWolf, Thunderbird, Chromium and Qt WebEngine link it, directly and through
NSS. It depends on nothing but the C library.

## Flags
- `--with-mozilla` — Build NSPR as Mozilla's own products expect it, with `MOZILLA_CLIENT`
  defined.
- `--with-pthreads` — Use POSIX threads as the thread system.
- `--enable-64bit` — Build the 64-bit library.
- `--enable-ipv6` — Compile in IPv6 support.
- `--enable-optimize`, `--disable-debug` — An optimised build, without NSPR's debug code.

## Notes
The source carries NSPR in a subdirectory, `nspr/`, and its configure is run from a separate
`build` directory. After the install `build.sh` removes the static libraries and two files of
NSPR's own build machinery that it installs into `/usr/bin`, `compile-et.pl` and
`prerr.properties`.

`pr/include/md/_linux.h` chooses the C library's features by testing `__GLIBC__`. A C library
that does not define it, musl among them, gets `poll()`, IPv6 sockets, `inet_ntop()`,
`gethostbyname2()` and `getaddrinfo()`, with `_PR_INET6_PROBE` testing once for an IPv6 kernel,
and `_PR_HAVE_LARGE_OFF_T`, so NSPR's 64-bit file calls go to plain `open`, `stat`, `fstat`,
`lseek` and `mmap` on musl's 64-bit `off_t`, as on the BSDs. The port therefore passes no `-D_PR_*`
flag and carries no patch; each such flag would only redefine a macro the header sets.
