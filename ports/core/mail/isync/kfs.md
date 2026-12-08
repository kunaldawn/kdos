## About

isync is the package that holds `mbsync`. `mbsync` keeps a mailbox on an IMAP mail server and a
local Maildir, `~/Mail`, equal in both directions. A Maildir is a folder that holds each message
as its own file. `mbsync` moves messages and does nothing else: notmuch indexes what it fetches,
and msmtp sends.

`notmuch new` runs `mbsync` from the pre-new hook in
`/etc/skel/.config/notmuch/default/hooks` and then indexes what it left, so one command fetches
and files. The templates in `/etc/skel`, `.mbsyncrc` and notmuch's `config`, name the same
Maildir root, `~/Mail`.

## Flags

- `ac_cv_berkdb4=no` — answers the configure script's Berkeley DB check in advance with "no". The
  script links `-ldb` whenever a test program calling `db_create` links, and it has no switch to
  refuse that. The [db](#port-db) port exists, so without the answer the result would depend on
  whether db happened to be built first. With it, `mdconvert`, the converter between Maildir UID
  storage schemes, is not built, and the Maildir driver keeps only its native scheme, the UID in
  each message's file name.
- `--with-ssl` — builds TLS support, the encryption of the connection to the server, against
  OpenSSL.
- `--with-zlib` — builds support for IMAP `COMPRESS=DEFLATE`.
- `--with-sasl` — authenticates through Cyrus SASL, a library that takes whatever login
  mechanism a plugin under `/usr/lib/sasl2` provides. Cyrus SASL itself has no XOAUTH2;
  [cyrus-sasl-xoauth2](#port-cyrus-sasl-xoauth2) is the plugin that carries it, and both are in
  `depends`. The plugin sends the account's password as the bearer token. `AuthMechs XOAUTH2`
  beside `PassCmd "pizauth show <account>"` is therefore the whole of an OAuth2 setup with
  [pizauth](#port-pizauth). OAUTHBEARER has no plugin here.

## Patches

- `openssl4.patch` — makes `verify_hostname()` read a certificate's `dNSName` through `ASN1_STRING_get0_data()` and `ASN1_STRING_length()` instead of the structure's `data` and `length` fields, which OpenSSL 4 makes opaque, so the source cannot read them directly; the compatibility block maps `ASN1_STRING_get0_data()` onto `ASN1_STRING_data()` for the older libraries it already covers.

## Notes

The build cannot run without perl. The configure script stops with "perl not found" when it is
missing, and the build runs `src/drv_proxy_gen.pl` to generate `drv_proxy.inc`, a file the
release does not carry.
