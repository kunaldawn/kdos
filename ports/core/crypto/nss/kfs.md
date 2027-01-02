## About
Mozilla's security libraries. The Mozilla programs build on it. [chromium](#port-chromium) and
[qt6-qtwebengine](#port-qt6-qtwebengine) use it for the user's certificates, and
[libreoffice](#port-libreoffice) for signing.

## Flags
- `BUILD_OPT=1`, `USE_64=1` — Without them NSS makes a debug build, and a 32-bit one.
- `NSS_USE_SYSTEM_SQLITE=1` — Use the [sqlite](#port-sqlite) port, not the copy in the source.
- `NSS_ENABLE_WERROR=0` — Unset, NSS turns on `-Werror`.
- `NSS_DISABLE_GTESTS=1` — Build no tests.
- `DSO_LDOPTS="-shared -m64 -Wl,--gc-sections -Wl,-z,defs $LDFLAGS"` — NSS's own defaults plus the
  tree's `LDFLAGS`, which NSS gives to its programs only.
- `XCFLAGS="$CFLAGS"` — NSS takes compiler flags from this variable, not from `CFLAGS`.

## Patches
- `nss-standalone.patch` — Builds against the installed [nspr](#port-nspr), and adds the `nss.pc` and `nss-config` that other packages look for.

## Notes
- NSS has no install target. `build.sh` copies from `dist/Linux*`, whose name holds the kernel
  version of the build machine.
- Install each `.chk` file beside its library. Without it, NSS does not load the library in FIPS mode.
- `libnssckbi.so` is a link to p11-kit's trust module, so NSS programs trust the system's roots; see
  [TLS trust anchors](../../../../docs/kdos/03-architecture/security-model.md#tls-trust-anchors).
