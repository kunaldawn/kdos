## About

KWallet stores the passwords you ask programs to remember, encrypted. `ksecretd` is the store and
serves the Secret Service too, and `kwalletd6` answers older KDE programs.
[kwallet-pam](#port-kwallet-pam) opens the wallet at login.

## Flags

- `-D BUILD_KSECRETD=ON` — Upstream's default, named: without the store no wallet opens, and
  kwallet-pam runs a program that does not exist.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Gpgmepp=ON` — Requires [gpgmepp](#port-gpgmepp), for a wallet
  sealed with a GnuPG key.

## Notes

`org.freedesktop.secrets` has no activation file. A Secret Service client such as `secret-tool`
finds the store only once `ksecretd` runs, from the login or from an earlier KWallet request.

Only one program can own that name. If you turn on the Secret Service in
[keepassxc](#port-keepassxc), whichever program starts first has it.

An automatic login has no password to open the wallet with, so the first program that needs a secret
asks for one.
