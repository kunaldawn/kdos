## About
openconnect is a VPN client for Cisco AnyConnect, GlobalProtect, Fortinet, Pulse and others. See
[VPN](../../../../docs/kfs/16-wiki/vpn.md).

## Flags
- `--with-gnutls-tss2=tss2-esys` — Read keys in a TPM.
- `--without-stoken`, `--without-libpskc`, `--with-builtin-json` — None of these libraries is a
  port.
- `--with-external-browser=/usr/bin/xdg-open` — Opens the sign-on page.
- `--with-vpnc-script=/usr/share/vpnc-scripts/vpnc-script` — Where [vpnc-script](#port-vpnc-script)
  is installed.

## Notes
Keep p11-kit, pcsc-lite and nettle in `depends`: nothing fails without them, and their features go.

`build.sh` removes `hipreport-android.sh`, which needs Android's shell. Use `hipreport.sh`.
