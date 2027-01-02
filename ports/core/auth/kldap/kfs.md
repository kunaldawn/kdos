## About

KLDAP gives KMail and KAddressBook their LDAP address books, and every KDE program the `ldap://` and
`ldaps://` addresses.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Ldap=ON` — Without [openldap](#port-openldap), the build succeeds
  with every LDAP call compiled out.
