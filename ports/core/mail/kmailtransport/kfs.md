## About

KMailTransport is a library for sending mail. It belongs to KDE PIM, KDE's family of mail,
calendar and contact programs. It keeps the list of outgoing mail servers, which it calls
transports, and sends a message through one of them.

The library holds:

- the transport settings;
- the job that hands a message to a transport;
- the configuration dialogs;
- an SMTP plugin built on [ksmtp](#port-ksmtp). SMTP is the protocol a mail program uses to hand a
  message to a server. The plugin also signs in to Gmail and Outlook accounts over OAuth, a
  sign-in scheme in which the program holds a token from the provider in place of your password.
  Gmail's tokens come through [libkgapi](#port-libkgapi).

In KDOS, the programs that send mail link it: [kmail](#port-kmail),
[kdepim-runtime](#port-kdepim-runtime)'s mail dispatcher, [korganizer](#port-korganizer)'s
invitations, [kalarm](#port-kalarm)'s email alarms and the other PIM modules that send mail.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — compile none of the translation catalogues in `po/`. A
  catalogue is a file that holds the program's interface text in one language. kpkg removes every
  non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.

## Notes

Transport passwords are stored through [qtkeychain](#port-qtkeychain). Upstream finds it without
`REQUIRED` but marks it `TYPE REQUIRED`, and
`ecm_feature_summary(… FATAL_ON_MISSING_REQUIRED_PACKAGES)` stops the configure when it is
missing, so `build.sh` needs no flag for it.

qtkeychain stores secrets through the freedesktop Secret Service, a standard interface that
desktop programs use to keep passwords. In KDOS the session's `ksecretd` from
[kwallet](#port-kwallet) serves it. When the Secret Service cannot take a password, the library
offers to keep it in the transport's configuration file, obscured but not encrypted.

The library links `KF6::Wallet` only when some other package has already defined that target.
Nothing this configure finds does, so the build has no KWallet link and needs no
[kwallet](#port-kwallet) at build time.
