## About

KSMTP is the SMTP client library of KDE PIM, KDE's family of mail, calendar and contact programs.
SMTP is the protocol a mail program uses to hand a message to a mail server.

It offers a session with the server over plain TCP, STARTTLS or TLS. TLS encrypts the connection
from the start; STARTTLS opens a plain connection and then switches it to TLS. It also offers
`KJob`s, KDE's objects for a task that runs without blocking the program, for login and for
sending one message.

Authentication, the step that proves who you are to the server, goes through Cyrus SASL, a
library that provides each sign-in method, called a mechanism, as a plugin. Every mechanism a
SASL plugin provides is therefore offered, `XOAUTH2` included where a plugin adds it.

In KDOS, [kmailtransport](#port-kmailtransport) sends mail through it, and so KMail and Akonadi's
outgoing mail agent do.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the translation catalogues under `po/`. A
  catalogue is a file that holds the interface text in one language, and the package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Upstream calls `find_package(Sasl2)` and then sets its type to `REQUIRED`, so the configure stops
without [cyrus-sasl](#port-cyrus-sasl) and `build.sh` needs no switch for it.

The configure also requires KF6KIO and the library links `KIOCore`, so [kio](#port-kio) is in
`depends`. The prompt that asks what to do about an SSL error is left to the application, through
the `SessionUiProxy` it installs.
