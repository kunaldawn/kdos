## About

certifi gives Python programs such as [python3-requests](#port-python3-requests) the path of a CA
bundle.

## Notes

- **`cacert.pem` must stay a link to `/etc/ssl/cert.pem`**, so Python trusts the roots OpenSSL does,
  local ones included. See
  [TLS trust anchors](../../../../docs/kdos/03-architecture/security-model.md#tls-trust-anchors).
- The `test -f` line fails the build when the path matches no Python directory, or two. certifi's
  own bundle would otherwise stay.
- [ca-certificates](#port-ca-certificates) writes that file when it is installed.
