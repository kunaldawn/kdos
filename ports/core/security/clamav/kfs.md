## About

ClamAV is an open-source anti-virus engine: it scans files for known malware by comparing them
with a database of signatures. The package holds:

- `libclamav`, the scanning library;
- `clamscan`, for scanning on demand;
- the `clamd` daemon (a program that runs in the background) with its client `clamdscan`;
- `clamonacc`, for scanning files as they are opened;
- `freshclam`, which downloads the signature databases;
- `sigtool`, `clambc`, `clamdtop` and `clamconf`.

Part of `libclamav` is written in Rust. Its crates, as Rust calls its libraries, come vendored in
upstream's own release tarball, under `.cargo/vendor`.

The package ships no signature database. `clamscan` and `clamd` refuse to scan without one. To
get it, run `freshclam` once as root on a machine with a network: it fetches the database into
`/var/lib/clamav`.

## Flags

- `export CARGO_HOME="$SRC_ROOT/.cargo"`, `export RUSTFLAGS="-C target-feature=-crt-static"`,
  `export CARGO_NET_OFFLINE=true` — The tree's [rust](../../../../docs/kdos/05-developer/writing-ports.md#rust)
  build shape. It is set in the environment because cargo, Rust's build tool, is run by ClamAV's
  CMake rather than by the recipe. The `RUSTFLAGS` line makes the Rust part link against musl,
  the C library, dynamically, as the C part does. ClamAV's `FindRust` passes `--offline` to cargo
  whenever `.cargo/vendor` exists, so the crates are taken from the tarball.
- `-DCMAKE_SKIP_INSTALL_RPATH=ON` — Installs the programs and libraries with no `RPATH`, which is
  a library search path recorded inside a binary. Upstream sets the install `RPATH` to the
  library directory, `/usr/lib`, and the loader searches that directory anyway.
- `-DAPP_CONFIG_DIRECTORY=/etc/clamav` — Sets where `clamd.conf`, `freshclam.conf` and the rest
  are read from. Upstream's default is `etc` under the prefix, which would be `/usr/etc`. The
  certificates `freshclam` checks database signatures against follow this setting, into
  `/etc/clamav/certs`.
- `-DDATABASE_DIRECTORY=/var/lib/clamav` — Sets where the signature databases live. Upstream's
  default is `share/clamav` under the prefix, `/usr/share/clamav`. The databases are files
  `freshclam` downloads and replaces at run time, not files of the package.
- `-DBYTECODE_RUNTIME=interpreter` — Runs bytecode signatures in ClamAV's own interpreter. This is
  upstream's default, named. The alternative, the LLVM JIT, accepts only LLVM 8 to 13, and the
  tree's [llvm](#port-llvm) is newer.
- `-DENABLE_APP=ON`, `-DENABLE_CLAMONACC=ON` — Build the programs, and on Linux `clamonacc`, as
  upstream does by default.
- `-DENABLE_MILTER=OFF` — Builds no `clamav-milter`. It needs sendmail's `libmilter`, which is not
  a port.
- `-DENABLE_SYSTEMD=OFF` — Installs no systemd unit files, because KDOS has no systemd (see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).
- `-DENABLE_UNRAR=ON` — Builds and installs `libclamunrar`, so ClamAV can look inside RAR
  archives. Upstream's default.
- `-DENABLE_EXTERNAL_MSPACK=ON` — Links the [libmspack](#port-libmspack) port for CAB and CHM
  archives instead of ClamAV's own copy, `libclammspack`.
- `-DENABLE_JSON_SHARED=ON` — Links [json-c](#port-json-c) as a shared library. Upstream's
  default.
- `-DHAVE_SYSTEM_LFS_FTS=ON` — Answers in advance the configure test for a working `fts(3)` with
  large-file support. `fts` is the set of C functions that walk a directory tree. musl has no
  `fts`, and the test links no `libfts`, so the test fails even with musl-fts installed, and
  `clamonacc` would then build its own copy, `misc/fts.c`. With the answer set, `clamonacc` uses
  [musl-fts](#port-musl-fts) instead, which `link-fts.patch` links.
- `-DENABLE_MAN_PAGES=ON` — Installs the manual pages. Upstream's default on Linux.
- `-DENABLE_DOXYGEN=OFF`, `-DENABLE_EXAMPLES=OFF`, `-DENABLE_TESTS=OFF` — Build no API
  documentation, no example programs and no unit tests.
- `-DENABLE_STATIC_LIB=OFF`, `-DENABLE_SHARED_LIB=ON` — Build `libclamav` and `libfreshclam` as
  shared libraries only. Both are upstream's defaults.

## Patches

- `link-fts.patch` — Alpine's patch: adds `fts` to the libraries `clamonacc` links. With `HAVE_SYSTEM_LFS_FTS` set, `clamonacc` calls `fts_open()` and the rest from the system, and on musl those functions are in `libfts`, not in the C library.

## Notes

`build.sh` deletes `clamsubmit` and its manual page. The program does nothing but upload a sample
to Cisco's servers.

Upstream installs only `.sample` configuration files, which are never read, and `freshclam`
refuses to start without a configuration. `build.sh` therefore writes a three-line
`/etc/clamav/freshclam.conf`. The lines name the database directory, the `clamav` account as
`DatabaseOwner`, and `database.clamav.net` as the mirror.

`postinstall.sh`, the script that runs after the package is installed, creates the `clamav` group
and system account (home `/var/lib/clamav`, no login shell) unless they exist, and gives the
account the database directory. The account matters because `freshclam` run as root switches to
it, and exits if it is missing. The script writes under `PKG_ROOT`, so it also works when
`kpkgadd` installs into a root that is not the running one.
