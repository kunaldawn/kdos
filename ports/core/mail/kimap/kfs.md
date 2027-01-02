## About
KDE's library for IMAP, the protocol for reading mail that stays on a server.
[kdepim-runtime](#port-kdepim-runtime)'s IMAP accounts use it.

## Notes
The ways to log in are the SASL plugins installed at run time. Gmail and Outlook need `XOAUTH2`, from
[cyrus-sasl-xoauth2](#port-cyrus-sasl-xoauth2) or [libkgapi](#port-libkgapi).
