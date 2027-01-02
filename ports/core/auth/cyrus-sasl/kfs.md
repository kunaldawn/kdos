## About

`libsasl2` loads login methods for IMAP, SMTP, LDAP and VNC clients as plugins. [isync](#port-isync)
needs it, with [cyrus-sasl-xoauth2](#port-cyrus-sasl-xoauth2). Only the client side is built.

## Flags

- `-include time.h` — `saslutil.c` calls `time()` without the header on musl.
- `-std=gnu17` — `md5.c` has K&R definitions, which C23 refuses.

## Notes

- Build with `-j1`: `include/` generates headers that a parallel make reads too early.
- Kerberos and PAM are off because [krb5](#port-krb5) and [pam](#port-pam) are built in a later
  phase.
- SCRAM drops out with only a warning when OpenSSL is missing.
