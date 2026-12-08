## About
Jansson is a C library for encoding, decoding and manipulating data in JSON, a text format for
structured data. It has a small API and no dependencies of its own.

In KDOS, [nftables](#port-nftables) uses it for `nft --json`. These ports link it too:
[networkmanager](#port-networkmanager), [samba](#port-samba), [mtr](#port-mtr),
[ddcutil](#port-ddcutil), [obs-studio](#port-obs-studio) and [handbrake](#port-handbrake).

## Notes
The recipe has no `depends` line, because Jansson needs nothing beyond the C library and the
toolchain. Its `configure` script is the one the release ships, so no autotools run.
