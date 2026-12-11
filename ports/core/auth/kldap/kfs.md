## About

KLDAP is the LDAP client of KDE PIM, KDE's personal information programs such as mail and the
address book. LDAP is a network protocol for looking things up in a directory, such as an
organisation's address book kept on a server. The port has three parts:

- `KPim6LdapCore` holds the connection and search code, built on OpenLDAP, and the code for LDIF,
  the text format for directory entries.
- `KPim6LdapWidgets` holds the server configuration dialog, and the address-book lookup that
  KMail's recipient completion and KAddressBook use.
- The `ldap://` and `ldaps://` KIO worker, a plug-in that handles those two kinds of address, lets
  any KDE program browse a directory.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Ldap=ON` — Stops the configure step when
  [openldap](#port-openldap) is missing. Upstream only recommends it, and without it every LDAP
  call is compiled out: the libraries and the worker still build, but none of them can reach a
  server.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Stops the configure step when
  [kdoctools](#port-kdoctools) is missing. It builds the `ldap` worker's handbook page, and
  upstream looks for it only as an optional package.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations. kpkg, the KDOS
  package manager, keeps only English and would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

A bind is the step where a client logs in to an LDAP server. A bind password you ask to keep is
stored through [qtkeychain](#port-qtkeychain), which the configure step requires. On KDOS it
lands in KWallet's Secret Service. SASL binds go through [cyrus-sasl](#port-cyrus-sasl), which
is also required.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`. `kdoctools_install()` still builds the
handbook in every translated language. kpkg's language rule then removes
`/usr/share/doc/HTML/<lang>/` from the package.
