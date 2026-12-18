## About
OpenSC lets programs use the keys on a smart card. Its main part is `opensc-pkcs11.so`, a
PKCS #11 module: a library with the standard interface programs use to reach keys held in a card
or token. The module speaks PIV, CAC, OpenPGP cards and many national eID cards to the reader that
[pcsc-lite](#port-pcsc-lite) and [ccid](#port-ccid) reach. Without it a card is visible to
`pcscd`, pcsc-lite's daemon, and useless to everything else.

Its `opensc.module` file registers the module with [p11-kit](#port-p11-kit), so GnuTLS programs
see the card's certificates and openconnect accepts a `pkcs11:` URI.
`ssh -I /usr/lib/opensc-pkcs11.so` uses the card's keys; see
[Thunderbolt, phones, smart cards and firmware updates](../../../../docs/kdos/02-user-guide/administration.md#thunderbolt-phones-smart-cards-and-firmware-updates).

The port also installs the card tools, `opensc-tool`, `pkcs11-tool`, `pkcs15-tool`,
`pkcs15-init`, `piv-tool` and the rest, with their manual pages and bash completions.

## Flags
- `--disable-strict` — Builds without upstream's strict mode, which adds `-Werror` to
  `-Wall -Wextra` and so turns every compiler warning into an error. OpenSSL 4.1 deprecates
  `ASN1_STRING_length`, and the warnings that gives would stop the build.
- `--enable-openssl`, `--enable-zlib`, `--enable-readline`, `--enable-pcsc` — Turn on four
  optional parts by name. For the first three, configure's default is `detect`: a missing library
  is left out and configure goes on. Named `yes`, a missing library stops configure. PC/SC is on
  by default. The four give [openssl](#port-openssl) for the cryptography of most card drivers,
  [zlib](#port-zlib) for compressed certificates on cards, [readline](#port-readline) for
  `opensc-explorer`'s line editing, and PC/SC for the readers.
- `--enable-sm` — Builds secure messaging, the encrypted channel that some cards, national eIDs
  among them, require between the host and the card. It is upstream's default, written out.
- `--enable-man`, `--disable-doc` — Generate the manual pages with `xsltproc` from
  [libxslt](#port-libxslt), and install no HTML documentation.
- `--with-xsl-stylesheetsdir=/usr/share/xml/docbook/xsl-stylesheets-nons-1.79.2` — Names the
  directory of the DocBook stylesheets the manual pages are made with, which come from
  [docbook-xsl](#port-docbook-xsl). Left to detect them, configure looks only in a set list of
  other systems' directories (Debian's, MacPorts', Fink's and `/usr/share/sgml/docbook`), and with
  `--enable-man` it stops when it finds none.
- `--with-pcsc-provider=libpcsclite.so.1` — Names the PC/SC library OpenSC opens at run time, by
  its versioned soname (the file name a program asks the loader for). It is upstream's default for
  Linux, written out.
- `--disable-notify` — Leaves out `opensc-notify`, the desktop notifier for card insertion and
  removal, which is built on GIO notifications.
- `--disable-autostart-items` — Installs no XDG autostart entry for `pkcs11-register`. That entry
  would add OpenSC's module to the user's Firefox, Chromium and Thunderbird NSS databases at every
  login. It is upstream's default, written out.
- `--disable-openpace` — Leaves out PACE, the password-authenticated channel of the German eID
  card and others. PACE needs the OpenPACE library, which is not in the tree.
- `--disable-tests`, `--disable-cmocka` — Build neither upstream's test programs under
  `src/tests` nor the cmocka suites in `src/tests/p11test` and `src/tests/unittests`.

## Notes
`make install` puts `opensc-notify`'s desktop entry, bash completion and manual page in place even
with `--disable-notify`, so `build.sh` deletes those three files. It deletes them with `rm` and no
`-f`, so the build fails if a release stops installing any of them.

The stylesheet directory is named with its version. If a [docbook-xsl](#port-docbook-xsl) update
renames it, configure stops with `invalid` at the `xsl-stylesheets` check until this path follows
it.
