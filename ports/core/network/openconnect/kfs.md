## About
openconnect is a VPN client: it connects your machine to a remote private network through an
encrypted tunnel. It speaks the SSL VPNs of Cisco AnyConnect, Palo Alto GlobalProtect, Fortinet,
Pulse and others. It signs in, opens the tunnel on a `tun` device, which is a network interface
the kernel provides for a program to send and receive packets through, and runs
[vpnc-script](#port-vpnc-script) to give the tunnel its addresses, routes and name servers. How
to configure it and connect is in [VPN](../../../../docs/kfs/16-wiki/vpn.md).

## Flags
- `--with-gnutls` — Do TLS and DTLS, the encryption of the tunnel, with [gnutls](#port-gnutls).
  `--without-openssl` keeps configure from choosing OpenSSL instead.
- `--with-gnutls-tss2=tss2-esys` — Read keys held in a TPM 2.0, the machine's security chip,
  through [tpm2-tss](#port-tpm2-tss)'s ESYS library.
- `--without-stoken` — Together with `--without-libpskc`, builds no support for RSA SecurID soft
  tokens or PSKC token files. Neither libstoken nor libpskc is a port.
- `--with-builtin-json` — Compile the copy of the json-parser library that openconnect carries,
  without looking for a system one. json-parser is not a port.
- `--with-external-browser=/usr/bin/xdg-open` — Names the program that opens a single sign-on
  page in the user's browser.
- `--with-vpnc-script=/usr/share/vpnc-scripts/vpnc-script` — Names the default script, at the
  path where the vpnc-script port installs it, so `openconnect` needs no `--script` option.

## Notes
`hipreport-android.sh` is removed from `/usr/libexec/openconnect` after the install. It is the
Android variant of the GlobalProtect HIP report script. Its first line is `#!/system/bin/sh`,
which names an interpreter that exists only on Android.

`hipreport.sh`, the one for Linux, stays, and `--csd-wrapper=/usr/libexec/openconnect/hipreport.sh`
is the one to name.
