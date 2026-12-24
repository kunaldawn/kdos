## About
iputils is a set of network test programs: `ping`, `arping`, `tracepath` and `clockdiff`. `ping`
sends a small message to another machine and reports whether a reply comes back. The message
travels by ICMP, the Internet's protocol for control and error messages.

On KDOS `ping` needs no privilege. It opens an ICMP datagram socket, which `/etc/sysctl.conf` lets
every user do through the setting `net.ipv4.ping_group_range`. See
[setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries).

## Flags
- `-DNO_SETCAP_OR_SUID=true` — installs every program without a setuid bit or a file capability,
  the two ways a program file can carry more privilege than the user who starts it. `ping` needs
  neither on a kernel with ICMP datagram sockets; `arping` and `clockdiff` are run as root.
- `-DUSE_IDN=false` — builds without internationalised domain names (IDN), which are host names
  with non-ASCII characters. With IDN on, `ping`, `tracepath` and `arping` pass `AI_IDN` to
  `getaddrinfo`, the C library function that looks a name up. `AI_IDN` is a glibc extension, and
  musl, the C library KDOS uses, rejects it with `EAI_BADFLAGS`. In `ping` and `tracepath` every
  lookup then fails with `Invalid flags`, a numeric address included. Without IDN a host name is
  looked up as written, and a non-ASCII name must be given in its `xn--` form.
- `-DUSE_GETTEXT=false` — builds no message catalogues, the files that hold a program's messages
  in other languages. The programs print English.
- `-DBUILD_MANS=false` — skips building the manual pages, which is done with DocBook XSL. The
  release tarball carries them already built under `doc/`, and `build.sh` installs those.
- `-DSKIP_TESTS=true` — leaves upstream's `test` directory out of the build. The recipe runs no
  tests.
