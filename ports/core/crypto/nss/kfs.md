## About
NSS, Mozilla's Network Security Services, is a set of security libraries. It provides TLS (the
protocol that encrypts a network connection, as in HTTPS), certificate handling, and PKCS #11, a
standard interface through which a program uses keys held in a smart card, a hardware token or a
software store.

Several ports in KDOS need it:

- The Mozilla programs build on it: [firefox-esr](#port-firefox-esr),
  [librewolf](#port-librewolf) and [thunderbird](#port-thunderbird).
- [chromium](#port-chromium) and [qt6-qtwebengine](#port-qt6-qtwebengine) do their TLS with
  BoringSSL, Google's fork of OpenSSL. They use NSS for the user's certificate and key database
  and for PKCS #11 tokens.
- [libreoffice](#port-libreoffice)'s signing, [volume_key](#port-volume_key) and
  [libcacard](#port-libcacard) build on it too.

NSS runs on [nspr](#port-nspr) and keeps certificate databases in SQLite. The port installs the
libraries, the headers, `nss.pc` and `nss-config`, and the tools `certutil`, `cmsutil`, `crlutil`,
`modutil`, `pk12util`, `signver` and `ssltap`.

## Flags
- `BUILD_OPT=1` — Makes an optimised build (`-O2`) without the debug code. NSS's own build system
  has no configure script, so every choice is a variable passed to `make`, as all the flags here
  are.
- `USE_64=1` — Makes the 64-bit build.
- `NSPR_INCLUDE_DIR=/usr/include/nspr` — Tells the build where the installed NSPR's headers are.
  With the patch, NSS builds against the [nspr](#port-nspr) port instead of an NSPR source tree
  beside its own.
- `USE_SYSTEM_ZLIB=1`, `ZLIB_LIBS=-lz` — Links the system [zlib](#port-zlib) rather than compiling
  the copy NSS carries. Linux's platform file sets the same values.
- `NSS_USE_SYSTEM_SQLITE=1` — Links the system [sqlite](#port-sqlite) for the certificate and key
  databases, rather than building NSS's own copy.
- `NSS_ENABLE_WERROR=0` — Stops NSS from turning compiler warnings into errors. Left unset, NSS
  turns on `-Werror` for any GCC from 4.8 on, so a warning that a newer compiler adds stops the
  build.
- `NSS_DISABLE_GTESTS=1` — Builds no GoogleTest suites, which are NSS's tests written for Google's
  C++ test framework.
- `DSO_LDOPTS="-shared -m64 -Wl,--gc-sections -Wl,-z,defs $LDFLAGS"` — Sets the link options of
  every shared library. The value is NSS's own Linux defaults (`-shared`, the architecture flag,
  `--gc-sections` and `-z defs`) with the tree's `LDFLAGS` added. It is needed because NSS links
  its programs with `LDFLAGS`, but its shared libraries with `DSO_LDOPTS` alone.
- `XCFLAGS="$CFLAGS"` — Adds the tree's `CFLAGS` to every compile. NSS's build reads compiler
  flags from this variable, not from `CFLAGS`.

## Patches
- `nss-standalone.patch` — Xi Ruoyao's patch, as its header says. It does two things. It builds NSS without an NSPR source tree beside it (its `nss_build_all` target skips `build_nspr`). It also adds a `config` directory that generates `nss.pc` and `nss-config`, with NSS's version read from `nss.h` and the minimum NSPR version from `automation/release/nspr-version.txt`. Upstream installs neither file, and a consumer's configure script looks for NSS through them.

## Notes
NSS has no install target, so `build.sh` copies the files it wants from `dist/`. The libraries
are under a directory named for the build host,
`dist/Linux<kernel major.minor>_x86_64_gcc_glibc_PTH_64_OPT.OBJ/`. NSS writes `glibc` in that name
whatever the C library is. The copies use the glob `Linux*` because the kernel release in the name
is the build machine's.

The `.chk` files are installed beside the libraries they sign. They hold the self-test signatures
of `libsoftokn3`, `libfreebl3`, `libfreeblpriv3` and `libnssdbm3`. In FIPS mode, which
restricts NSS to the algorithms the US FIPS 140 standard approves, NSS refuses to load a library
whose signature is missing.

`libnssckbi.so` is the module NSS loads as its Builtin Roots, the list of certificate authorities
it trusts. NSS's own copy carries Mozilla's root list compiled in. The port removes it and
installs in its place a symlink to p11-kit's trust module, `pkcs11/p11-kit-trust.so`. A program
that uses NSS's builtin roots then trusts the same anchors as GnuTLS and the rest of the system;
see [TLS trust anchors](../../../../docs/kdos/03-architecture/security-model.md#tls-trust-anchors).
Firefox, LibreWolf and Thunderbird compile their builtin roots into the browser itself and keep
their own store.
