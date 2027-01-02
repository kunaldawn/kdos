## Notes

`trust_paths` is gnutls's only source of anchors, because gnutls is built
`--with-default-trust-store-pkcs11`. A path the image does not ship leaves every gnutls consumer
rejecting every peer.
