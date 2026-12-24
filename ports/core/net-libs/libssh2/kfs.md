## About

libssh2 is a C library that implements the client side of SSH-2, the protocol for encrypted
logins to another machine. A program links it to open SSH sessions, authenticate, use channels,
and copy files with SCP and SFTP. It has no server side and no command-line programs of its own.
The `ssh` command on KDOS is OpenSSH's.

These ports depend on it:

- [curl](#port-curl), built in the same phase, `30_foundation`, links it for its `scp://` and
  `sftp://` URLs.
- [libgit2](#port-libgit2) uses it for SSH remotes.
- [rust](#port-rust) and [cargo-c](#port-cargo-c) use it through libgit2 and through their own
  `-sys` crates.
- [vlc](#port-vlc), [mc](#port-mc), [nmap](#port-nmap), [aria2](#port-aria2),
  [libvirt](#port-libvirt), [imhex](#port-imhex) and [gst-plugins-bad](#port-gst-plugins-bad)
  depend on it as well.

The `libssh2-sys` crate asks `pkg-config` for this library only when
`LIBSSH2_SYS_USE_PKG_CONFIG=1` is set. The `build.sh` files of rust and cargo-c both export it.
When the crate finds no library it compiles a copy of its own in silence; see
[rust](../../../../docs/kdos/05-developer/writing-ports.md#rust).

## Flags

- `--with-crypto=openssl` — choose the cryptography library libssh2 is built on. The default,
  `auto`, tries OpenSSL, libgcrypt, mbedTLS, WinCNG and wolfSSL in that order and takes the first
  it finds. [libgcrypt](#port-libgcrypt) and [mbedtls](#port-mbedtls) are ports too, in
  `41_system`. Once OpenSSL is named, it is the only backend configure looks for. A missing
  OpenSSL then stops configure with `Required dependencies are missing.` and there is no falling
  back to another library. OpenSSL is the same library that [curl](#port-curl), which links this
  one, uses for TLS.
- `--with-libz` — compress the SSH transport through [zlib](#port-zlib). The default, `auto`,
  turns compression off with a notice when zlib is not found. Naming it makes a missing zlib an
  error.
- `--disable-examples-build` — do not compile the example programs under `example/`, which upstream
  builds by default and never installs.
- `--disable-rpath` — write no run path into `libssh2.so`. A run path is a directory recorded in
  a library that tells the loader where to search for the libraries it needs. The switch belongs
  to gnulib's library-search macros, which configure uses to find OpenSSL and zlib. With it, the
  macros hard-code no directory they found a library in. Every library libssh2 links is in
  `/usr/lib`, the loader's default path, and the package lint warns on such an entry (see
  [What the package lint refuses](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)).

## Patches
The numbered patches are upstream's security fixes committed after 1.11.1. A CVE number is the
public identifier of one security flaw. The patches are the set Alpine carries, and `build.sh`
applies them in their numbered order: `01` CVE-2026-7598, `02` CVE-2026-55199, `03`
CVE-2026-55200, `05` CVE-2025-15661, `06` CVE-2026-58050, `07` CVE-2026-58051, `08`
CVE-2026-66032, `09` CVE-2026-66033, `10` CVE-2026-66034 and `11` CVE-2026-66035.

`04` adds the `LIBSSH2_UNCONST` macro from upstream's tree, which `05` uses and 1.11.1 lacks.
Each header names its upstream commit. A release past 1.11.1 carries every one of them, so a
version bump deletes the series.
