## About
isync is the package of `mbsync`, which keeps an IMAP mailbox and the local Maildir `~/Mail` the same in
both directions. `notmuch new` runs it from a hook in `/etc/skel` and then indexes the mail;
[msmtp](#port-msmtp) sends.

## Flags
- `ac_cv_berkdb4=no` — there is no switch to refuse Berkeley DB, and configure links it when
  [db](#port-db) is installed. Without it, `mdconvert` is not built.
- `--with-sasl` — logs in through Cyrus SASL's plugins;
  [cyrus-sasl-xoauth2](#port-cyrus-sasl-xoauth2) adds XOAUTH2.

## Patches
- `openssl4.patch` — reads a certificate's names through functions, because OpenSSL 4 hides the fields.

## Notes
The build needs [perl](#port-perl): a script makes `drv_proxy.inc`, which the release does not have.

For an OAuth2 account, `AuthMechs XOAUTH2` and `PassCmd "pizauth show <account>"` are the whole setup with
[pizauth](#port-pizauth). There is no plugin for OAUTHBEARER.
