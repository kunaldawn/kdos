## About
A graphical network monitor, which groups traffic by host, service, program and country. It captures
through [libpcap](#port-libpcap). The package gives it no privilege, so run it as root; see
[setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries).

## Notes
The program carries its own AWS-LC, through the crate `aws-lc-sys`. When a new bundle moves that crate,
change sniffnet's row in `/usr/share/kdos/bundled.txt`; see
[Bundled copies](../../../../docs/kdos/03-architecture/packaging.md#bundled-copies).
