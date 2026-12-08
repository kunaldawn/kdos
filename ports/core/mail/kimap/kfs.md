## About

KIMAP is the IMAP client library of KDE PIM. IMAP is the protocol a mail program uses to read
mail that stays on a server. The library covers login, folder listing, fetch, search, append,
IDLE, quotas, ACLs and the other commands of IMAP4rev1 and its common extensions. A program runs
each command as an asynchronous `KJob` over a session, and the job reports its result when it
finishes.

The Akonadi IMAP resource in kdepim-runtime and KMail's server tests use it.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Mime=ON` — makes CMake stop when it cannot find the `KF6Mime`
  package, so KMime is taken from its Frameworks package. The configure asks for `KF6Mime` first
  and falls back to the PIM-era `KPim6Mime`; with the package required, the fallback can never be
  taken. [kmime](#port-kmime) installs `KF6Mime`.
- `-D KF_SKIP_PO_PROCESSING=ON` — builds none of the interface translations. kpkg's English-only
  rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Authentication goes through [cyrus-sasl](#port-cyrus-sasl), which the configure requires. The
mechanisms a login can use are the SASL plugins installed at run time. `XOAUTH2`, which Gmail and
Outlook accounts need, is the plugin of [cyrus-sasl-xoauth2](#port-cyrus-sasl-xoauth2) or the one
libkgapi installs.
