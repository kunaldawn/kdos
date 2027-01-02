## About
A TLS library. [glib-networking](#port-glib-networking), and so every GIO program, uses it, as do
[networkmanager](#port-networkmanager), [cups](#port-cups), [ffmpeg](#port-ffmpeg) and
[qemu](#port-qemu).

## Flags
- `gnutls_cv_dlopen_soname_works=yes` — configure tests `dlopen()` on libm's own library, which
  musl does not have. Without the answer, configure stops with `Unable to dlopen TPM2`.
- `--with-default-trust-store-pkcs11="pkcs11:"` — Take the trusted roots from p11-kit alone; see
  [TLS trust anchors](../../../../docs/kdos/03-architecture/security-model.md#tls-trust-anchors).
- `--with-zlib=link`, `--with-zstd=link`, `--with-brotli=link` — Link these libraries. With a
  working `dlopen()` the default is to open them at run time.
- `--with-tpm2=dlopen` — Open [tpm2-tss](#port-tpm2-tss) only when a program uses a TPM key.
- `--without-tpm`, `--disable-libdane` — TrouSerS and libunbound are not ports.
- `--enable-ktls` — Build kernel TLS offload. It stays off until `/etc/gnutls/config` sets
  `ktls = true`.

## Notes
- `build.sh` fails if configure did not find the three TPM libraries, or if `libgnutls.so.30` ended
  up linked to one, which would load the TPM stack in every program.
- The `sed` on `libtool` adds `--as-needed`, so a library the code does not use is not recorded.
