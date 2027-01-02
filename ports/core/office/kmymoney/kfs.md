## About

KMyMoney is KDE's personal finance manager: accounts, budgets, investments and reports. It imports QIF,
OFX, CSV and GnuCash files, and fetches bank statements over FinTS and OFX.

## Flags

- `-D CCACHE_PROGRAM=` — Turns off the compiler cache KMyMoney adds by itself when it finds `ccache`.
- `-D ENABLE_WOOB=OFF` — Woob, which reads bank websites, is not a port.
- `-D ENABLE_SQLCIPHER=OFF` — SQLCipher is not a port; an encrypted book uses GnuPG.

## Notes

- **Keep the `CMAKE_REQUIRE_FIND_PACKAGE_` switches.** KMyMoney leaves a plugin out when its library is
  missing, and online banking would vanish without an error.
- **They do not cover [libofx](#port-libofx)**, which is found through pkg-config. The check
  at the end of `build.sh` stops a package without the OFX plugin.
