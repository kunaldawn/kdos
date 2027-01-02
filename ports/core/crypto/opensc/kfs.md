## About
The PKCS#11 module for smart cards. Without it, [pcsc-lite](#port-pcsc-lite) sees a card and no
program can use its keys. [p11-kit](#port-p11-kit) finds it through the file `opensc.module`.

## Flags
- `--disable-strict` — Leave out `-Werror`. OpenSSL 4.1 deprecates `ASN1_STRING_length`, and that
  warning would stop the build.
- `--enable-openssl`, `--enable-zlib`, `--enable-readline` — At the default, `detect`, a missing
  library is left out without an error.
- `--enable-man` — Build the manual pages.
- `--with-xsl-stylesheetsdir=/usr/share/xml/docbook/xsl-stylesheets-nons-1.79.2` — configure does not
  search the directory where [docbook-xsl](#port-docbook-xsl) installs.
- `--disable-notify` — Leave out the desktop notifier.
- `--disable-openpace` — OpenPACE is not a port.
- `--disable-cmocka` — Leave out the unit tests.

## Notes
- The stylesheet directory has docbook-xsl's version in its name. When that port moves, change the
  path here, or configure stops at the `xsl-stylesheets` check.
- `make install` puts three files of the notifier in place even with `--disable-notify`. `build.sh`
  removes them without `-f`, so the build fails when a release stops installing one.
