## Notes
libolm is deprecated: its maintainers declared it unsupported in favour of vodozemac, the Rust
implementation, and will make no further release. The three advisories repology matches against
3.2.16 are the ones they published that deprecation with, and none has a fix: CVE-2024-45191 and
CVE-2024-45192 are cache-timing side channels in its table-driven AES and in the base64 decoding
of group session keys, and CVE-2024-45193 is Ed25519 signature malleability. Each needs an
attacker who can time the victim's process or present crafted signatures to it. The port is
here for [mtxclient](#port-mtxclient), [libquotient](#port-libquotient) and [nheko](#port-nheko),
which have no other cryptography backend at their current versions.
