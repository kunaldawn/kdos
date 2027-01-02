## About
A private certificate authority. It issues certificates over ACME, so [caddy](#port-caddy) or any ACME
client can renew them on a network with no public CA. Set it up with [step-cli](#port-step-cli); see
[Services](../../../../docs/kdos/02-user-guide/administration.md#services).

## Flags
- `export CGO_ENABLED=1` — Without cgo, the PKCS#11 and YubiKey key stores are left out without an error,
  and a `ca.json` that names one fails only when the CA starts.

## Notes
`89_step-ca` starts nothing until `/etc/step-ca` holds `config/ca.json` and `password.txt`.
